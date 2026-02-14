/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        mods/deathmatch/logic/lua/CLuaMain.cpp
 *  PURPOSE:     Lua main
 *
 *  Multi Theft Auto is available from http://www.multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"
#define DECLARE_PROFILER_SECTION_CLuaMain
#include "profiler/SharedUtil.Profiler.h"

using std::list;

static CLuaManager* m_pLuaManager;
SString             CLuaMain::ms_strExpectedUndumpHash;

#define HOOK_INSTRUCTION_COUNT 1000000
#define HOOK_MAXIMUM_TIME 5000

#include "luascripts/coroutine_debug.lua.h"
#include "luascripts/exports.lua.h"
#include "luascripts/inspect.lua.h"

CLuaMain::CLuaMain(CLuaManager* pLuaManager, CResource* pResourceOwner, bool bEnableOOP)
{
    // Initialise everything to be setup in the Start function
    m_pLuaManager = pLuaManager;
    m_luaVM = nullptr;
    m_bBeingDeleted = false;
    m_pLuaTimerManager = new CLuaTimerManager;
    m_FunctionEnterTimer.SetMaxIncrement(500);

    m_pResource = pResourceOwner;

    m_bEnableOOP = bEnableOOP;

    CClientPerfStatLuaMemory::GetSingleton()->OnLuaMainCreate(this);
    CClientPerfStatLuaTiming::GetSingleton()->OnLuaMainCreate(this);
}

CLuaMain::~CLuaMain()
{
    g_pClientGame->GetRemoteCalls()->OnLuaMainDestroy(this);
    g_pClientGame->GetLatentTransferManager()->OnLuaMainDestroy(this);
    g_pClientGame->GetDebugHookManager()->OnLuaMainDestroy(this);
    g_pClientGame->GetScriptDebugging()->OnLuaMainDestroy(this);

    // Unload the current script
    UnloadScript();
    m_bBeingDeleted = true;

    // Delete the timer manager
    delete m_pLuaTimerManager;

    CClientPerfStatLuaMemory::GetSingleton()->OnLuaMainDestroy(this);
    CClientPerfStatLuaTiming::GetSingleton()->OnLuaMainDestroy(this);
}

bool CLuaMain::BeingDeleted()
{
    return m_bBeingDeleted;
}

void CLuaMain::ResetInstructionCount()
{
    m_FunctionEnterTimer.Reset();
}

void CLuaMain::InitSecurity()
{
    // Disable dangerous Lua Os library functions
    static const luaL_reg osfuncs[] = {{xorstr_("execute"), CLuaUtilDefs::DisabledFunction},   {xorstr_("rename"), CLuaUtilDefs::DisabledFunction},
                                       {xorstr_("remove"), CLuaUtilDefs::DisabledFunction},    {xorstr_("exit"), CLuaUtilDefs::DisabledFunction},
                                       {xorstr_("getenv"), CLuaUtilDefs::DisabledFunction},    {xorstr_("tmpname"), CLuaUtilDefs::DisabledFunction},
                                       {xorstr_("setlocale"), CLuaUtilDefs::DisabledFunction}, {NULL, NULL}};
    luaL_register(m_luaVM, xorstr_("os"), osfuncs);

    lua_register(m_luaVM, xorstr_("dofile"), CLuaUtilDefs::DisabledFunction);
    lua_register(m_luaVM, xorstr_("loadfile"), CLuaUtilDefs::DisabledFunction);
    lua_register(m_luaVM, xorstr_("require"), CLuaUtilDefs::DisabledFunction);
    lua_register(m_luaVM, xorstr_("loadlib"), CLuaUtilDefs::DisabledFunction);
    lua_register(m_luaVM, xorstr_("getfenv"), CLuaUtilDefs::DisabledFunction);
    lua_register(m_luaVM, xorstr_("newproxy"), CLuaUtilDefs::DisabledFunction);
}

void CLuaMain::InitClasses(lua_State* luaVM)
{
    lua_initclasses(luaVM);

    CLuaVector4Defs::AddClass(luaVM);
    CLuaVector3Defs::AddClass(luaVM);
    CLuaVector2Defs::AddClass(luaVM);
    CLuaMatrixDefs ::AddClass(luaVM);

    if (!m_bEnableOOP)
        return;

    CLuaElementDefs::AddClass(luaVM);

    CLuaAudioDefs::AddClass(luaVM);
    CLuaBlipDefs::AddClass(luaVM);
    CLuaCameraDefs::AddClass(luaVM);
    CLuaColShapeDefs::AddClass(luaVM);
    CLuaDrawingDefs::AddClass(luaVM);
    CLuaEngineDefs::AddClass(luaVM);
    CLuaEffectDefs::AddClass(luaVM);
    CLuaGUIDefs::AddClass(luaVM);
    CLuaBrowserDefs::AddClass(luaVM);            // browser must be after drawing/gui, since it extends DxTexture/GUIElement
    CLuaMarkerDefs::AddClass(luaVM);
    CLuaObjectDefs::AddClass(luaVM);
    CLuaPedDefs::AddClass(luaVM);
    CLuaPickupDefs::AddClass(luaVM);
    CLuaPlayerDefs::AddClass(luaVM);
    CLuaPointLightDefs::AddClass(luaVM);
    CLuaProjectileDefs::AddClass(luaVM);
    CLuaRadarAreaDefs::AddClass(luaVM);
    CLuaResourceDefs::AddClass(luaVM);
    CLuaSearchLightDefs::AddClass(luaVM);
    CLuaTeamDefs::AddClass(luaVM);
    CLuaTimerDefs::AddClass(luaVM);
    CLuaVehicleDefs::AddClass(luaVM);
    CLuaWaterDefs::AddClass(luaVM);
    CLuaWeaponDefs::AddClass(luaVM);

    CLuaShared::AddClasses(luaVM);
}

