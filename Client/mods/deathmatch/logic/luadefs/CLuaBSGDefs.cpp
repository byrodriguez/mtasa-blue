/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/mods/deathmatch/luadefs/CLuaBSGDefs.h
 *  PURPOSE:     Lua functions Black Sun Games
 *
 *****************************************************************************/

#include "StdInc.h"
#include "game/CStreaming.h"
#include "game/CSettings.h"
#include "CLuaBSGDefs.h"
#include <lua/CLuaCFunctions.h>
#include <lua/CLuaFunctionParser.h>

#include <luacustom/CLuaGameSettings.h>
#include <luacustom/CLuaGameStreaming.h>

void CLuaBSGDefs::LoadFunctions()
{
    struct struct_func
    {
        std::string   strFunctionName;
        lua_CFunction iFunction;
    } functions[] = {
        // Data
        {xorstr_("getPlayerData"), GetPlayerData},
        {xorstr_("getClientID"),   GetClientID},
        {xorstr_("getClientKeys"), GetClientKeys},

        // Exit game
        {xorstr_("exitGame"), GetClientExit},

        // Client Menu
        {xorstr_("setLoadingScreenVisible"), SetLoadingScreenVisible},
        {xorstr_("isLoadingScreenVisible"),  IsLoadingScreenVisible}, // NEXTRP
        {xorstr_("setButtonConnectVisible"), SetModeButtonConnect}, // NEXTRP

        // Exporting function from the "Client/core/CCore.cpp"
        // {xorstr_("setReconnect"), SetReconnect},

        // Client message
        {xorstr_("showClientMessage"),   ShowClientMessage},
        {xorstr_("removeClientMessage"), RemoveClientMessage},
        
        // Set
        {xorstr_("setTextClientMessage"),  SetTextClientMessage},
        {xorstr_("setColorClientMessage"), SetColorClientMessage},
        {xorstr_("setAlphaClientMessage"), SetAlphaClientMessage},
        {xorstr_("setFontClientMessage"),  SetFontClientMessage},

        // Get
        {xorstr_("getTextClientMessage"), GetTextClientMessage},

        // Encryption and Decryption text
        // {xorstr_("encryptText"), EncryptionText},
        // {xorstr_("decryptText"), DecryptionText},

        // Utils
        {xorstr_("strStr"), StrStr},

        // 30.12.2023 // New functions
        {xorstr_("reinitPcInfo"), ReinitPcInfo},
        {xorstr_("reinitAPIJob"), ReinitAPIJob},

        {xorstr_("getFileHash"), GetFileHash},
        
        /*
        * NEXTRP
        */
        {xorstr_("getCustomACData"),         GetClientACData},
        {xorstr_("getLauncherData"),         GetLauncherData},
        {xorstr_("getLaunchData"),           GetLaunchData},
        {xorstr_("takeScreenShot"),          TakeScreenShot},

        {xorstr_("getMapTexture"), GetMapTexture},
        {xorstr_("disconnectPlayer"), DisconnectPlayer},

        {xorstr_("getPlayerWeaponElement"), GetPlayerWeaponElement},
    };

    // Add functions
    for (const auto& item : functions)
        CLuaCFunctions::AddFunction(item.strFunctionName.c_str(), item.iFunction);

    CLuaGameSettings::LoadFunctions();
    CLuaGameStreaming::LoadFunctions();
}

//
// Data
//

int CLuaBSGDefs::GetClientID(lua_State* luaVM)
{
    lua_createtable(luaVM, 0, 5);

    lua_pushstring(luaVM, xorstr_("client_ids"));
    lua_pushstring(luaVM, xorstr_("NV7RY8EGYVOOERAYG7VYERAVOGHFJDHI"));
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("client_ids_plus"));
    lua_pushstring(luaVM, xorstr_("JHAYGEGF8SJDUFH9ADFHDFHVUDHOAHOLXSDPFDSKLOUMCHSDBSTJUGFICUDFDJKD"));
    lua_settable(luaVM, -3);

    return 1;
}

