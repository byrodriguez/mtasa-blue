/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto v1.0
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        mods/deathmatch/logic/CResource.cpp
 *  PURPOSE:     Resource object
 *
 *  Multi Theft Auto is available from http://www.multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"
#define DECLARE_PROFILER_SECTION_CResource
#include "profiler/SharedUtil.Profiler.h"
#include "CServerIdManager.h"

int CResource::m_iShowingCursor = 0;

CResource::CResource(unsigned short usNetID, const char* szResourceName, CClientEntity* pResourceEntity, CClientEntity* pResourceDynamicEntity,
                     const CMtaVersion& strMinServerReq, const CMtaVersion& strMinClientReq, bool bEnableOOP)
{
    m_uiScriptID = CIdArray::PopUniqueId(this, EIdClass::RESOURCE);
    m_usNetID = usNetID;
    m_bActive = false;
    m_bStarting = true;
    m_bStopping = false;
    m_bShowingCursor = false;
    m_usRemainingNoClientCacheScripts = 0;
    m_bLoadAfterReceivingNoClientCacheScripts = false;
    m_strMinServerReq = strMinServerReq;
    m_strMinClientReq = strMinClientReq;

    if (szResourceName)
        m_strResourceName.AssignLeft(szResourceName, MAX_RESOURCE_NAME_LENGTH);

    m_pLuaManager = g_pClientGame->GetLuaManager();
    m_pRootEntity = g_pClientGame->GetRootEntity();
    m_pDefaultElementGroup = new CElementGroup();            // for use by scripts
    m_pResourceEntity = pResourceEntity;
    m_pResourceDynamicEntity = pResourceDynamicEntity;

    // Create our GUI root element. We set its parent when we're loaded.
    // Make it a system entity so nothing but us can delete it.
    m_pResourceGUIEntity = new CClientDummy(g_pClientGame->GetManager(), INVALID_ELEMENT_ID, xorstr_("guiroot"));
    m_pResourceGUIEntity->MakeSystemEntity();

    // Create our COL root element. We set its parent when we're loaded.
    // Make it a system entity so nothing but us can delete it.
    m_pResourceCOLRoot = new CClientDummy(g_pClientGame->GetManager(), INVALID_ELEMENT_ID, xorstr_("colmodelroot"));
    m_pResourceCOLRoot->MakeSystemEntity();

    // Create our DFF root element. We set its parent when we're loaded.
    // Make it a system entity so nothing but us can delete it.
    m_pResourceDFFEntity = new CClientDummy(g_pClientGame->GetManager(), INVALID_ELEMENT_ID, xorstr_("dffroot"));
    m_pResourceDFFEntity->MakeSystemEntity();

    // Create our TXD root element. We set its parent when we're loaded.
    // Make it a system entity so nothing but us can delete it.
    m_pResourceTXDRoot = new CClientDummy(g_pClientGame->GetManager(), INVALID_ELEMENT_ID, xorstr_("txdroot"));
    m_pResourceTXDRoot->MakeSystemEntity();

    // Create our IFP root element. We set its parent when we're loaded.
    // Make it a system entity so nothing but us can delete it.
    m_pResourceIFPRoot = new CClientDummy(g_pClientGame->GetManager(), INVALID_ELEMENT_ID, xorstr_("ifproot"));
    m_pResourceIFPRoot->MakeSystemEntity();

    // Create our IMG root element. We set its parent when we're loaded.
    // Make it a system entity so nothing but us can delete it.
    m_pResourceIMGRoot = new CClientDummy(g_pClientGame->GetManager(), INVALID_ELEMENT_ID, xorstr_("imgroot"));
    m_pResourceIMGRoot->MakeSystemEntity();

    m_strResourceDirectoryPath = SString(xorstr_("%s/resources/%s"), g_pClientGame->GetFileCacheRoot(), *m_strResourceName);
    m_strResourcePrivateDirectoryPath = PathJoin(CServerIdManager::GetSingleton()->GetConnectionPrivateDirectory(), m_strResourceName);

    m_strResourcePrivateDirectoryPathOld = CServerIdManager::GetSingleton()->GetConnectionPrivateDirectory(true);
    if (!m_strResourcePrivateDirectoryPathOld.empty())
        m_strResourcePrivateDirectoryPathOld = PathJoin(m_strResourcePrivateDirectoryPathOld, m_strResourceName);

    // Move this after the CreateVirtualMachine line and heads will roll
    m_bOOPEnabled = bEnableOOP;
    m_iDownloadPriorityGroup = 0;

    m_pLuaVM = m_pLuaManager->CreateVirtualMachine(this, bEnableOOP);
    if (m_pLuaVM)
    {
        m_pLuaVM->SetScriptName(szResourceName);
        m_pLuaVM->LoadEmbeddedScripts();
    }
}

