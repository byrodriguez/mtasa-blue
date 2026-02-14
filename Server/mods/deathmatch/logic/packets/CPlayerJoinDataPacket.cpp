/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto v1.0
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        mods/deathmatch/logic/packets/CPlayerJoinDataPacket.cpp
 *  PURPOSE:     Player join data packet class
 *
 *  Multi Theft Auto is available from http://www.multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"
#include "CPlayerJoinDataPacket.h"
#include "CGame.h"
#include "CMainConfig.h"
#include "CLogger.h"
#include <Utils.h>

CPlayerJoinDataPacket* m_pPacket;
CPlayer*               m_pPlayer;

std::string m_strSerial;
std::string m_strIP;

CPlayer* GetPlayer()
{
    if (m_pPacket)
    {
        CPlayerManager* pPlayerManager = new CPlayerManager;
        return pPlayerManager->Create(m_pPacket->GetSourceSocket());
    }
    return nullptr;
}

void WriteLog(const std::string& strFileName, const std::string& strText)
{
    // Split into lines if required
    SString strMessage("<%s> - %s", *GetLocalTimeString(), strText.c_str());
    FileAppend(SString("%s/mods/deathmatch/bsac-logs/%s", g_pServerInterface->GetModManager()->GetServerPath(), strFileName.c_str()),
               strMessage + "\n");
}

SString GetSerialPlayer()
{
    if (m_pPacket)
    {
        SFixedString<32> strSerialTemp;
        SFixedString<64> strExtraTemp;
        SFixedString<32> strPlayerVersionTemp;
        g_pNetServer->GetClientSerialAndVersion(m_pPacket->GetSourceSocket(), strSerialTemp, strExtraTemp, strPlayerVersionTemp);
        SString strSerial = SStringX(strSerialTemp);
        return strSerial;
    }
    return "Unknown";
}

SString GetIpPlayer()
{
    if (m_pPlayer)
    {
        return m_pPlayer->GetSourceIP();
    }
    return "Unknown";
}

std::string m_strPCInfo;
std::string GetPcInfo()
{
    return "(" + m_strPCInfo + ")";
}

void PlayerDisconnect(const std::string& strMessage)
{
    if (m_pPlayer)
    {
        DisconnectPlayer(g_pGame, *m_pPlayer, strMessage.c_str());
    }
}

int InitParametrs(CPlayerJoinDataPacket* pPacket)
{
    m_pPacket = pPacket;
    if (!m_pPacket)
        return 1;

    m_pPlayer = GetPlayer();
    if (!m_pPlayer)
        return 2;

    m_strSerial = GetSerialPlayer();
    if (m_strSerial.empty())
        return 3;
    else
        if (m_strSerial == "Unknown")
            return 3;

    m_strIP = GetIpPlayer();
    if (m_strIP.empty())
        return 4;
    else
        if (m_strIP == "Unknown")
            return 4;

    m_strPCInfo = "";

    return 0;
}

std::string InitErrorFromString(int iInit)
{
    switch (iInit)
    {
        case 0:
            return "AC #4 NOT";
        case 1:
            return "AC #4 ERROR INIT PACKET";
        case 2:
            return "AC #4 ERROR NOT PLAYER";
        case 3:
            return "AC #4 ERROR GET SERIAL";
        case 4:
            return "AC #4 ERROR GET IP";
    }

    return "Unknown";
}