int CLuaBSGDefs::GetClientKeys(lua_State* luaVM)
{
    lua_createtable(luaVM, 0, 5);

    lua_pushstring(luaVM, xorstr_("client_keys"));
    lua_pushstring(luaVM, xorstr_("KOJIGJV9SU9VGSD8AJVUSHDUIFODJFUIO"));
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("client_keys_plus"));
    lua_pushstring(luaVM, xorstr_("DISF89DOASDFIDSUGIUS8AUV8ASUVGDYSUYUYYAVOYVOORJYGJYRG8YRGGOVYGFK"));
    lua_settable(luaVM, -3);

    return 1;
}

int CLuaBSGDefs::GetPlayerData(lua_State* luaVM)
{
    lua_createtable(luaVM, 0, 5);

    lua_pushstring(luaVM, xorstr_("user_name"));
    lua_pushstring(luaVM, g_pCore->GetLocalUserPC().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("serial"));
    lua_pushstring(luaVM, g_pCore->GetLocalSerial().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("SID"));
    lua_pushstring(luaVM, g_pCore->GetLocalSID().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("gpu_name"));
    lua_pushstring(luaVM, g_pCore->GetGpuName().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("cpu_name"));
    lua_pushstring(luaVM, g_pCore->GetCpuName().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("guid"));
    lua_pushstring(luaVM, g_pCore->GetGuid().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("machine_guid"));
    lua_pushstring(luaVM, g_pCore->GetMachineGuid().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("product_name"));
    lua_pushstring(luaVM, g_pCore->GetProductName().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("product_id"));
    lua_pushstring(luaVM, g_pCore->GetProductId().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("edition_id"));
    lua_pushstring(luaVM, g_pCore->GetEditionID().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("build_lab"));
    lua_pushstring(luaVM, g_pCore->GetBuildLab().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("OS_Product_Content_Id"));
    lua_pushstring(luaVM, g_pCore->GetOSProductContentId().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("default_host_process_guid"));
    lua_pushstring(luaVM, g_pCore->GetDefaultHostProcessGUID().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("clsid"));
    lua_pushstring(luaVM, g_pCore->GetCLSID().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("bios_vendor"));
    lua_pushstring(luaVM, g_pCore->GetBiosVendor().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("bios_version"));
    lua_pushstring(luaVM, g_pCore->GetBiosVersion().c_str());
    lua_settable(luaVM, -3);
    
    lua_pushstring(luaVM, xorstr_("bios_release_date"));
    lua_pushstring(luaVM, g_pCore->GetBiosReleaseDate().c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("bios_serial_number"));
    lua_pushstring(luaVM, g_pCore->GetBiosSerialNumber().c_str());
    lua_settable(luaVM, -3);

    return 1;
}

//
// Data->NEXTRP
//

int CLuaBSGDefs::GetClientACData(lua_State* luaVM)
{
    SString strType = "";
    CScriptArgReader argStream(luaVM);
    argStream.ReadString(strType);

    bool bReturn = false;

    if (argStream.HasErrors())
    {
        lua_pushboolean(luaVM, bReturn);
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        return 1;
    }

    lua_pushboolean(luaVM, FileExists(CalcMTASAPath(strType + xorstr_(".dll"))));

    return 1;
}

int CLuaBSGDefs::GetLauncherData(lua_State* luaVM)
{
    lua_createtable(luaVM, 0, 5);

    const auto& strSerial = g_pCore->GetLocalSerial();

    lua_pushstring(luaVM, xorstr_("SESSIONID"));
    lua_pushstring(luaVM, strSerial.c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("HWID"));
    lua_pushstring(luaVM, strSerial.c_str());
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("major_version"));
    lua_pushnumber(luaVM, 14);
    lua_settable(luaVM, -3);

    lua_pushstring(luaVM, xorstr_("minor_version"));
    lua_pushnumber(luaVM, 2);
    lua_settable(luaVM, -3);

    return 1;
}