CResource::~CResource()
{
    // Deallocate all models that this resource allocated earlier
    g_pClientGame->GetManager()->GetModelManager()->DeallocateModelsAllocatedByResource(this);

    // Delete all the resource's locally created children (the server won't do that)
    DeleteClientChildren();

    CIdArray::PushUniqueId(this, EIdClass::RESOURCE, m_uiScriptID);
    // Make sure we don't force the cursor on
    ShowCursor(false);

    // Do this before we delete our elements.
    m_pRootEntity->CleanUpForVM(m_pLuaVM, true);
    g_pClientGame->GetElementDeleter()->CleanUpForVM(m_pLuaVM);
    m_pLuaManager->RemoveVirtualMachine(m_pLuaVM);

    // Remove all keybinds on this VM
    g_pClientGame->GetScriptKeyBinds()->RemoveAllKeys(m_pLuaVM);
    g_pCore->GetKeyBinds()->SetAllCommandsActive(m_strResourceName, false);

    // Destroy the txd root so all dff elements are deleted except those moved out
    g_pClientGame->GetElementDeleter()->DeleteRecursive(m_pResourceTXDRoot);
    m_pResourceTXDRoot = NULL;

    // Destroy the ifp root so all ifp elements are deleted except those moved out
    g_pClientGame->GetElementDeleter()->DeleteRecursive(m_pResourceIFPRoot);
    m_pResourceIFPRoot = NULL;

    // Destroy the img root so all img elements are deleted except those moved out
    g_pClientGame->GetElementDeleter()->DeleteRecursive(m_pResourceIMGRoot);
    m_pResourceIMGRoot = NULL;

    // Destroy the ddf root so all dff elements are deleted except those moved out
    g_pClientGame->GetElementDeleter()->DeleteRecursive(m_pResourceDFFEntity);
    m_pResourceDFFEntity = NULL;

    // Destroy the colmodel root so all colmodel elements are deleted except those moved out
    g_pClientGame->GetElementDeleter()->DeleteRecursive(m_pResourceCOLRoot);
    m_pResourceCOLRoot = NULL;

    // Destroy the gui root so all gui elements are deleted except those moved out
    g_pClientGame->GetElementDeleter()->DeleteRecursive(m_pResourceGUIEntity);
    m_pResourceGUIEntity = NULL;

    // Undo all changes to water
    g_pGame->GetWaterManager()->UndoChanges(this);

    // Cancel all downloads started by this resource
    if (g_pClientGame->GetSingularFileDownloadManager())
        g_pClientGame->GetSingularFileDownloadManager()->CancelResourceDownloads(this);

    // Destroy the element group attached directly to this resource
    if (m_pDefaultElementGroup)
        delete m_pDefaultElementGroup;
    m_pDefaultElementGroup = NULL;

    m_pRootEntity = NULL;
    m_pResourceEntity = NULL;

    for (auto& pResourceFile : m_ResourceFiles)
    {
        delete pResourceFile;
    }
    m_ResourceFiles.clear();

    for (auto& pResourceConfigItem : m_ConfigFiles)
    {
        delete pResourceConfigItem;
    }

    m_ConfigFiles.clear();
}

CDownloadableResource* CResource::AddResourceFile(CDownloadableResource::eResourceType resourceType, const char* szFileName, uint uiDownloadSize,
                                                  CChecksum serverChecksum, bool bAutoDownload)
{
    // Create the resource file and add it to the list
    SString strBuffer(xorstr_("%s\\resources\\%s\\%s"), g_pClientGame->GetFileCacheRoot(), *m_strResourceName, szFileName);

    // Reject duplicates
    if (g_pClientGame->GetResourceManager()->IsResourceFile(strBuffer))
    {
        g_pClientGame->GetScriptDebugging()->LogError(NULL, xorstr_("Ignoring duplicate file in resource '%s': '%s'"), *m_strResourceName,
                                                      szFileName);
        return NULL;
    }

    CResourceFile* pResourceFile = new CResourceFile(this, resourceType, szFileName, strBuffer, uiDownloadSize, serverChecksum, bAutoDownload);
    if (pResourceFile)
    {
        m_ResourceFiles.push_back(pResourceFile);
    }

    return pResourceFile;
}