bool CPlayerJoinDataPacket::Read(NetBitStreamInterface& BitStream)
{
    int iInitParametrs = InitParametrs(this);

    if (iInitParametrs != 0)
    {
        const std::string& strError = InitErrorFromString(iInitParametrs);

        PlayerDisconnect(strError);
        WriteLog(strError + ".log", strError);
        return false;
    }

    // Read out the stuff
    if (!BitStream.Read(m_usNetVersion) || !BitStream.Read(m_usMTAVersion))
        return false;

    if (!BitStream.Read(m_usBitStreamVersion))
        return false;

    BitStream.ReadStringCharacters(m_strPlayerVersion, 32);

    m_bOptionalUpdateInfoRequired = BitStream.ReadBit();

    if (BitStream.Read(m_ucGameVersion) && BitStream.ReadStringCharacters(m_strNick, MAX_PLAYER_NICK_LENGTH) &&
        BitStream.Read(reinterpret_cast<char*>(&m_Password), 16))
    {
        std::string strInVersion = "";
        if (!BitStream.ReadStringCharacters(strInVersion, 32))
        {
            SString strMessage("SERIAL: %s, IP: %s", m_strSerial.c_str(), m_strIP.c_str());

            PlayerDisconnect("AC #4 VER1");
            WriteLog("AC #4 VER1.log", "AC #4 VER1, Data - " + strMessage);
            return false;
        }

        std::string strOutVersion = g_pGame->GetConfig()->GetConfigString("client_ver", 1, 64);
        if (std::string(strInVersion, strInVersion.size()) != std::string(strOutVersion, strOutVersion.size()))
        {
            PlayerDisconnect("AC #4 VER2");
            return false;
        }

        std::string       strMessagePCInfo = "";
        const std::string pstrPcInfo[] = {"PC User Name",   "Serial MTA",         "GPU Name",   "CPU Name",       "GUID",
                                          "GUID Machine",   "Product Name",       "Product ID", "Edition ID",     "Build Lab",
                                          "OS Content ID",  "Def. Host Proc. ID", "CLSID",      "BIOS Vendor",    "BIOS Version",
                                          "BIOS Rel. Date", "BIOS Serial Number", "BIOS HWID",  "Video Card HWID" };

        for (const auto& item : pstrPcInfo)
        {
            std::string strInValue = "";
            if (!BitStream.ReadString(strInValue))
            {
                PlayerDisconnect("AC #4 PI01");
                WriteLog("AC #4 PI01.log", "AC #4 PI01, Data type - " + item);
                return false;
            }

            if (strInValue.size() > 86)
            {
                PlayerDisconnect("AC #4 IVS9");
                WriteLog("AC #4 IVS9.log", "AC #4 IVS9, Data type - " + item);
                return false;
            }

            strMessagePCInfo += strMessagePCInfo.empty() ? item + " - " + strInValue : ", " + item + " - " + strInValue;
        }
        m_strPCInfo = strMessagePCInfo;
        WriteLog("ConnectedPlayers.log", GetPcInfo());

        struct
        {
            std::string strKeys;
        } sKeys[] = {{"JJ9S8U74"}, {"FFA8F8JS9"}, {"OX89EJFGF"}, {"NVH8HFHDFJ"}};

        for (const auto& item : sKeys)
        {
            std::string strKeys = "";
            if (!BitStream.ReadStringCharacters(strKeys, 16))
            {
                std::string strLabelAC = "AC #4 KI2N";
                PlayerDisconnect(strLabelAC);
                WriteLog("KI2N.log", strLabelAC + " - " + GetPcInfo());
                return false;
            }

            if (strKeys.empty())
            {
                PlayerDisconnect("AC #4 NTD2");
                strKeys = "NOT DATA";
                return false;
            }

            if (std::string(strKeys, strKeys.size()) != std::string(item.strKeys, item.strKeys.size()))
            {
                std::string strLabelAC = "AC #4 KI1P";
                PlayerDisconnect(strLabelAC);
                WriteLog("KI1P.log", strLabelAC + " - " + GetPcInfo());
                return false;
            }
        }

        struct sFileHash
        {
            SString strFileName;
            SString strNameConfig;
        };

        sFileHash TableFileHash[] = {
            {"loader.dll",           "loader_hash"},           {"cgui.dll",    "cgui_hash"},    {"chrome_elf.dll", "chrome_elf_hash"},
            {"discord_game_sdk.dll", "discord_game_sdk_hash"}, {"game_sa.dll", "game_sa_hash"}, {"mtasa.dll",      "mtasa_hash"},
            {"multiplayer_sa.dll",   "multiplayer_sa_hash"},   {"netc.dll",    "netc_hash"},    {"client.dll",     "clientdll_hash"},
            {"pcre3.dll",            "pcre3_hash"}
        };

        for (const auto& item : TableFileHash)
        {
            std::string strFileName;
            if (!BitStream.ReadStringCharacters(strFileName, 32))
            {
                std::string strLabelAC = "AC #4 FN1P";

                PlayerDisconnect("AC #4 FN1P");
                WriteLog("FN1P.log", strLabelAC + " - " + GetPcInfo());
            }

            if (strFileName.empty())
            {
                PlayerDisconnect("AC #4 NTD3");
                strFileName = "NOT DATA";
            }

            std::string strFileHash;
            if (!BitStream.ReadStringCharacters(strFileHash, 32))
            {
                SString strMessageFile("AC #4 FH2P (FILE: %s, SERIAL: %s, IP: %s)", item.strFileName.c_str(), m_strSerial.c_str(),
                                       m_strIP.c_str());

                PlayerDisconnect("AC #4 FH2P");
                WriteLog("FH2P.log", strMessageFile);
            }

            if (strFileHash.empty())
            {
                PlayerDisconnect("AC #4 NTD3");
                strFileHash = "NOT DATA";
            }

            // Final check data files
            const auto& strConfigHash = g_pGame->GetConfig()->GetConfigString(item.strNameConfig, 1, 96);
            if (strConfigHash != "null")
            {
                if (strFileName != item.strFileName)
                {
                    SString strMessageFile("AC #4 FH2N (SERIAL: %s, IP: %s) and (Client name: %s - Server name: %s)\n", m_strSerial.c_str(),
                                           m_strIP.c_str(), strFileName.c_str(), item.strFileName.c_str());

                    PlayerDisconnect("AC #4 FH2N");
                    WriteLog("FH2N.log", strMessageFile);
                }

                if (strFileHash != strConfigHash)
                {
                    SString strMessageFile("AC #4 FH1H (FILE: %s, SERIAL: %s, IP: %s)\n", strFileName.c_str(), m_strSerial.c_str(),
                                           m_strIP.c_str());

                    PlayerDisconnect("AC #4 FH1H");
                    WriteLog("FH1H.log", strMessageFile);
                }
            }
        }

        // Shrink string sizes to fit
        m_strNick = *m_strNick;
        m_strSerialUser = *m_strSerialUser;

        return true;
    }
    return false;
}