int CLuaBSGDefs::GetLaunchData(lua_State* luaVM)
{
    return GetLauncherData(luaVM);
}

int CLuaBSGDefs::TakeScreenShot(lua_State* luaVM)
{
    g_pCore->InitiateScreenShot(false);
    return 0;
}

//
// Exit game
//
int CLuaBSGDefs::GetClientExit(lua_State* luaVM)
{
    g_pCore->Quit();
    return 0;
}

//
// Client Menu
//

int CLuaBSGDefs::SetBackgroundVisible(lua_State* luaVM)
{
    bool bVisible = false;
    CScriptArgReader argStream(luaVM);
    argStream.ReadBool(bVisible);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        return 0;
    }

    g_pCore->SetLoadingScreenVisible(bVisible);
    return 0;
}

int CLuaBSGDefs::IsBackgroundVisible(lua_State* luaVM)
{
    lua_pushnumber(luaVM, g_pCore->IsMenuVisible());
    return 1;
}

int CLuaBSGDefs::SetLoadingScreenVisible(lua_State* luaVM)
{
    bool bVisible = false;
    CScriptArgReader argStream(luaVM);
    argStream.ReadBool(bVisible);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        return 0;
    }

    g_pCore->SetLoadingScreenVisible(bVisible);
    return 0;
}

int CLuaBSGDefs::IsLoadingScreenVisible(lua_State* luaVM)
{
    lua_pushboolean(luaVM, g_pCore->IsLoadingScreenVisible());
    return 1;
}

int CLuaBSGDefs::SetModeButtonConnect(lua_State* luaVM)
{
    bool bVisible = false;
    CScriptArgReader argStream(luaVM);
    argStream.ReadBool(bVisible);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        return 0;
    }

    g_pCore->SetButtonConnectVisible(bVisible);
    return 0;
}

int CLuaBSGDefs::SetReconnect(lua_State* luaVM)
{
    SString        szHost = "";
    unsigned short usPort = 0;
    SString        szPassword = "";
    bool           bSave = false;

    CScriptArgReader argStream(luaVM);
    argStream.ReadString(szHost);
    argStream.ReadNumber(usPort);
    argStream.ReadString(szPassword, "");
    argStream.ReadBool(bSave, true);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        return 0;
    }

    g_pCore->Reconnect(szHost, usPort, szPassword, bSave);

    return 0;
}

int CLuaBSGDefs::ShowClientMessage(lua_State* luaVM)
{
    SString strMessage = "";
    SString strTitle = "";

    CScriptArgReader argStream(luaVM);
    argStream.ReadString(strMessage);
    argStream.ReadString(strTitle);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        return 0;
    }

    g_pCore->ShowMessageBox(strTitle, strMessage);

    return 0;
}

int CLuaBSGDefs::RemoveClientMessage(lua_State* luaVM)
{
    g_pCore->RemoveMessageBox();
    return 0;
}

int CLuaBSGDefs::SetTextClientMessage(lua_State* luaVM)
{
    SString strMessage = "";

    CScriptArgReader argStream(luaVM);
    argStream.ReadString(strMessage);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        return 0;
    }

    const auto pMessage = g_pCore->GetClientMessage();
    if (pMessage)
    {
        pMessage->SetText(strMessage.c_str());
    }

    return 0;
}

int CLuaBSGDefs::SetColorClientMessage(lua_State* luaVM)
{
    unsigned char ucR = 0, ucG = 0, ucB = 0;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(ucR);
    argStream.ReadNumber(ucG);
    argStream.ReadNumber(ucB);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        return 0;
    }

    const auto  pMessage = g_pCore->GetClientMessage();
    const auto& Color = CGUIColor(ucR, ucG, ucB);

    if (pMessage)
    {
        pMessage->SetTextColor(Color);
    }

    return 0;
}