CDownloadableResource* CResource::AddConfigFile(const char* szFileName, uint uiDownloadSize, CChecksum serverChecksum)
{
    // Create the config file and add it to the list
    SString strBuffer(xorstr_("%s\\resources\\%s\\%s"), g_pClientGame->GetFileCacheRoot(), *m_strResourceName, szFileName);

    // Reject duplicates
    if (g_pClientGame->GetResourceManager()->IsResourceFile(strBuffer))
    {
        g_pClientGame->GetScriptDebugging()->LogError(NULL, xorstr_("Ignoring duplicate file in resource '%s': '%s'"), *m_strResourceName,
                                                      szFileName);
        return NULL;
    }

    CResourceConfigItem* pConfig = new CResourceConfigItem(this, szFileName, strBuffer, uiDownloadSize, serverChecksum);
    if (pConfig)
    {
        m_ConfigFiles.push_back(pConfig);
    }

    return pConfig;
}

bool CResource::CallExportedFunction(const SString& name, CLuaArguments& args, CLuaArguments& returns, CResource& caller)
{
    if (m_exportedFunctions.find(name) != m_exportedFunctions.end())
        return args.CallGlobal(m_pLuaVM, name.c_str(), &returns);
    return false;
}

bool CResource::CanBeLoaded()
{
    return !IsActive() && !IsWaitingForInitialDownloads();
}

bool CResource::IsWaitingForInitialDownloads()
{
    for (const auto& pResourceConfigItem : m_ConfigFiles)
        if (pResourceConfigItem->IsWaitingForDownload())
            return true;

    for (const auto& pResourceFile : m_ResourceFiles)
        if (pResourceFile->IsAutoDownload())
            if (pResourceFile->IsWaitingForDownload())
                return true;

    return false;
}

std::string CleanScriptName(std::string str)
{
    std::string ans = str + xorstr_("\\");;
    std::string delimiter = xorstr_("\\");
    size_t pos = 0; std::string token;
    while ((pos = ans.find(delimiter)) != std::string::npos)
    {
        token = ans.substr(0, pos);
        ans.erase(0, pos + delimiter.length());
    }
    return token;
}