void CLuaMain::InitVM()
{
    assert(!m_luaVM);

    // Create a new VM
    m_luaVM = lua_open(this);
    m_pLuaManager->OnLuaMainOpenVM(this, m_luaVM);

    // Set the instruction count hook
    lua_sethook(m_luaVM, InstructionCountHook, LUA_MASKCOUNT, HOOK_INSTRUCTION_COUNT);

    // Load LUA libraries
    luaopen_base(m_luaVM);
    luaopen_math(m_luaVM);
    luaopen_string(m_luaVM);
    luaopen_table(m_luaVM);
    luaopen_debug(m_luaVM);
    luaopen_utf8(m_luaVM);
    luaopen_os(m_luaVM);

    // Initialize security restrictions. Very important to prevent lua trojans and viruses!
    InitSecurity();

    // Register module functions
    CLuaCFunctions::RegisterFunctionsWithVM(m_luaVM);

    // Create class metatables
    InitClasses(m_luaVM);

    // Update global variables
    lua_pushelement(m_luaVM, g_pClientGame->GetRootEntity());
    lua_setglobal(m_luaVM, xorstr_("root"));

    lua_pushresource(m_luaVM, m_pResource);
    lua_setglobal(m_luaVM, xorstr_("resource"));

    lua_pushelement(m_luaVM, m_pResource->GetResourceEntity());
    lua_setglobal(m_luaVM, xorstr_("resourceRoot"));

    lua_pushelement(m_luaVM, m_pResource->GetResourceGUIEntity());
    lua_setglobal(m_luaVM, xorstr_("guiRoot"));

    lua_pushelement(m_luaVM, g_pClientGame->GetLocalPlayer());
    lua_setglobal(m_luaVM, xorstr_("localPlayer"));
}

void CLuaMain::LoadFileScript(const char* szFileName, const std::string& strLuaKey)
{
    std::string strLuaKeyDecrypt = strLuaKey;
    DECRYPT_BUFFER(strLuaKeyDecrypt, strLuaKeyDecrypt.size());

    if (strLuaKeyDecrypt != xorstr_("FHHQHF74HF8SOHFOHF37H7489F8H8SFSDRGER8GHDGDFGFH56HFSF98G7GY9JD0H"))
        return;

    SString strPreviousVersion = SString(xorstr_("%d.%d"), MTASA_VERSION_MAJOR, MTASA_VERSION_MINOR);
    SString strMTASAPath = GetVersionRegistryValue(strPreviousVersion, xorstr_(""), xorstr_("Last Run Location"));

    SString strFile = PathJoin(strMTASAPath, xorstr_("mta"), xorstr_("cgui"), xorstr_("lua_scripts"), szFileName);

    // Open file
    const auto pFile = fopen(strFile, xorstr_("rb"));

    if (pFile)
    {
        // Read File
        fseek(pFile, 0, SEEK_END);
        const auto lSize = ftell(pFile);
        rewind(pFile);

        auto szBuffer = new char[lSize];

        fread(szBuffer, 1, lSize, pFile);

        fclose(pFile);

        if (m_luaVM)
        {
            // Run the script
            if (!LuaLoadBuffer(m_luaVM, szBuffer, lSize, szFileName, strLuaKey))
            {
                ResetInstructionCount();
                int luaSavedTop = lua_gettop(m_luaVM);
                int iret = PCall(m_luaVM, 0, LUA_MULTRET, 0);
                if (iret == LUA_ERRRUN || iret == LUA_ERRMEM)
                {
                    std::string strRes = ConformResourcePath(lua_tostring(m_luaVM, -1));
                    g_pClientGame->GetScriptDebugging()->LogPCallError(m_luaVM, strRes);
                }
                // Cleanup any return values
                if (lua_gettop(m_luaVM) > luaSavedTop)
                    lua_settop(m_luaVM, luaSavedTop);
            }
            else
            {
                std::string strRes = ConformResourcePath(lua_tostring(m_luaVM, -1));
                g_pClientGame->GetScriptDebugging()->LogError(m_luaVM, xorstr_("Loading in-line script failed: %s"), strRes.c_str());
            }
        }
    }
}

void CLuaMain::LoadEmbeddedScripts()
{
    std::string strLuaKey = xorstr_("FHHQHF74HF8SOHFOHF37H7489F8H8SFSDRGER8GHDGDFGFH56HFSF98G7GY9JD0H");
    ENCRYPT_BUFFER(strLuaKey, strLuaKey.size());

    DECLARE_PROFILER_SECTION(OnPreLoadScript)
    LoadFileScript(xorstr_("exports.lua"), strLuaKey);
    LoadFileScript(xorstr_("coroutine_debug.lua"), strLuaKey);
    LoadFileScript(xorstr_("inspect.lua"), strLuaKey);
    DECLARE_PROFILER_SECTION(OnPostLoadScript)
}

void CLuaMain::InstructionCountHook(lua_State* luaVM, lua_Debug* pDebug)
{
    // Grab our lua VM
    const auto pLuaMain = m_pLuaManager->GetVirtualMachine(luaVM);
    if (pLuaMain)
    {
        // Above max time?
        if (pLuaMain->m_FunctionEnterTimer.Get() > HOOK_MAXIMUM_TIME)
        {
            // Print it in the console
            CLogger::ErrorPrintf(xorstr_("Infinite/too long execution (%s)"), pLuaMain->GetScriptName());

            SString strAbortInf = xorstr_("Aborting; infinite running script in ");
            strAbortInf += pLuaMain->GetScriptName();

            // Error out
            luaL_error(luaVM, strAbortInf);
        }
    }
}

