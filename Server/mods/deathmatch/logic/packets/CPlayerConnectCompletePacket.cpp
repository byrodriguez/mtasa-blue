/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto v1.0
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        mods/deathmatch/logic/packets/CPlayerConnectCompletePacket.cpp
 *  PURPOSE:     Player connect complete packet class
 *
 *  Multi Theft Auto is available from http://www.multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"
#include "CPlayerConnectCompletePacket.h"
#include "CStaticFunctionDefinitions.h"
#include "CGame.h"
#include "CMainConfig.h"
#include "version.h"

#define MAX_CONN_TEXT_LEN 128

bool CPlayerConnectCompletePacket::Write(NetBitStreamInterface& BitStream) const
{
    // Send the connection string
    BitStream.WriteString(g_pGame->GetConfig()->GetConfigString("servername", 1, 96));

    // Write valid client version
    BitStream.WriteString<uchar>(g_pGame->GetConfig()->GetConfigString("client_ver", 1, 96));

    // Send the full server version
    BitStream.WriteString(CStaticFunctionDefinitions::GetVersionSortable());

    return true;
}