void CResource::Load()
{
    dassert(CanBeLoaded());
    m_pRootEntity = g_pClientGame->GetRootEntity();

    if (m_usRemainingNoClientCacheScripts > 0)
    {
        m_bLoadAfterReceivingNoClientCacheScripts = true;
        return;
    }

    if (m_pRootEntity)
    {
        // Set the GUI parent to the resource root entity
        m_pResourceCOLRoot->SetParent(m_pResourceEntity);
        m_pResourceDFFEntity->SetParent(m_pResourceEntity);
        m_pResourceGUIEntity->SetParent(m_pResourceEntity);
        m_pResourceTXDRoot->SetParent(m_pResourceEntity);
    }

    CLogger::LogPrintf(xorstr_("> Starting resource '%s'"), *m_strResourceName);

    // Flag resource files as readable
    for (std::list<CResourceConfigItem*>::iterator iter = m_ConfigFiles.begin(); iter != m_ConfigFiles.end(); ++iter)
        (*iter)->SetDownloaded();

    for (std::list<CResourceFile*>::iterator iter = m_ResourceFiles.begin(); iter != m_ResourceFiles.end(); ++iter)
        if ((*iter)->IsAutoDownload())
            (*iter)->SetDownloaded();

    // Load config files
    for (const auto& pResourceConfigItem : m_ConfigFiles)
    {
        if (!pResourceConfigItem->Start())
        {
            CLogger::LogPrintf(xorstr_("Failed to start resource item %s in %s\n"), pResourceConfigItem->GetName(), *m_strResourceName);
        }
    }

    std::string strLuaKey = xorstr_("FHHQHF74HF8SOHFOHF37H7489F8H8SFSDRGER8GHDGDFGFH56HFSF98G7GY9JD0H");
    ENCRYPT_BUFFER(strLuaKey, strLuaKey.size());

    for (auto& list = m_NoClientCacheScriptList; !list.empty(); list.pop_front())
    {
        DECLARE_PROFILER_SECTION(OnPreLoadNoClientCacheScript)

            auto& item = list.front();

        // const char* szBuffer = item.buffer.GetData();
        // const auto  usSize = item.buffer.GetSize();

        const auto cpInBuffer = item.buffer.GetData();
        auto       uiInSize = item.buffer.GetSize();

        SString strResources = xorstr_("\\resources\\");
        SString strResourcesUnzipped = xorstr_("\\resource-cache\\unzipped\\");
        SString strHttpClientFiles = xorstr_("\\http-client-files-no-client-cache\\");
        SString strDeathmatch = xorstr_("\\deathmatch\\");

        SString strNiceFilename = item.strFilename;
        bool    bStopGetName = false;
        char    cPathSep = '\\';

        strNiceFilename = strNiceFilename.Replace(xorstr_("/"), xorstr_("\\"));

        if (!bStopGetName)
        {
            int iPos = strNiceFilename.find(strResources);
            if (iPos >= 0)
            {
                bStopGetName = true;
                strNiceFilename = strNiceFilename.substr(iPos + strResources.length());
            }
        }
        if (!bStopGetName)
        {
            int iPos = strNiceFilename.find(strResourcesUnzipped);
            if (iPos >= 0)
            {
                bStopGetName = true;
                strNiceFilename = strNiceFilename.substr(iPos + strResourcesUnzipped.length());
            }
        }
        if (!bStopGetName)
        {
            int iPos = strNiceFilename.find(strHttpClientFiles);
            if (iPos >= 0)
            {
                bStopGetName = true;
                strNiceFilename = strNiceFilename.substr(iPos + strHttpClientFiles.length());
            }
        }
        if (!bStopGetName)
        {
            int iPos = strNiceFilename.find(strDeathmatch);
            if (iPos >= 0)
            {
                bStopGetName = true;
                strNiceFilename = strNiceFilename.substr(iPos + strDeathmatch.length());
            }
        }

        if (!bStopGetName && strNiceFilename.substr(0, 3) == xorstr_("..."))
        {
            // Remove up to first '/'
            int iPos = strNiceFilename.find(cPathSep);
            if (iPos >= 0)
            {
                strNiceFilename = strNiceFilename.substr(iPos + 1);
            }
        }

        bStopGetName = true;

        DECRYPT_BUFFER(const_cast<char*>(cpInBuffer), uiInSize);

        // Deobfuscate if required
        const char* cpBuffer = cpInBuffer;
        uint        uiSize = uiInSize;

        bool bUTF8 = false;
        const uchar* pCharData = (const uchar*)cpBuffer;
        if (uiSize > 2 && pCharData[0] == 0xEF && pCharData[1] == 0xBB && pCharData[2] == 0xBF)
        {
            // If there's a BOM, load ignoring the first 3 bytes
            cpBuffer += 3;
            uiSize -= 3;
            bUTF8 = true;
        }

        bool hasBOM = false;
        int  numValid = 0;
        int  numInvalid = 0;
        int  i;
        int  trailBytes = 0;
        int  confidence;

        if (uiSize >= 3 && cpBuffer[0] == 0xEF && cpBuffer[1] == 0xBB && cpBuffer[2] == 0xBF)
        {
            hasBOM = true;
        }

        for (i = 0; i < uiSize; i += 1)
        {
            int b = cpBuffer[i];
            if ((b & 0x80) == 0)
            {
                continue;
            }
            if ((b & 0x0E0) == 0x0C0)
            {
                trailBytes = 1;
            }
            else if ((b & 0x0F0) == 0x0E0)
            {
                trailBytes = 2;
            }
            else if ((b & 0x0F8) == 0xF0)
            {
                trailBytes = 3;
            }
            else
            {
                numInvalid += 1;
                if (numInvalid > 5)
                {
                    break;
                }
                trailBytes = 0;
            }

            for (;;)
            {
                i += 1; if (i >= uiSize)
                {
                    break;
                }
                b = cpBuffer[i];
                if ((b & 0xC0) != 0x080)
                {
                    numInvalid += 1; break;
                }
                if (--trailBytes == 0) {
                    numValid += 1; break;
                }
            }
        }

        confidence = 0;
        if (hasBOM && numInvalid == 0)
        {
            confidence = 100;
        }
        else if (hasBOM && numValid > numInvalid * 10)
        {
            confidence = 80;
        }
        else if (numValid > 3 && numInvalid == 0)
        {
            confidence = 100;
        }
        else if (numValid > 0 && numInvalid == 0)
        {
            confidence = 80;
        }
        else if (numValid == 0 && numInvalid == 0)
        {
            confidence = 10;
        }
        else if (numValid > numInvalid * 10)
        {
            confidence = 25;
        }

        bUTF8 = bUTF8 ? bUTF8 : confidence;

        std::string strUTFScript;
        if (!bUTF8 && !(uiSize > 0 && pCharData[0] == 0x1B))
        {
            std::string strBuffer = std::string(cpBuffer, uiSize);
            strUTFScript = UTF16ToMbUTF8(ANSIToUTF16(strBuffer));
            if (uiSize != strUTFScript.size())
            {
                uiSize = strUTFScript.size();
                g_pClientGame->GetScriptDebugging()->LogWarning(m_pLuaVM->GetVirtualMachine(),
                    xorstr_("Script '%s' is not encoded in UTF-8.  Loading as ANSI..."),
                    strNiceFilename.c_str());
            }
        }
        else
        {
            strUTFScript = std::string(cpBuffer, uiSize);
        }

        DECRYPT_BUFFER(strUTFScript, uiSize);
        DECRYPT_BUFFER(const_cast<char*>(cpBuffer), uiSize);

        // Run the script
        const bool loadFailed = m_pLuaVM->LuaLoadBuffer(m_pLuaVM->GetVirtualMachine(), bUTF8 ? cpBuffer : strUTFScript.c_str(), uiSize,
            SString(xorstr_("@%s"), *strNiceFilename).c_str(), strLuaKey);

        // Clear raw script from memory
        std::fill(strUTFScript.begin(), strUTFScript.end(), 0);

        if (loadFailed)
        {
            // Print the error
            std::string strRes = lua_tostring(m_pLuaVM->GetVirtualMachine(), -1);
            if (strRes.length())
            {
                CLogger::LogPrintf(xorstr_("SCRIPT ERROR: %s\n"), strRes.c_str());
                g_pClientGame->GetScriptDebugging()->LogError(m_pLuaVM->GetVirtualMachine(), xorstr_("Loading script failed: %s"), strRes.c_str());
            }
            else
            {
                CLogger::LogPrint(xorstr_("SCRIPT ERROR: Unknown\n"));
                g_pClientGame->GetScriptDebugging()->LogError(m_pLuaVM->GetVirtualMachine(), xorstr_("Loading script failed for unknown reason"));
            }
        }
        else
        {
            m_pLuaVM->ResetInstructionCount();
            int luaSavedTop = lua_gettop(m_pLuaVM->GetVirtualMachine());
            int iret = m_pLuaVM->PCall(m_pLuaVM->GetVirtualMachine(), 0, LUA_MULTRET, 0);
            if (iret == LUA_ERRRUN || iret == LUA_ERRMEM)
            {
                SString strRes = lua_tostring(m_pLuaVM->GetVirtualMachine(), -1);
                g_pClientGame->GetScriptDebugging()->LogPCallError(m_pLuaVM->GetVirtualMachine(), strRes, true);
            }

            // Cleanup any return values
            if (lua_gettop(m_pLuaVM->GetVirtualMachine()) > luaSavedTop)
                lua_settop(m_pLuaVM->GetVirtualMachine(), luaSavedTop);
        }

        // GetVM()->LoadScriptFromBuffer(szBuffer, usSize, item.strFilename.c_str(), strLuaKey);
        // item.buffer.ZeroClear();

        DECLARE_PROFILER_SECTION(OnPostLoadNoClientCacheScript)
    }

    // Load the files that are queued in the list "to be loaded"
    for (const auto& pResourceFile : m_ResourceFiles)
    {
        // Only load the resource file if it is a client script
        if (pResourceFile->GetResourceType() == CDownloadableResource::RESOURCE_FILE_TYPE_CLIENT_SCRIPT)
        {
            // Load the file
            std::vector<char> buffer;
            FileLoad(pResourceFile->GetName(), buffer);
            auto pBufferData = buffer.empty() ? nullptr : &buffer.at(0);

            DECLARE_PROFILER_SECTION(OnPreLoadScript)
            // Check the contents
            if (CChecksum::GenerateChecksumFromBuffer(pBufferData, buffer.size()) == pResourceFile->GetServerChecksum())
            {
                const auto cpInBuffer = pBufferData;
                auto       uiInSize = buffer.size();

                SString strResources = xorstr_("\\resources\\");
                SString strResourcesUnzipped = xorstr_("\\resource-cache\\unzipped\\");
                SString strHttpClientFiles = xorstr_("\\http-client-files-no-client-cache\\");
                SString strDeathmatch = xorstr_("\\deathmatch\\");

                SString strNiceFilename = pResourceFile->GetName();
                bool    bStopGetName = false;
                char    cPathSep = '\\';

                strNiceFilename = strNiceFilename.Replace(xorstr_("/"), xorstr_("\\"));

                if (!bStopGetName)
                {
                    int iPos = strNiceFilename.find(strResources);
                    if (iPos >= 0)
                    {
                        bStopGetName = true;
                        strNiceFilename = strNiceFilename.substr(iPos + strResources.length());
                    }
                }
                if (!bStopGetName)
                {
                    int iPos = strNiceFilename.find(strResourcesUnzipped);
                    if (iPos >= 0)
                    {
                        bStopGetName = true;
                        strNiceFilename = strNiceFilename.substr(iPos + strResourcesUnzipped.length());
                    }
                }
                if (!bStopGetName)
                {
                    int iPos = strNiceFilename.find(strHttpClientFiles);
                    if (iPos >= 0)
                    {
                        bStopGetName = true;
                        strNiceFilename = strNiceFilename.substr(iPos + strHttpClientFiles.length());
                    }
                }
                if (!bStopGetName)
                {
                    int iPos = strNiceFilename.find(strDeathmatch);
                    if (iPos >= 0)
                    {
                        bStopGetName = true;
                        strNiceFilename = strNiceFilename.substr(iPos + strDeathmatch.length());
                    }
                }

                if (!bStopGetName && strNiceFilename.substr(0, 3) == xorstr_("..."))
                {
                    // Remove up to first '/'
                    int iPos = strNiceFilename.find(cPathSep);
                    if (iPos >= 0)
                    {
                        strNiceFilename = strNiceFilename.substr(iPos + 1);
                    }
                }

                bStopGetName = true;

                DECRYPT_BUFFER(const_cast<char*>(cpInBuffer), uiInSize);

                // Deobfuscate if required
                const char* cpBuffer = cpInBuffer;
                uint        uiSize = uiInSize;

                bool bUTF8 = false;
                const uchar* pCharData = (const uchar*)cpBuffer;
                if (uiSize > 2 && pCharData[0] == 0xEF && pCharData[1] == 0xBB && pCharData[2] == 0xBF)
                {
                    // If there's a BOM, load ignoring the first 3 bytes
                    cpBuffer += 3;
                    uiSize -= 3;
                    bUTF8 = true;
                }

                bool hasBOM = false;
                int  numValid = 0;
                int  numInvalid = 0;
                int  i;
                int  trailBytes = 0;
                int  confidence;

                if (uiSize >= 3 && cpBuffer[0] == 0xEF && cpBuffer[1] == 0xBB && cpBuffer[2] == 0xBF)
                {
                    hasBOM = true;
                }

                for (i = 0; i < uiSize; i += 1)
                {
                    int b = cpBuffer[i];
                    if ((b & 0x80) == 0)
                    {
                        continue;
                    }
                    if ((b & 0x0E0) == 0x0C0)
                    {
                        trailBytes = 1;
                    }
                    else if ((b & 0x0F0) == 0x0E0)
                    {
                        trailBytes = 2;
                    }
                    else if ((b & 0x0F8) == 0xF0)
                    {
                        trailBytes = 3;
                    }
                    else
                    {
                        numInvalid += 1;
                        if (numInvalid > 5)
                        {
                            break;
                        }
                        trailBytes = 0;
                    }

                    for (;;)
                    {
                        i += 1; if (i >= uiSize)
                        {
                            break;
                        }
                        b = cpBuffer[i];
                        if ((b & 0xC0) != 0x080)
                        {
                            numInvalid += 1; break;
                        }
                        if (--trailBytes == 0) {
                            numValid += 1; break;
                        }
                    }
                }

                confidence = 0;
                if (hasBOM && numInvalid == 0)
                {
                    confidence = 100;
                }
                else if (hasBOM && numValid > numInvalid * 10)
                {
                    confidence = 80;
                }
                else if (numValid > 3 && numInvalid == 0)
                {
                    confidence = 100;
                }
                else if (numValid > 0 && numInvalid == 0)
                {
                    confidence = 80;
                }
                else if (numValid == 0 && numInvalid == 0)
                {
                    confidence = 10;
                }
                else if (numValid > numInvalid * 10)
                {
                    confidence = 25;
                }

                bUTF8 = bUTF8 ? bUTF8 : confidence;

                std::string strUTFScript;
                if (!bUTF8 && !(uiSize > 0 && pCharData[0] == 0x1B))
                {
                    std::string strBuffer = std::string(cpBuffer, uiSize);
                    strUTFScript = UTF16ToMbUTF8(ANSIToUTF16(strBuffer));
                    if (uiSize != strUTFScript.size())
                    {
                        uiSize = strUTFScript.size();
                        g_pClientGame->GetScriptDebugging()->LogWarning(m_pLuaVM->GetVirtualMachine(),
                                                                        xorstr_("Script '%s' is not encoded in UTF-8.  Loading as ANSI..."),
                            strNiceFilename.c_str());
                    }
                }
                else
                {
                    strUTFScript = std::string(cpBuffer, uiSize);
                }

                DECRYPT_BUFFER(strUTFScript, uiSize);
                DECRYPT_BUFFER(const_cast<char*>(cpBuffer), uiSize);

                // Run the script
                const bool loadFailed = m_pLuaVM->LuaLoadBuffer(m_pLuaVM->GetVirtualMachine(), bUTF8 ? cpBuffer : strUTFScript.c_str(), uiSize,
                                                                SString(xorstr_("@%s"), *strNiceFilename).c_str(), strLuaKey);

                // Clear raw script from memory
                std::fill(strUTFScript.begin(), strUTFScript.end(), 0);

                if (loadFailed)
                {
                    // Print the error
                    std::string strRes = lua_tostring(m_pLuaVM->GetVirtualMachine(), -1);
                    if (strRes.length())
                    {
                        CLogger::LogPrintf(xorstr_("SCRIPT ERROR: %s\n"), strRes.c_str());
                        g_pClientGame->GetScriptDebugging()->LogError(m_pLuaVM->GetVirtualMachine(), xorstr_("Loading script failed: %s"), strRes.c_str());
                    }
                    else
                    {
                        CLogger::LogPrint(xorstr_("SCRIPT ERROR: Unknown\n"));
                        g_pClientGame->GetScriptDebugging()->LogError(m_pLuaVM->GetVirtualMachine(), xorstr_("Loading script failed for unknown reason"));
                    }
                }
                else
                {
                    m_pLuaVM->ResetInstructionCount();
                    int luaSavedTop = lua_gettop(m_pLuaVM->GetVirtualMachine());
                    int iret = m_pLuaVM->PCall(m_pLuaVM->GetVirtualMachine(), 0, LUA_MULTRET, 0);
                    if (iret == LUA_ERRRUN || iret == LUA_ERRMEM)
                    {
                        SString strRes = lua_tostring(m_pLuaVM->GetVirtualMachine(), -1);
                        g_pClientGame->GetScriptDebugging()->LogPCallError(m_pLuaVM->GetVirtualMachine(), strRes, true);
                    }

                    // Cleanup any return values
                    if (lua_gettop(m_pLuaVM->GetVirtualMachine()) > luaSavedTop)
                        lua_settop(m_pLuaVM->GetVirtualMachine(), luaSavedTop);
                }
                // m_pLuaVM->LoadScriptFromBuffer(pBufferData, buffer.size(), pResourceFile->GetName(), strLuaKey);
            }
            else
            {
                g_pCore->GetModManager()->RequestUnload();
                g_pCore->GetConsole()->Print(xorstr_("Error: Failed to load game resource! #1\n"));
                g_pCore->ShowMessageBox(_(xorstr_("Error")), _(xorstr_("@ui_error_loading_resources")));

                HandleDownloadedFileTrouble(pResourceFile, true);
            }

            // std::fill_n(pBufferData, buffer.size(), 0);

            DECLARE_PROFILER_SECTION(OnPostLoadScript)
        }
        else if (pResourceFile->IsAutoDownload())
        {
            // Check the file contents
            if (CChecksum::GenerateChecksumFromFileUnsafe(pResourceFile->GetName()) == pResourceFile->GetServerChecksum())
            {
            }
            else
            {
                g_pCore->GetModManager()->RequestUnload();
                g_pCore->GetConsole()->Print(xorstr_("Error: Failed to load game resource! #1\n"));
                g_pCore->ShowMessageBox(_(xorstr_("Error")), _(xorstr_("@ui_error_loading_resources")));

                HandleDownloadedFileTrouble(pResourceFile, false);
            }
        }
    }

    // Set active flag
    m_bActive = true;
    m_bStarting = false;

    // Did we get a resource root entity?
    if (m_pResourceEntity)
    {
        // Call the Lua "onClientResourceStart" event
        CLuaArguments Arguments;
        Arguments.PushResource(this);
        m_pResourceEntity->CallEvent(xorstr_("onClientResourceStart"), Arguments, true);

        NetBitStreamInterface* pBitStream = g_pNet->AllocateNetBitStream();
        if (pBitStream)
        {
            if (pBitStream->Can(eBitStreamVersion::OnPlayerResourceStart))
            {
                // Write resource net ID
                pBitStream->Write(GetNetID());

                g_pNet->SendPacket(PACKET_ID_PLAYER_RESOURCE_START, pBitStream, PACKET_PRIORITY_HIGH, PACKET_RELIABILITY_RELIABLE_ORDERED);
            }

            g_pNet->DeallocateNetBitStream(pBitStream);
        }
    }
    else
        assert(0);
}