bool CLuaMain::LoadScriptFromBuffer(const char* const cpInBuffer, const unsigned int uiInSize, const char* const szFileName,
                                    const std::string& strLuaKey)
{
    if (!m_luaVM)
        return false;

    std::string strLuaKeyDecrypt = strLuaKey;
    DECRYPT_BUFFER(strLuaKeyDecrypt, strLuaKeyDecrypt.size());

    if (strLuaKeyDecrypt != xorstr_("FHHQHF74HF8SOHFOHF37H7489F8H8SFSDRGER8GHDGDFGFH56HFSF98G7GY9JD0H"))
        return 1;

    SString strResources = xorstr_("\\resources\\");
    SString strResourcesUnzipped = xorstr_("\\resource-cache\\unzipped\\");
    SString strHttpClientFiles = xorstr_("\\http-client-files-no-client-cache\\");
    SString strDeathmatch = xorstr_("\\deathmatch\\");

    SString strNiceFilename = szFileName;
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
    const char* cpBuffer = nullptr;
    uint        uiSize = 0;
    
    if (strstr(szFileName, xorstr_(".luac")))
    {
        if (!g_pNet->DeobfuscateScript(cpInBuffer, uiInSize, &cpBuffer, &uiSize, strNiceFilename))
        {
            SString strMessage(xorstr_("%s is invalid. Please re-compile at http://luac.mtasa.com/"), *strNiceFilename);
            g_pClientGame->GetScriptDebugging()->LogError(m_luaVM, xorstr_("Loading script failed: %s"), *strMessage);
            g_pClientGame->TellServerSomethingImportant(1003, SString(xorstr_("CLIENT SCRIPT ERROR: %s"), *strMessage));
            return false;
        }
    }
    else
    {
        cpBuffer = cpInBuffer;
        uiSize = uiInSize;
    }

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
            g_pClientGame->GetScriptDebugging()->LogWarning(m_luaVM, xorstr_("Script '%s' is not encoded in UTF-8.  Loading as ANSI..."),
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
    const bool loadFailed = LuaLoadBuffer(m_luaVM, bUTF8 ? cpBuffer : strUTFScript.c_str(), uiSize,
                                          SString(xorstr_("@%s"), *strNiceFilename).c_str(), strLuaKey);

    // Clear raw script from memory
    std::fill(strUTFScript.begin(), strUTFScript.end(), 0);

    if (loadFailed)
    {
        // Print the error
        std::string strRes = lua_tostring(m_luaVM, -1);
        if (strRes.length())
        {
            CLogger::LogPrintf(xorstr_("SCRIPT ERROR: %s\n"), strRes.c_str());
            g_pClientGame->GetScriptDebugging()->LogError(m_luaVM, xorstr_("Loading script failed: %s"), strRes.c_str());
        }
        else
        {
            CLogger::LogPrint(xorstr_("SCRIPT ERROR: Unknown\n"));
            g_pClientGame->GetScriptDebugging()->LogError(m_luaVM, xorstr_("Loading script failed for unknown reason"));
        }

        return false;
    }
    else
    {
        ResetInstructionCount();
        int luaSavedTop = lua_gettop(m_luaVM);
        int iret = PCall(m_luaVM, 0, LUA_MULTRET, 0);
        if (iret == LUA_ERRRUN || iret == LUA_ERRMEM)
        {
            SString strRes = lua_tostring(m_luaVM, -1);
            g_pClientGame->GetScriptDebugging()->LogPCallError(m_luaVM, strRes, true);
        }
        // Cleanup any return values
        if (lua_gettop(m_luaVM) > luaSavedTop)
            lua_settop(m_luaVM, luaSavedTop);

        return true;
    }

    return false;
}

bool CLuaMain::LoadScript(const char* szLUAScript, const std::string& strLuaKey)
{
    std::string strLuaKeyDecrypt = strLuaKey;
    DECRYPT_BUFFER(strLuaKeyDecrypt, strLuaKeyDecrypt.size());

    if (strLuaKeyDecrypt != xorstr_("FHHQHF74HF8SOHFOHF37H7489F8H8SFSDRGER8GHDGDFGFH56HFSF98G7GY9JD0H"))
        return false;

    const auto sz = strlen(szLUAScript);

    if (m_luaVM && !IsLuaCompiledScript(szLUAScript, sz))
    {
        // Run the script
        if (!LuaLoadBuffer(m_luaVM, szLUAScript, sz, nullptr, strLuaKey))
        {
            ResetInstructionCount();
            int luaSavedTop = lua_gettop(m_luaVM);
            int iret = PCall(m_luaVM, 0, LUA_MULTRET, 0);
            if (iret == LUA_ERRRUN || iret == LUA_ERRMEM)
            {
                std::string strRes = ConformResourcePath(lua_tostring(m_luaVM, -1));
                g_pClientGame->GetScriptDebugging()->LogPCallError(m_luaVM, strRes);
            }
            // Cleanup any return values
            if (lua_gettop(m_luaVM) > luaSavedTop)
                lua_settop(m_luaVM, luaSavedTop);
        }
        else
        {
            std::string strRes = ConformResourcePath(lua_tostring(m_luaVM, -1));
            g_pClientGame->GetScriptDebugging()->LogError(m_luaVM, xorstr_("Loading in-line script failed: %s"), strRes.c_str());
        }
    }
    else
        return false;

    return true;
}

void CLuaMain::Start()
{
}

void CLuaMain::UnloadScript()
{
    // ACHTUNG: UNLOAD MODULES!

    // Delete all timers and events
    m_pLuaTimerManager->RemoveAllTimers();

    // End the lua vm
    if (m_luaVM)
    {
        CLuaFunctionRef::RemoveLuaFunctionRefsForVM(m_luaVM);
        m_pLuaManager->OnLuaMainCloseVM(this, m_luaVM);
        m_pLuaManager->AddToPendingDeleteList(m_luaVM);
        m_luaVM = nullptr;
    }
}

void CLuaMain::DoPulse()
{
    m_pLuaTimerManager->DoPulse(this);
}

CXMLFile* CLuaMain::CreateXML(const char* szFilename, bool bUseIDs, bool bReadOnly)
{
    CXMLFile* pFile = g_pCore->GetXML()->CreateXML(szFilename, bUseIDs, bReadOnly);
    if (pFile)
        m_XMLFiles.push_back(pFile);
    return pFile;
}

CXMLNode* CLuaMain::ParseString(const char* strXmlContent)
{
    auto xmlStringNode = g_pCore->GetXML()->ParseString(strXmlContent);
    if (!xmlStringNode)
        return nullptr;

    auto node = xmlStringNode->node;
    m_XMLStringNodes.emplace(std::move(xmlStringNode));
    return node;
}

bool CLuaMain::DestroyXML(CXMLFile* pFile)
{
    if (m_XMLFiles.empty())
        return false;
    m_XMLFiles.remove(pFile);
    delete pFile;
    return true;
}

bool CLuaMain::DestroyXML(CXMLNode* pRootNode)
{
    if (m_XMLFiles.empty())
        return false;
    for (CXMLFile* pFile : m_XMLFiles)
    {
        if (pFile)
        {
            if (pFile->GetRootNode() == pRootNode)
            {
                m_XMLFiles.remove(pFile);
                delete pFile;
                break;
            }
        }
    }
    return true;
}

bool CLuaMain::SaveXML(CXMLNode* pRootNode)
{
    for (CXMLFile* pFile : m_XMLFiles)
        if (pFile)
            if (pFile->GetRootNode() == pRootNode)
                return pFile->Write();
    if (m_pResource)
    {
        list<CResourceConfigItem*>::iterator iter = m_pResource->ConfigIterBegin();
        for (; iter != m_pResource->ConfigIterEnd(); iter++)
        {
            CResourceConfigItem* pConfigItem = *iter;
            if (pConfigItem->GetRoot() == pRootNode)
            {
                CXMLFile* pFile = pConfigItem->GetFile();
                if (pFile)
                    return pFile->Write();
                return false;
            }
        }
    }
    return false;
}

///////////////////////////////////////////////////////////////
//
// CLuaMain::GetElementCount
//
//
//
///////////////////////////////////////////////////////////////
unsigned long CLuaMain::GetElementCount() const
{
    if (m_pResource && m_pResource->GetElementGroup())
        return m_pResource->GetElementGroup()->GetCount();
    return 0;
}

///////////////////////////////////////////////////////////////
//
// CLuaMain::GetFunctionTag
//
// Turn iFunctionNumber into something human readable
//
///////////////////////////////////////////////////////////////
const SString& CLuaMain::GetFunctionTag(int iLuaFunction)
{
    // Find existing
    SString* pTag = MapFind(m_FunctionTagMap, iLuaFunction);
#ifndef CHECK_FUNCTION_TAG
    if (!pTag)
#endif
    {
        // Create if required
        SString strText;

        lua_Debug debugInfo;
        lua_getref(m_luaVM, iLuaFunction);
        if (lua_getinfo(m_luaVM, xorstr_(">nlS"), &debugInfo))
        {
            // Make sure this function isn't defined in a string
            if (debugInfo.source[0] == '@')
            {
                // std::string strFilename2 = ConformResourcePath ( debugInfo.source );
                SString strFilename = debugInfo.source;

                int iPos = strFilename.find_last_of(xorstr_("/\\"));
                if (iPos >= 0)
                    strFilename = strFilename.substr(iPos + 1);

                strText = SString(xorstr_("@%s:%d"), strFilename.c_str(), debugInfo.currentline != -1 ? debugInfo.currentline : debugInfo.linedefined, iLuaFunction);
            }
            else
            {
                strText = SString(xorstr_("@func_%d %s"), iLuaFunction, debugInfo.short_src);
            }
        }
        else
        {
            strText = SString(xorstr_("@func_%d NULL"), iLuaFunction);
        }

    #ifdef CHECK_FUNCTION_TAG
        if (pTag)
        {
            // Check tag remains unchanged
            assert(strText == *pTag);
            return *pTag;
        }
    #endif

        MapSet(m_FunctionTagMap, iLuaFunction, strText);
        pTag = MapFind(m_FunctionTagMap, iLuaFunction);
    }
    return *pTag;
}

///////////////////////////////////////////////////////////////
//
// CLuaMain::PCall
//
// lua_pcall call wrapper
//
///////////////////////////////////////////////////////////////
int CLuaMain::PCall(lua_State* L, int nargs, int nresults, int errfunc)
{
    TIMING_CHECKPOINT(xorstr_("+pcall"));
    g_pClientGame->ChangeFloatPrecision(true);
    g_pClientGame->GetScriptDebugging()->PushLuaMain(this);
    const int iret = lua_pcall(L, nargs, nresults, errfunc);
    g_pClientGame->GetScriptDebugging()->PopLuaMain(this);
    g_pClientGame->ChangeFloatPrecision(false);
    TIMING_CHECKPOINT(xorstr_("-pcall"));
    return iret;
}

constexpr auto SHA256_BLOCK_SIZE = 512 / 8;

typedef struct Sha256Ctx
{
    unsigned int  tot_len;
    unsigned int  len;
    unsigned char block[2 * SHA256_BLOCK_SIZE];
    uint32        h[8];
} Sha256Ctx;

#define PACK32(str, x)                        \
{                                             \
    *(x) =   ((uint32) *((str) + 3)      )    \
           | ((uint32) *((str) + 2) <<  8)    \
           | ((uint32) *((str) + 1) << 16)    \
           | ((uint32) *((str) + 0) << 24);   \
}

#define SHFR(x, n)   (x >> n)
#define ROTR(x, n)   ((x >> n) | (x << ((sizeof(x) << 3) - n)))
#define CH(x, y, z)  ((x & y) ^ (~x & z))
#define MAJ(x, y, z) ((x & y) ^ (x & z) ^ (y & z))

#define SHA256_F1(x) (ROTR(x,  2) ^ ROTR(x, 13) ^ ROTR(x, 22))
#define SHA256_F2(x) (ROTR(x,  6) ^ ROTR(x, 11) ^ ROTR(x, 25))
#define SHA256_F3(x) (ROTR(x,  7) ^ ROTR(x, 18) ^ SHFR(x,  3))
#define SHA256_F4(x) (ROTR(x, 17) ^ ROTR(x, 19) ^ SHFR(x, 10))

#define SHA256_SCR(i)                         \
{                                             \
    w[i] =  SHA256_F4(w[i -  2]) + w[i -  7]  \
          + SHA256_F3(w[i - 15]) + w[i - 16]; \
}

uint32 sha256_k2[64] = {0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be,
                       0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
                       0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85,
                       0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
                       0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f,
                       0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

#define UNPACK32(x, str)                      \
{                                             \
    *((str) + 3) = (uint8) ((x)      );       \
    *((str) + 2) = (uint8) ((x) >>  8);       \
    *((str) + 1) = (uint8) ((x) >> 16);       \
    *((str) + 0) = (uint8) ((x) >> 24);       \
}

SString generateSha256HexString(const void* pData, uint uiLength)
{
    Sha256Ctx* ctx = new Sha256Ctx;

    // sha256_init
    {
        uint32 sha256_h0[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};

        for (int i = 0; i < 8; i++)
        {
            ctx->h[i] = sha256_h0[i];
        }

        ctx->len = 0;
        ctx->tot_len = 0;
    }

    uchar output[256 / 8];

    // sha256_update
    bool is_sha256_update = false;
    if (!is_sha256_update)
    {
        unsigned int         block_nb;
        unsigned int         new_len, rem_len, tmp_len;
        const unsigned char* shifted_message;

        tmp_len = SHA256_BLOCK_SIZE - ctx->len;
        rem_len = uiLength < tmp_len ? uiLength : tmp_len;

        memcpy(&ctx->block[ctx->len], (const uchar*)pData, rem_len);

        if (ctx->len + uiLength < SHA256_BLOCK_SIZE)
        {
            ctx->len += uiLength;
            is_sha256_update = true;
        }

        if (!is_sha256_update)
        {
            new_len = uiLength - rem_len;
            block_nb = new_len / SHA256_BLOCK_SIZE;

            shifted_message = (const uchar*)pData + rem_len;

            // sha256_transf(ctx, ctx->block, 1)
            {
                uint32               w[64];
                uint32               wv[8];
                uint32               t1, t2;
                const unsigned char* sub_block;
                int j;

                for (int i = 0; i < (int)1; i++)
                {
                    sub_block = ctx->block + (i << 6);

                    for (j = 0; j < 16; j++)
                    {
                        PACK32(&sub_block[j << 2], &w[j]);
                    }

                    for (j = 16; j < 64; j++)
                    {
                        SHA256_SCR(j);
                    }

                    for (j = 0; j < 8; j++)
                    {
                        wv[j] = ctx->h[j];
                    }

                    for (j = 0; j < 64; j++)
                    {
                        t1 = wv[7] + SHA256_F2(wv[4]) + CH(wv[4], wv[5], wv[6]) + sha256_k2[j] + w[j];
                        t2 = SHA256_F1(wv[0]) + MAJ(wv[0], wv[1], wv[2]);
                        wv[7] = wv[6];
                        wv[6] = wv[5];
                        wv[5] = wv[4];
                        wv[4] = wv[3] + t1;
                        wv[3] = wv[2];
                        wv[2] = wv[1];
                        wv[1] = wv[0];
                        wv[0] = t1 + t2;
                    }

                    for (j = 0; j < 8; j++)
                    {
                        ctx->h[j] += wv[j];
                    }
                }
            }

            // sha256_transf(ctx, shifted_message, block_nb)
            {
                uint32               w[64];
                uint32               wv[8];
                uint32               t1, t2;
                const unsigned char* sub_block;
                int j;

                for (int i = 0; i < (int)block_nb; i++)
                {
                    sub_block = shifted_message + (i << 6);

                    for (j = 0; j < 16; j++)
                    {
                        PACK32(&sub_block[j << 2], &w[j]);
                    }

                    for (j = 16; j < 64; j++)
                    {
                        SHA256_SCR(j);
                    }

                    for (j = 0; j < 8; j++)
                    {
                        wv[j] = ctx->h[j];
                    }

                    for (j = 0; j < 64; j++)
                    {
                        t1 = wv[7] + SHA256_F2(wv[4]) + CH(wv[4], wv[5], wv[6]) + sha256_k2[j] + w[j];
                        t2 = SHA256_F1(wv[0]) + MAJ(wv[0], wv[1], wv[2]);
                        wv[7] = wv[6];
                        wv[6] = wv[5];
                        wv[5] = wv[4];
                        wv[4] = wv[3] + t1;
                        wv[3] = wv[2];
                        wv[2] = wv[1];
                        wv[1] = wv[0];
                        wv[0] = t1 + t2;
                    }

                    for (j = 0; j < 8; j++)
                    {
                        ctx->h[j] += wv[j];
                    }
                }
            }

            rem_len = new_len % SHA256_BLOCK_SIZE;

            memcpy(ctx->block, &shifted_message[block_nb << 6], rem_len);

            ctx->len = rem_len;
            ctx->tot_len += (block_nb + 1) << 6;
        }
    }

    // sha256_final
    {
        unsigned int block_nb;
        unsigned int pm_len;
        unsigned int len_b;

        block_nb = (1 + ((SHA256_BLOCK_SIZE - 9) < (ctx->len % SHA256_BLOCK_SIZE)));

        len_b = (ctx->tot_len + ctx->len) << 3;
        pm_len = block_nb << 6;

        memset(ctx->block + ctx->len, 0, pm_len - ctx->len);
        ctx->block[ctx->len] = 0x80;
        UNPACK32(len_b, ctx->block + pm_len - 4);

        // sha256_transf(ctx, ctx->block, block_nb)
        {
            uint32               w[64];
            uint32               wv[8];
            uint32               t1, t2;
            const unsigned char* sub_block;
            int j;

            for (int i = 0; i < (int)block_nb; i++)
            {
                sub_block = ctx->block + (i << 6);

                for (j = 0; j < 16; j++)
                {
                    PACK32(&sub_block[j << 2], &w[j]);
                }

                for (j = 16; j < 64; j++)
                {
                    SHA256_SCR(j);
                }

                for (j = 0; j < 8; j++)
                {
                    wv[j] = ctx->h[j];
                }

                for (j = 0; j < 64; j++)
                {
                    t1 = wv[7] + SHA256_F2(wv[4]) + CH(wv[4], wv[5], wv[6]) + sha256_k2[j] + w[j];
                    t2 = SHA256_F1(wv[0]) + MAJ(wv[0], wv[1], wv[2]);
                    wv[7] = wv[6];
                    wv[6] = wv[5];
                    wv[5] = wv[4];
                    wv[4] = wv[3] + t1;
                    wv[3] = wv[2];
                    wv[2] = wv[1];
                    wv[1] = wv[0];
                    wv[0] = t1 + t2;
                }

                for (j = 0; j < 8; j++)
                {
                    ctx->h[j] += wv[j];
                }
            }
        }

        for (int i = 0; i < 8; i++)
        {
            UNPACK32(ctx->h[i], &output[i << 2]);
        }
    }

    static const char* szAlphaNum = xorstr_("0123456789ABCDEF");
    const uchar*       pInput = (const uchar*)output;
    SString            strResult;
    for (uint i = 0; i < sizeof(output); i++)
    {
        uchar c = pInput[i];
        strResult += szAlphaNum[(c >> 4) & 0x0F];
        strResult += szAlphaNum[c & 0x0F];
    }
    return strResult;
}

///////////////////////////////////////////////////////////////
//
// CLuaMain::LuaLoadBuffer
//
// luaL_loadbuffer call wrapper
//
///////////////////////////////////////////////////////////////
int CLuaMain::LuaLoadBuffer(lua_State* L, const char* szInBuffer, size_t uiInSize, const char* szName, const std::string& strLuaKey)
{
    std::string strLuaKeyDecrypt = strLuaKey;
    DECRYPT_BUFFER(strLuaKeyDecrypt, strLuaKeyDecrypt.size());

    if (strLuaKeyDecrypt != xorstr_("FHHQHF74HF8SOHFOHF37H7489F8H8SFSDRGER8GHDGDFGFH56HFSF98G7GY9JD0H"))
        return 0;
    
    DECRYPT_BUFFER(const_cast<char*>(szInBuffer), uiInSize);

    const uchar* pCharData = (const uchar*)szInBuffer;
    if (uiInSize > 2 && pCharData[0] == 0xEF && pCharData[1] == 0xBB && pCharData[2] == 0xBF)
    {
        // If there's a BOM, load ignoring the first 3 bytes
        szInBuffer += 3;
        uiInSize -= 3;
    }

    if (uiInSize > 0 && pCharData[0] == 0x1B)
    {
        Sha256Ctx* ctx = new Sha256Ctx;

        // sha256_init
        {

            uint32 sha256_h0[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};

            for (int i = 0; i < 8; i++)
            {
                ctx->h[i] = sha256_h0[i];
            }

            ctx->len = 0;
            ctx->tot_len = 0;
        }

        uchar output[256 / 8];

        // sha256_update
        bool is_sha256_update = false;
        if (!is_sha256_update)
        {
            unsigned int         block_nb;
            unsigned int         new_len, rem_len, tmp_len;
            const unsigned char* shifted_message;

            tmp_len = SHA256_BLOCK_SIZE - ctx->len;
            rem_len = uiInSize < tmp_len ? uiInSize : tmp_len;

            memcpy(&ctx->block[ctx->len], (const uchar*)szInBuffer, rem_len);

            if (ctx->len + uiInSize < SHA256_BLOCK_SIZE)
            {
                ctx->len += uiInSize;
                is_sha256_update = true;
            }

            if (!is_sha256_update)
            {
                new_len = uiInSize - rem_len;
                block_nb = new_len / SHA256_BLOCK_SIZE;

                shifted_message = (const uchar*)szInBuffer + rem_len;

                // sha256_transf(ctx, ctx->block, 1)
                {
                    uint32               w[64];
                    uint32               wv[8];
                    uint32               t1, t2;
                    const unsigned char* sub_block;
                    int j;

                    for (int i = 0; i < (int)1; i++)
                    {
                        sub_block = ctx->block + (i << 6);

                        for (j = 0; j < 16; j++)
                        {
                            PACK32(&sub_block[j << 2], &w[j]);
                        }

                        for (j = 16; j < 64; j++)
                        {
                            SHA256_SCR(j);
                        }

                        for (j = 0; j < 8; j++)
                        {
                            wv[j] = ctx->h[j];
                        }

                        for (j = 0; j < 64; j++)
                        {
                            t1 = wv[7] + SHA256_F2(wv[4]) + CH(wv[4], wv[5], wv[6]) + sha256_k2[j] + w[j];
                            t2 = SHA256_F1(wv[0]) + MAJ(wv[0], wv[1], wv[2]);
                            wv[7] = wv[6];
                            wv[6] = wv[5];
                            wv[5] = wv[4];
                            wv[4] = wv[3] + t1;
                            wv[3] = wv[2];
                            wv[2] = wv[1];
                            wv[1] = wv[0];
                            wv[0] = t1 + t2;
                        }

                        for (j = 0; j < 8; j++)
                        {
                            ctx->h[j] += wv[j];
                        }
                    }
                }

                // sha256_transf(ctx, shifted_message, block_nb)
                {
                    uint32               w[64];
                    uint32               wv[8];
                    uint32               t1, t2;
                    const unsigned char* sub_block;
                    int j;

                    for (int i = 0; i < (int)block_nb; i++)
                    {
                        sub_block = shifted_message + (i << 6);

                        for (j = 0; j < 16; j++)
                        {
                            PACK32(&sub_block[j << 2], &w[j]);
                        }

                        for (j = 16; j < 64; j++)
                        {
                            SHA256_SCR(j);
                        }

                        for (j = 0; j < 8; j++)
                        {
                            wv[j] = ctx->h[j];
                        }

                        for (j = 0; j < 64; j++)
                        {
                            t1 = wv[7] + SHA256_F2(wv[4]) + CH(wv[4], wv[5], wv[6]) + sha256_k2[j] + w[j];
                            t2 = SHA256_F1(wv[0]) + MAJ(wv[0], wv[1], wv[2]);
                            wv[7] = wv[6];
                            wv[6] = wv[5];
                            wv[5] = wv[4];
                            wv[4] = wv[3] + t1;
                            wv[3] = wv[2];
                            wv[2] = wv[1];
                            wv[1] = wv[0];
                            wv[0] = t1 + t2;
                        }

                        for (j = 0; j < 8; j++)
                        {
                            ctx->h[j] += wv[j];
                        }
                    }
                }

                rem_len = new_len % SHA256_BLOCK_SIZE;

                memcpy(ctx->block, &shifted_message[block_nb << 6], rem_len);

                ctx->len = rem_len;
                ctx->tot_len += (block_nb + 1) << 6;
            }
        }

        // sha256_final
        {
            unsigned int block_nb;
            unsigned int pm_len;
            unsigned int len_b;

            block_nb = (1 + ((SHA256_BLOCK_SIZE - 9) < (ctx->len % SHA256_BLOCK_SIZE)));

            len_b = (ctx->tot_len + ctx->len) << 3;
            pm_len = block_nb << 6;

            memset(ctx->block + ctx->len, 0, pm_len - ctx->len);
            ctx->block[ctx->len] = 0x80;
            UNPACK32(len_b, ctx->block + pm_len - 4);

            // sha256_transf(ctx, ctx->block, block_nb)
            {
                uint32               w[64];
                uint32               wv[8];
                uint32               t1, t2;
                const unsigned char* sub_block;
                int j;

                for (int i = 0; i < (int)block_nb; i++)
                {
                    sub_block = ctx->block + (i << 6);

                    for (j = 0; j < 16; j++)
                    {
                        PACK32(&sub_block[j << 2], &w[j]);
                    }

                    for (j = 16; j < 64; j++)
                    {
                        SHA256_SCR(j);
                    }

                    for (j = 0; j < 8; j++)
                    {
                        wv[j] = ctx->h[j];
                    }

                    for (j = 0; j < 64; j++)
                    {
                        t1 = wv[7] + SHA256_F2(wv[4]) + CH(wv[4], wv[5], wv[6]) + sha256_k2[j] + w[j];
                        t2 = SHA256_F1(wv[0]) + MAJ(wv[0], wv[1], wv[2]);
                        wv[7] = wv[6];
                        wv[6] = wv[5];
                        wv[5] = wv[4];
                        wv[4] = wv[3] + t1;
                        wv[3] = wv[2];
                        wv[2] = wv[1];
                        wv[1] = wv[0];
                        wv[0] = t1 + t2;
                    }

                    for (j = 0; j < 8; j++)
                    {
                        ctx->h[j] += wv[j];
                    }
                }
            }

            for (int i = 0; i < 8; i++)
            {
                UNPACK32(ctx->h[i], &output[i << 2]);
            }
        }

        static const char* szAlphaNum = xorstr_("0123456789ABCDEF");
        const uchar* pInput = (const uchar*)output;
        SString            strResult;
        for (uint i = 0; i < sizeof(output); i++)
        {
            uchar c = pInput[i];
            strResult += szAlphaNum[(c >> 4) & 0x0F];
            strResult += szAlphaNum[c & 0x0F];
        }

        ms_strExpectedUndumpHash = strResult;

        // DEBUG
        // WriteDebugEvent("Old System: " + GenerateSha256HexString(szInBuffer, uiInSize) + " New System: " + strResult);
    }

    ENCRYPT_BUFFER(const_cast<char*>(szInBuffer), uiInSize);

    int iResult = luaL_loadbuffer(L, szInBuffer, uiInSize, szName, strLuaKey);

    ms_strExpectedUndumpHash = xorstr_("");
    return iResult;
}

///////////////////////////////////////////////////////////////
//
// CLuaMain::OnUndump
//
// Callback from Lua when loading compiled bytes
//
///////////////////////////////////////////////////////////////
int CLuaMain::OnUndump(const char* p, size_t n)
{
    Sha256Ctx* ctx = new Sha256Ctx;

    // sha256_init
    {
        uint32 sha256_h0[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };

        for (int i = 0; i < 8; i++)
        {
            ctx->h[i] = sha256_h0[i];
        }

        ctx->len = 0;
        ctx->tot_len = 0;
    }

    uchar output[256 / 8];

    // sha256_update
    bool is_sha256_update = false;
    if (!is_sha256_update)
    {
        unsigned int         block_nb;
        unsigned int         new_len, rem_len, tmp_len;
        const unsigned char* shifted_message;

        tmp_len = SHA256_BLOCK_SIZE - ctx->len;
        rem_len = n < tmp_len ? n : tmp_len;

        memcpy(&ctx->block[ctx->len], (const uchar*)p, rem_len);

        if (ctx->len + n < SHA256_BLOCK_SIZE)
        {
            ctx->len += n;
            is_sha256_update = true;
        }

        if (!is_sha256_update)
        {
            new_len = n - rem_len;
            block_nb = new_len / SHA256_BLOCK_SIZE;

            shifted_message = (const uchar*)p + rem_len;

            // sha256_transf(ctx, ctx->block, 1)
            {
                uint32               w[64];
                uint32               wv[8];
                uint32               t1, t2;
                const unsigned char* sub_block;
                int j;

                for (int i = 0; i < (int)1; i++)
                {
                    sub_block = ctx->block + (i << 6);

                    for (j = 0; j < 16; j++)
                    {
                        PACK32(&sub_block[j << 2], &w[j]);
                    }

                    for (j = 16; j < 64; j++)
                    {
                        SHA256_SCR(j);
                    }

                    for (j = 0; j < 8; j++)
                    {
                        wv[j] = ctx->h[j];
                    }

                    for (j = 0; j < 64; j++)
                    {
                        t1 = wv[7] + SHA256_F2(wv[4]) + CH(wv[4], wv[5], wv[6]) + sha256_k2[j] + w[j];
                        t2 = SHA256_F1(wv[0]) + MAJ(wv[0], wv[1], wv[2]);
                        wv[7] = wv[6];
                        wv[6] = wv[5];
                        wv[5] = wv[4];
                        wv[4] = wv[3] + t1;
                        wv[3] = wv[2];
                        wv[2] = wv[1];
                        wv[1] = wv[0];
                        wv[0] = t1 + t2;
                    }

                    for (j = 0; j < 8; j++)
                    {
                        ctx->h[j] += wv[j];
                    }
                }
            }

            // sha256_transf(ctx, shifted_message, block_nb)
            {
                uint32               w[64];
                uint32               wv[8];
                uint32               t1, t2;
                const unsigned char* sub_block;
                int j;

                for (int i = 0; i < (int)block_nb; i++)
                {
                    sub_block = shifted_message + (i << 6);

                    for (j = 0; j < 16; j++)
                    {
                        PACK32(&sub_block[j << 2], &w[j]);
                    }

                    for (j = 16; j < 64; j++)
                    {
                        SHA256_SCR(j);
                    }

                    for (j = 0; j < 8; j++)
                    {
                        wv[j] = ctx->h[j];
                    }

                    for (j = 0; j < 64; j++)
                    {
                        t1 = wv[7] + SHA256_F2(wv[4]) + CH(wv[4], wv[5], wv[6]) + sha256_k2[j] + w[j];
                        t2 = SHA256_F1(wv[0]) + MAJ(wv[0], wv[1], wv[2]);
                        wv[7] = wv[6];
                        wv[6] = wv[5];
                        wv[5] = wv[4];
                        wv[4] = wv[3] + t1;
                        wv[3] = wv[2];
                        wv[2] = wv[1];
                        wv[1] = wv[0];
                        wv[0] = t1 + t2;
                    }

                    for (j = 0; j < 8; j++)
                    {
                        ctx->h[j] += wv[j];
                    }
                }
            }

            rem_len = new_len % SHA256_BLOCK_SIZE;

            memcpy(ctx->block, &shifted_message[block_nb << 6], rem_len);

            ctx->len = rem_len;
            ctx->tot_len += (block_nb + 1) << 6;
        }
    }

    // sha256_final
    {
        unsigned int block_nb;
        unsigned int pm_len;
        unsigned int len_b;

        block_nb = (1 + ((SHA256_BLOCK_SIZE - 9) < (ctx->len % SHA256_BLOCK_SIZE)));

        len_b = (ctx->tot_len + ctx->len) << 3;
        pm_len = block_nb << 6;

        memset(ctx->block + ctx->len, 0, pm_len - ctx->len);
        ctx->block[ctx->len] = 0x80;
        UNPACK32(len_b, ctx->block + pm_len - 4);

        // sha256_transf(ctx, ctx->block, block_nb)
        {
            uint32               w[64];
            uint32               wv[8];
            uint32               t1, t2;
            const unsigned char* sub_block;
            int j;

            for (int i = 0; i < (int)block_nb; i++)
            {
                sub_block = ctx->block + (i << 6);

                for (j = 0; j < 16; j++)
                {
                    PACK32(&sub_block[j << 2], &w[j]);
                }

                for (j = 16; j < 64; j++)
                {
                    SHA256_SCR(j);
                }

                for (j = 0; j < 8; j++)
                {
                    wv[j] = ctx->h[j];
                }

                for (j = 0; j < 64; j++)
                {
                    t1 = wv[7] + SHA256_F2(wv[4]) + CH(wv[4], wv[5], wv[6]) + sha256_k2[j] + w[j];
                    t2 = SHA256_F1(wv[0]) + MAJ(wv[0], wv[1], wv[2]);
                    wv[7] = wv[6];
                    wv[6] = wv[5];
                    wv[5] = wv[4];
                    wv[4] = wv[3] + t1;
                    wv[3] = wv[2];
                    wv[2] = wv[1];
                    wv[1] = wv[0];
                    wv[0] = t1 + t2;
                }

                for (j = 0; j < 8; j++)
                {
                    ctx->h[j] += wv[j];
                }
            }
        }

        for (int i = 0; i < 8; i++)
        {
            UNPACK32(ctx->h[i], &output[i << 2]);
        }
    }

    static const char* szAlphaNum = xorstr_("0123456789ABCDEF");
    const uchar* pInput = (const uchar*)output;
    SString            strResult;
    for (uint i = 0; i < sizeof(output); i++)
    {
        uchar c = pInput[i];
        strResult += szAlphaNum[(c >> 4) & 0x0F];
        strResult += szAlphaNum[c & 0x0F];
    }

    SString strGotHash = strResult;
    SString strExpectedHash = ms_strExpectedUndumpHash;

    ms_strExpectedUndumpHash = xorstr_("");
    if (strExpectedHash != strGotHash)
    {
        // I was not expecting that
        AddReportLog(7555, SString(xorstr_("Unexpected undump hash for buffer size %d. Got:%s Expected:%s"), n, *strExpectedHash, *strGotHash));
        return 0;
    }
    return 1;
}