int CLuaBSGDefs::SetAlphaClientMessage(lua_State* luaVM)
{
    float fAlpha = 0.0f;
    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(fAlpha);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        return 0;
    }

    const auto pMessage = g_pCore->GetClientMessage();
    if (pMessage)
    {
        pMessage->SetAlpha(fAlpha);
    }

    return 0;
}

int CLuaBSGDefs::SetFontClientMessage(lua_State* luaVM)
{
    SString strFont = "";
    CScriptArgReader argStream(luaVM);
    argStream.ReadString(strFont);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        return 0;
    }

    const auto pMessage = g_pCore->GetClientMessage();
    if (pMessage)
    {
        pMessage->SetFont(strFont.c_str());
    }

    return 0;
}

int CLuaBSGDefs::GetTextClientMessage(lua_State* luaVM)
{
    const auto pMessage = g_pCore->GetClientMessage();
    if (pMessage)
    {
        lua_pushstring(luaVM, pMessage->GetText().c_str());
        return 1;
    }
    return 0;
}

int CLuaBSGDefs::EncryptionText(lua_State* luaVM)
{
    SString strText = "";
    CScriptArgReader argStream(luaVM);
    argStream.ReadString(strText);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushstring(luaVM, "Unknown");
        return 1;
    }

    ENCRYPT_BUFFER(strText, strText.size());
    lua_pushstring(luaVM, strText.c_str());
    return 1;
}

int CLuaBSGDefs::DecryptionText(lua_State* luaVM)
{
    SString strText = "";
    CScriptArgReader argStream(luaVM);
    argStream.ReadString(strText);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushstring(luaVM, "Unknown");
        return 1;
    }

    DECRYPT_BUFFER(strText, strText.size());
    lua_pushstring(luaVM, strText.c_str());
    return 1;
}

int CLuaBSGDefs::StrStr(lua_State* luaVM)
{
    SString strBuffer = "";
    SString strText = "";

    CScriptArgReader argStream(luaVM);
    argStream.ReadString(strBuffer);
    argStream.ReadString(strText);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    if (strstr(strBuffer.c_str(), strText.c_str()) != nullptr)
        lua_pushboolean(luaVM, true);
    else
        lua_pushboolean(luaVM, false);

    return 1;
}

//
// 30.12.2023 // New functions
//
int CLuaBSGDefs::ReinitPcInfo(lua_State* luaVM)
{
    g_pCore->ReinitPcInfo();
    return 0;
}

int CLuaBSGDefs::ReinitAPIJob(lua_State* luaVM)
{
    g_pCore->ReinitAPIJob();
    return 0;
}

int CLuaBSGDefs::GetFileHash(lua_State* luaVM)
{
    SString strFilePath;

    CScriptArgReader argStream(luaVM);
    argStream.ReadString(strFilePath);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushstring(luaVM, xorstr_("FAILED"));
        return 1;
    }

    lua_pushstring(luaVM, CMD5Hasher::CalculateHexString(CalcMTASAPath(strFilePath)));
    return 1;
}

int CLuaBSGDefs::GetMapTexture(lua_State* luaVM)
{
    lua_pushelement(luaVM, g_pClientGame->GetRadarMap()->GetMapTexture());
    return 1;
}

int CLuaBSGDefs::DisconnectPlayer(lua_State* luaVM)
{
    g_pCore->GetModManager()->RequestUnload();
    return 0;
}

int CLuaBSGDefs::GetPlayerWeaponElement(lua_State* luaVM)
{
    CClientPed* pPed = nullptr;
    CScriptArgReader argStream(luaVM);
    argStream.ReadUserData(pPed);

    CClientWeapon* pWeapon = (CClientWeapon*)pPed->GetWeapon();
    lua_pushelement(luaVM, pWeapon);
    return 1;
}