void CResource::Stop()
{
    m_bStarting = false;
    m_bStopping = true;
    CLuaArguments Arguments;
    Arguments.PushResource(this);
    m_pResourceEntity->CallEvent(xorstr_("onClientResourceStop"), Arguments, true);
}

SString CResource::GetState()
{
    if (m_bStarting)
        return xorstr_("starting");
    else if (m_bStopping)
        return xorstr_("stopping");
    else if (m_bActive)
        return xorstr_("running");
    else
        return xorstr_("loaded");
}

void CResource::DeleteClientChildren()
{
    // Run this on our resource entity if we have one
    if (m_pResourceEntity)
        m_pResourceEntity->DeleteClientChildren();
}

void CResource::ShowCursor(bool bShow, bool bToggleControls)
{
    // Different cursor showing state than earlier?
    if (bShow != m_bShowingCursor)
    {
        // Going to show the cursor?
        if (bShow)
        {
            // Increase the cursor ref count
            m_iShowingCursor += 1;
        }
        else
        {
            // Decrease the cursor ref count
            m_iShowingCursor -= 1;
        }

        // Update our showing cursor state
        m_bShowingCursor = bShow;

        // Show cursor if more than 0 resources wanting the cursor on
        g_pCore->ForceCursorVisible(m_iShowingCursor > 0, bToggleControls);
        g_pClientGame->SetCursorEventsEnabled(m_iShowingCursor > 0);
    }
}

