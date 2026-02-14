/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/mods/deathmatch/luadefs/CLuaBSGDefs.h
 *  PURPOSE:     Lua functions Black Sun Games
 *
 *****************************************************************************/

#pragma once
#include "CLuaDefs.h"
#include <lua/CLuaMultiReturn.h>

class CLuaBSGDefs : public CLuaDefs
{
public:
    static void LoadFunctions();

    //
    // Data
    //
    LUA_DECLARE(GetClientID);
    LUA_DECLARE(GetClientKeys);
    LUA_DECLARE(GetPlayerData);
    // NEXTRP
    LUA_DECLARE(GetClientACData);
    LUA_DECLARE(GetLauncherData);
    LUA_DECLARE(GetLaunchData); // export GetLauncherData
    LUA_DECLARE(TakeScreenShot);

    // Exit game
    LUA_DECLARE(GetClientExit);

    //
    // Client Menu
    //
    LUA_DECLARE(SetBackgroundVisible);
    LUA_DECLARE(IsBackgroundVisible);
    LUA_DECLARE(SetLoadingScreenVisible);
    LUA_DECLARE(IsLoadingScreenVisible);
    LUA_DECLARE(SetModeButtonConnect);

    //
    // Exporting function from the "Client/core/CCore.cpp"
    //
    LUA_DECLARE(IsConnected);
    LUA_DECLARE(SetReconnect);

    //
    // Network (function the netc.dll)
    //
    /*
    LUA_DECLARE(NetStartNetwork);
    LUA_DECLARE(NetStopNetwork);
    LUA_DECLARE(NetSetFakeLag);
    LUA_DECLARE(NetSetClientPort);
    LUA_DECLARE(NetGetConnectedServer);
    LUA_DECLARE(NetGetPing);
    LUA_DECLARE(NetGetTime);
    LUA_DECLARE(NetGetLocalIP);
    LUA_DECLARE(NetGetSerial);
    LUA_DECLARE(NetGetConnectionError);
    LUA_DECLARE(NetSetConnectionError);
    LUA_DECLARE(NetReset);
    LUA_DECLARE(NetSetServerBitStreamVersion);
    LUA_DECLARE(NetGetServerBitStreamVersion);
    LUA_DECLARE(NetGetStatus);
    LUA_DECLARE(NetGetNetRev);
    LUA_DECLARE(NetGetNetRel);
    LUA_DECLARE(NetGetNextBuffer);
    LUA_DECLARE(NetGetDiagnosticStatus);
    LUA_DECLARE(NetUpdatePingStatus);
    LUA_DECLARE(NetVerifySignature);
    LUA_DECLARE(NetGetCurrentServerId);
    LUA_DECLARE(NetCheckFile);
    LUA_DECLARE(NetGetExtendedErrorCode);
    LUA_DECLARE(NetSetTimeoutTime);
    LUA_DECLARE(NetValidateBinaryFileName);
    LUA_DECLARE(NetEncryptDumpfile);
    */

    LUA_DECLARE(ShowClientMessage);
    LUA_DECLARE(RemoveClientMessage);

    // Set
    LUA_DECLARE(SetTextClientMessage);
    LUA_DECLARE(SetColorClientMessage);
    LUA_DECLARE(SetAlphaClientMessage);
    LUA_DECLARE(SetFontClientMessage);

    LUA_DECLARE(GetTextClientMessage);

    LUA_DECLARE(EncryptionText);
    LUA_DECLARE(DecryptionText);

    // Utils
    LUA_DECLARE(StrStr);

    // 30.12.2023 // New functions
    LUA_DECLARE(ReinitPcInfo);
    LUA_DECLARE(ReinitAPIJob);

    LUA_DECLARE(GetFileHash);

    LUA_DECLARE(GetMapTexture);
    LUA_DECLARE(DisconnectPlayer);

    LUA_DECLARE(GetPlayerWeaponElement);
};