SString CResource::GetResourceDirectoryPath(eAccessType accessType, const SString& strMetaPath)
{
    // See if private files should be moved to a new directory
    if (accessType == ACCESS_PRIVATE)
    {
        if (!m_strResourcePrivateDirectoryPathOld.empty())
        {
            SString strNewFilePath = PathJoin(m_strResourcePrivateDirectoryPath, strMetaPath);
            SString strOldFilePath = PathJoin(m_strResourcePrivateDirectoryPathOld, strMetaPath);

            if (FileExists(strOldFilePath))
            {
                if (FileExists(strNewFilePath))
                {
                    // If file exists in old and new, delete from old
                    OutputDebugLine(SString("Deleting %s", *strOldFilePath));
                    FileDelete(strOldFilePath);
                }
                else
                {
                    // If file exists in old only, move from old to new
                    OutputDebugLine(SString("Moving %s to %s", *strOldFilePath, *strNewFilePath));
                    MakeSureDirExists(strNewFilePath);
                    FileRename(strOldFilePath, strNewFilePath);
                }
            }
        }
        return PathJoin(m_strResourcePrivateDirectoryPath, strMetaPath);
    }
    return PathJoin(m_strResourceDirectoryPath, strMetaPath);
}

CResourceFile* CResource::GetResourceFile(const SString& relativePath) const
{
    for (CResourceFile* resourceFile : m_ResourceFiles)
    {
        if (!stricmp(relativePath.c_str(), resourceFile->GetShortName()))
        {
            return resourceFile;
        }
    }

    return nullptr;
}

void CResource::LoadNoClientCacheScript(const char* chunk, unsigned int len, const SString& strFilename)
{
    if (m_usRemainingNoClientCacheScripts > 0)
    {
        --m_usRemainingNoClientCacheScripts;

        // Store for later
        m_NoClientCacheScriptList.push_back(SNoClientCacheScript());
        SNoClientCacheScript& item = m_NoClientCacheScriptList.back();
        item.buffer = CBuffer(chunk, len);
        item.strFilename = strFilename;

        if (m_usRemainingNoClientCacheScripts == 0 && m_bLoadAfterReceivingNoClientCacheScripts)
        {
            m_bLoadAfterReceivingNoClientCacheScripts = false;
            Load();
        }
    }
}

//
// Add element to the default element group
//
void CResource::AddToElementGroup(CClientEntity* pElement)
{
    if (m_pDefaultElementGroup)
    {
        m_pDefaultElementGroup->Add(pElement);
    }
}

//
// Handle when things go wrong
//
void CResource::HandleDownloadedFileTrouble(CResourceFile* pResourceFile, bool bScript)
{
    auto checksumResult = CChecksum::GenerateChecksumFromFile(pResourceFile->GetName());

    SString errorMessage;
    if (std::holds_alternative<std::string>(checksumResult))
        errorMessage = std::get<std::string>(checksumResult);
    else
    {
        CChecksum checksum = std::get<CChecksum>(checksumResult);

        // Compose message
        uint    uiGotFileSize = (uint)FileSize(pResourceFile->GetName());
        SString strGotMd5 = ConvertDataToHexString(checksum.md5.data, sizeof(MD5));
        SString strWantedMd5 = ConvertDataToHexString(pResourceFile->GetServerChecksum().md5.data, sizeof(MD5));
        errorMessage = SString(xorstr_("Got size:%d MD5:%s, wanted MD5:%s"), uiGotFileSize, *strGotMd5, *strWantedMd5);
    }

    SString strFilename = ExtractFilename(PathConform(pResourceFile->GetShortName()));
    SString strMessage = SString(xorstr_("HTTP server file mismatch! (%s) %s [%s]"), GetName(), *strFilename, *errorMessage);

    // Log to the server & client console
    g_pClientGame->TellServerSomethingImportant(bScript ? 1002 : 1013, strMessage, 4);
    g_pCore->GetConsole()->Printf(xorstr_("Download error: %s"), *strMessage);
}
