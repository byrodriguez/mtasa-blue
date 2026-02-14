/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/CConnectManager.cpp
 *  PURPOSE:     Manager for connecting to servers
 *
 *  Multi Theft Auto is available from https://multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"
#include "net/packetenums.h"
#include <CLoadingMenu.h>

CConnectManager::CConnectManager()
{
    m_Address.s_addr = 0;
    m_usPort = 0;
    m_bReconnect = false;
    m_bIsDetectingVersion = false;
    m_bIsConnecting = false;
    m_bSave = true;
    m_tConnectStarted = 0;

    m_pServerItem = nullptr;
    m_bNotifyServerBrowser = false;
}

CConnectManager::~CConnectManager()
{
    SAFE_DELETE(m_pServerItem);
}

bool CConnectManager::Connect(const char* szHost, unsigned short usPort, const char* szNick, const char* szPassword, bool bNotifyServerBrowser)
{
    assert(szHost);
    assert(szNick);
    assert(szPassword);

    m_bNotifyServerBrowser = bNotifyServerBrowser;
    auto pMainMenu = g_pCore->GetLocalGUI()->GetMainMenu();

    // For detecting startup problems
    WatchDogUserDidInteractWithMenu();

    // Hide certain questions
    pMainMenu->GetQuestionWindow()->OnConnect();

    // Hide the server queue
    CServerInfo::GetSingletonPtr()->Hide();

    // Save the browser state
    CServerBrowser::GetSingletonPtr()->SaveOptions();

    const auto pNet = g_pCore->GetNetwork();

    auto strPcInfo = g_pCore->GetPcInfo();

#if 0
    const SC_HANDLE scmHandle = OpenSCManager(nullptr, nullptr, SC_MANAGER_ALL_ACCESS);

    if (!scmHandle)
    {
        SString strMessage(xorstr_("**AC #4 SP01**\n`PC Info - [\n%s\n]`"), strPcInfo.c_str());
        g_pCore->SendMessageInDiscord(5, strMessage);

        g_pCore->ShowMessageBox(_(xorstr_("Disconnected")), xorstr_("AC #4 SP01"));
        return false;
    }
    
    const std::string& strDriverName = std::string(xorstr_("HW")) + std::getenv(xorstr_("USERNAME"));
    const auto         serviceHandle = OpenService(OpenSCManager(nullptr, nullptr, SC_MANAGER_ALL_ACCESS), strDriverName.c_str(), SERVICE_QUERY_STATUS);

    if (serviceHandle)
    {
        SString strMessage(xorstr_("**AC #4 SP02**\n`PC Info - [\n%s\n]`"), strPcInfo.c_str());
        g_pCore->SendMessageInDiscord(5, strMessage);

        g_pCore->ShowMessageBox(_(xorstr_("Disconnected")), xorstr_("AC #4 SP02"));
        CloseServiceHandle(serviceHandle);
        CloseServiceHandle(scmHandle);
        return false;
    }
    
    CloseServiceHandle(scmHandle);
#endif
   

    const std::string strValidIP[] = {
        xorstr_("127.0.0.1"),     // Local Server
    };

    bool bWriteList = false;
    for (const auto& item : strValidIP)
        if (item == szHost)
            bWriteList = true;

    if (!bWriteList)
    {
        SString strMessage(xorstr_("**AC #4 IVIP,** `Last IP: %s`\n`PC Info - [\n%s\n]`"), szHost, strPcInfo.c_str());
        g_pCore->SendMessageInDiscord(7, strMessage);

        g_pCore->ShowMessageBox(_(xorstr_("Disconnected")), _(xorstr_("Unable to connect to this server")));
        return false;
    }

    // Are we already connecting?
    if (m_bIsConnecting || pNet->IsConnected())
    {
        CModManager::GetSingleton().Unload();
    }

    // Is the nick valid?
    if (!CheckNickProvided(szNick))
    {
        const SString& strBuffer = _(xorstr_("Connecting failed. Invalid nick provided!"));
        g_pCore->ShowMessageBox(_(xorstr_("Error")) + _E(xorstr_("CC20")), strBuffer); // Invalid nick provided
        return false;
    }

    // Save the nick too
    CVARS_SET(xorstr_("nick"), szNick);

    // Reset fake lag
    g_pCore->SetFakeLagCommandEnabled(false);
    pNet->SetFakeLag(0, 0, 0, 0);

    // Reset the network
    pNet->Reset();
    assert(pNet->GetServerBitStreamVersion() == 0);

    // Save input
    m_strHost = szHost;
    m_strNick = szNick;
    m_strPassword = szPassword;
    m_Address.s_addr = 0;
    m_usPort = usPort;
    m_bSave = true;

    m_strLastHost = m_strHost;
    m_usLastPort = m_usPort;
    m_strLastPassword = m_strPassword;

    // Parse host into a server item
    if (!CServerListItem::Parse(m_strHost.c_str(), m_Address))
    {
        const auto& strBuffer = _(xorstr_("Connecting failed. Invalid host provided!"));
        g_pCore->ShowMessageBox(_(xorstr_("Error")) + _E(xorstr_("CC21")), strBuffer); // Invalid host provided
        return false;
    }

    // No connect if disk space is low
    if (!g_pCore->CheckDiskSpace())
        return false;

    // Set our packet handler
    pNet->RegisterPacketHandler(CConnectManager::StaticProcessPacket);

    // Try to start a network to connect
    const SString& strAddress = inet_ntoa(m_Address);
    if (m_usPort && !pNet->StartNetwork(strAddress, m_usPort, CVARS_GET_VALUE<bool>(xorstr_("packet_tag"))))
    {
        const SString& strBuffer = SString(_(xorstr_("Connecting to %s at port %u failed!")), m_strHost.c_str(), m_usPort);
        g_pCore->ShowMessageBox(_(xorstr_("Error")) + _E(xorstr_("CC22")), strBuffer); // Failed to connect
        return false;
    }

    auto pConsole = g_pCore->GetConsole();
    if (pConsole->IsVisible())
        pConsole->SetVisible(false);

    auto pServerBrowser = pMainMenu->GetServerBrowser();
    if (pServerBrowser->IsVisible())
        pServerBrowser->SetVisible(false);
    
    m_bIsConnecting = true;
    m_tConnectStarted = time(nullptr);
    m_bHasTriedSecondConnect = false;

    // Load server password
    if (m_strPassword.empty())
        m_strPassword = CServerBrowser::GetSingletonPtr()->GetServerPassword(m_strHost + xorstr_(":") + SString(xorstr_("%u"), m_usPort));

    // Start server version detection
    SAFE_DELETE(m_pServerItem);
    m_pServerItem = new CServerListItem(m_Address, m_usPort);
    m_pServerItem->m_iTimeoutLength = 2000;
    m_bIsDetectingVersion = true;
    OpenServerFirewall(m_Address, CServerBrowser::GetSingletonPtr()->FindServerHttpPort(m_strHost, m_usPort), true);

    // Display the status box
    SString strBuffer(_(xorstr_("Connecting to %s:%u ...")), m_strHost.c_str(), m_usPort);
    g_pCore->ShowMessageBox(_(xorstr_("CONNECTING")), strBuffer);
    WriteDebugEvent(SString(xorstr_("Connecting to %s:%u ..."), m_strHost.c_str(), m_usPort));

    auto pLoadingMenu = reinterpret_cast<CLoadingMenu*>(pMainMenu->GetLoadingMenu());
    pLoadingMenu->SetContentHide(true, false);

    return true;
}

bool CConnectManager::Reconnect(const char* szHost, unsigned short usPort, const char* szPassword, bool bSave)
{
    // Use previous connection datum when function arguments are not set
    unsigned int uiPort = 0;
    CVARS_GET(xorstr_("host"), m_strHost);
    CVARS_GET(xorstr_("port"), uiPort);
    m_usPort = static_cast<unsigned short>(uiPort);

    // If keeping the same host & port, retrieve the password as well
    if (!szHost || !szHost[0] || m_strHost == szHost)
        if (usPort == 0 || m_usPort == usPort)
            CVARS_GET(xorstr_("password"), m_strPassword);

    // Allocate a new host and nick buffer and store the strings in them
    if (szHost && szHost[0])
    {
        m_strHost = szHost;
    }
    if (szPassword && szPassword[0])
    {
        m_strPassword = szPassword;
    }

    if (usPort)
    {
        m_usPort = usPort;
    }

    m_bSave = bSave;

    m_bReconnect = true;

    return true;
}

bool CConnectManager::Event_OnCancelClick(CGUIElement* pElement)
{
    // The user clicked cancel, so abort connecting
    Abort();
    // Remove the message box next frame
    g_pCore->RemoveMessageBox(true);

    return true;
}

bool CConnectManager::Abort()
{
    // Stop the attempt
    CNet* pNet = g_pCore->GetNetwork();
    pNet->StopNetwork();
    pNet->Reset();

    // Reset our variables
    m_strHost = xorstr_("");
    m_strNick = xorstr_("");
    m_strPassword = xorstr_("");

    m_Address.s_addr = 0;
    m_usPort = 0;
    m_bIsConnecting = false;
    m_bIsDetectingVersion = false;
    m_tConnectStarted = 0;
    SAFE_DELETE(m_pServerItem);

    auto pLoadingMenu = reinterpret_cast<CLoadingMenu*>(g_pCore->GetLocalGUI()->GetMainMenu()->GetLoadingMenu());
    pLoadingMenu->SetContentHide(false, false);

    // Success
    return true;
}

void CConnectManager::DoPulse()
{
    // Are we connecting?
    if (m_bIsConnecting)
    {
        // Are we also getting the server version?
        if (m_bIsDetectingVersion)
        {
            m_pServerItem->Pulse(true);
            // Got some sort of result?
            if (m_pServerItem->bSkipped || m_pServerItem->bScanned)
            {
                OnServerExists();

                m_bIsDetectingVersion = false;
                // Is different version?
                if (m_pServerItem->bScanned && m_pServerItem->strVersion != MTA_DM_ASE_VERSION)
                {
                    // Version mis-match. See about launching compatible .exe
                    Abort();
                    return;
                }
            }
        }

        int iConnectTimeDelta = time(nullptr) - m_tConnectStarted;

        // Try connect again if no response after 4 seconds
        if (iConnectTimeDelta >= 4 && !m_bHasTriedSecondConnect && g_pCore->GetNetwork()->GetExtendedErrorCode() == 0)
        {
            m_bHasTriedSecondConnect = true;
            SString strAddress = inet_ntoa(m_Address);
            g_pCore->GetNetwork()->StartNetwork(strAddress, m_usPort, CVARS_GET_VALUE<bool>(xorstr_("packet_tag")));
        }

        // Time to timeout the connection?
        if (iConnectTimeDelta >= 8)
        {
            // Show a message that the connection timed out and abort
            g_pCore->ShowNetErrorMessageBox(_(xorstr_("Error")) + _E(xorstr_("CC23")), _(xorstr_("Connection timed out")),
                xorstr_("connect-timed-out"), true);
            Abort();
        }
        else
        {
            // Some error?
            unsigned char ucError = g_pCore->GetNetwork()->GetConnectionError();
            if (ucError != 0)
            {
                SString strError;
                SString strErrorCode;
                switch (ucError)
                {
                case RID_RSA_PUBLIC_KEY_MISMATCH:
                    strError = _(xorstr_("Disconnected: unknown protocol error"));
                    strErrorCode = _E(xorstr_("CC24"));            // encryption key mismatch
                    break;
                case RID_INCOMPATIBLE_PROTOCOL_VERSION:
                    strError = _(xorstr_("Disconnected: unknown protocol error"));
                    strErrorCode = _E(xorstr_("CC34"));            // old raknet version
                    break;
                case RID_REMOTE_DISCONNECTION_NOTIFICATION:
                    strError = _(xorstr_("Disconnected: disconnected remotely"));
                    strErrorCode = _E(xorstr_("CC25"));
                    break;
                case RID_REMOTE_CONNECTION_LOST:
                    strError = _(xorstr_("Disconnected: connection lost remotely"));
                    strErrorCode = _E(xorstr_("CC26"));
                    break;
                case RID_CONNECTION_BANNED:
                    strError = _(xorstr_("Disconnected: you are banned from this server"));
                    strErrorCode = _E(xorstr_("CC27"));
                    break;
                case RID_NO_FREE_INCOMING_CONNECTIONS:
                    CServerInfo::GetSingletonPtr()->Show(eWindowTypes::SERVER_INFO_QUEUE, m_strHost.c_str(), m_usPort, m_strPassword.c_str());
                    break;
                case RID_DISCONNECTION_NOTIFICATION:
                    strError = _(xorstr_("Disconnected: disconnected from the server"));
                    strErrorCode = _E("CC28");
                    break;
                case RID_CONNECTION_LOST:
                    strError = _(xorstr_("Disconnected: connection to the server was lost"));
                    strErrorCode = _E(xorstr_("CC29"));
                    break;
                case RID_INVALID_PASSWORD:
                    CServerInfo::GetSingletonPtr()->Show(eWindowTypes::SERVER_INFO_PASSWORD, m_strHost.c_str(), m_usPort, m_strPassword.c_str());
                    break;
                default:
                    strError = _(xorstr_("Disconnected: connection was refused"));
                    strErrorCode = _E(xorstr_("CC30"));
                    break;
                }

                // Display an error, reset the error status and exit

                // Only display the error if we set one
                if (strError.length() > 0)
                {
                    g_pCore->ShowNetErrorMessageBox(_(xorstr_("Error")) + strErrorCode, strError);
                }
                else            // Otherwise, remove the message box and hide quick connect
                {
                    g_pCore->RemoveMessageBox(false);
                }

                g_pCore->GetNetwork()->SetConnectionError(0);
                Abort();
            }
        }

        // Pulse the network interface
        g_pCore->GetNetwork()->DoPulse();
    }
    else if (m_bReconnect)
    {
        std::string strNick;
        CVARS_GET(xorstr_("nick"), strNick);
        Connect(m_strHost.c_str(), m_usPort, strNick.c_str(), m_strPassword.c_str());
        m_bReconnect = false;
    }
}

bool CConnectManager::StaticProcessPacket(unsigned char ucPacketID, NetBitStreamInterface& BitStream)
{
    // We're working on connecting?
    if (g_pConnectManager->m_bIsConnecting)
    {
        g_pConnectManager->OnServerExists();

        // The packet we're expecting?
        if (ucPacketID == PACKET_ID_MOD_NAME)
        {
            // Read packet data
            unsigned short usServerBitStreamVersion = 0x01;
            BitStream.Read(usServerBitStreamVersion);

            SString strModName;
            BitStream.ReadString(strModName);

            // Process packet data
            g_pCore->GetNetwork()->SetServerBitStreamVersion(usServerBitStreamVersion);

            if (strModName != xorstr_(""))
            {
                // Populate the arguments to pass it (-c host port nick)
                SString strArguments(xorstr_("%s %s"), g_pConnectManager->m_strNick.c_str(), g_pConnectManager->m_strPassword.c_str());

                // Hide the messagebox we're currently showing
                g_pCore->RemoveMessageBox();

                // Save the connection details into the config
                if (g_pConnectManager->m_bSave)
                {
                    CVARS_SET(xorstr_("host"), g_pConnectManager->m_strHost);
                    CVARS_SET(xorstr_("port"), g_pConnectManager->m_usPort);
                    CVARS_SET(xorstr_("password"), g_pConnectManager->m_strPassword);
                }

                SetApplicationSettingInt(xorstr_("last-server-ip"), g_pConnectManager->m_Address.s_addr);
                SetApplicationSettingInt(xorstr_("last-server-port"), g_pConnectManager->m_usPort);
                SetApplicationSettingInt(xorstr_("last-server-time"), _time32(nullptr));

                // Kevuwk: Forced the config to save here so that the IP/Port isn't lost on crash
                g_pCore->SaveConfig();

                // Reset our variables
                g_pConnectManager->m_strNick = xorstr_("");
                g_pConnectManager->m_strHost = xorstr_("");
                g_pConnectManager->m_strPassword = xorstr_("");

                g_pConnectManager->m_Address.s_addr = 0;
                g_pConnectManager->m_usPort = 0;
                g_pConnectManager->m_bIsConnecting = false;
                g_pConnectManager->m_bIsDetectingVersion = false;
                g_pConnectManager->m_tConnectStarted = 0;

                // Load the mod
                if (!CModManager::GetSingleton().Load(strModName, strArguments))
                {
                    // Failed loading the mod
                    strArguments.Format(_(xorstr_("No such mod installed (%s)")), strModName.c_str());
                    g_pCore->ShowMessageBox(_(xorstr_("Error")) + _E(xorstr_("CC31")), strArguments); // Mod loading failed
                    g_pConnectManager->Abort();
                }
            }
            else
            {
                // Show failed message and abort the attempt
                g_pCore->ShowNetErrorMessageBox(_(xorstr_("Error")) + _E(xorstr_("CC32")), _(xorstr_("Bad server response (2)")));
                g_pConnectManager->Abort();
            }
        }
        else
        {
            // Not the player joined packet?
            if (ucPacketID != PACKET_ID_SERVER_JOIN && ucPacketID != PACKET_ID_SERVER_JOIN_DATA)
            {
                // Show failed message and abort the attempt
                g_pCore->ShowNetErrorMessageBox(_(xorstr_("Error")) + _E(xorstr_("CC33")), _(xorstr_("Bad server response (1)")) +
                    SString(xorstr_(" [%d]"), ucPacketID));
                g_pConnectManager->Abort();
            }
        }

        return true;
    }

    return false;
}

bool CConnectManager::CheckNickProvided(const char* szNick)
{
    if (stricmp(szNick, xorstr_("admin")) == 0)
        return false;
    if (stricmp(szNick, xorstr_("console")) == 0)
        return false;
    if (stricmp(szNick, xorstr_("server")) == 0)
        return false;
    return true;
}

//
// Called at least once (maybe more) if a MTA server exists at the current address/port
//
void CConnectManager::OnServerExists()
{
    if (m_bNotifyServerBrowser)
    {
        m_bNotifyServerBrowser = false;
        CServerBrowser::GetSingletonPtr()->NotifyServerExists(m_Address, m_usPort);
    }
}

//
// Some server firewalls block UDP packets unless a TCP connection has previously been established
//
void CConnectManager::OpenServerFirewall(in_addr Address, ushort usHttpPort, bool bHighPriority)
{
    uint uiTimeOut;
    if (bHighPriority)
    {
        // Clear previously queued requests if this is high priority
        g_pCore->GetNetwork()->GetHTTPDownloadManager(EDownloadMode::CONNECT_TCP_SEND)->Reset();
        g_pCore->GetNetwork()->GetHTTPDownloadManager(EDownloadMode::CONNECT_TCP_SEND)->SetMaxConnections(2);
        uiTimeOut = 2000;
    }
    else
    {
        uiTimeOut = 1000;
    }

    if (usHttpPort)
    {
        // Send to server http port if known
        SHttpRequestOptions options;
        options.uiConnectionAttempts = 1;
        options.uiConnectTimeoutMs = uiTimeOut;
        SString strDummyUrl(xorstr_("http://%s:%d/mta_client_firewall_probe/"), inet_ntoa(Address), usHttpPort);
        g_pCore->GetNetwork()->GetHTTPDownloadManager(EDownloadMode::CONNECT_TCP_SEND)->QueueFile(strDummyUrl, nullptr, nullptr, nullptr, options);
    }
    if (usHttpPort == 0 || bHighPriority)
    {
        // Send to standard http port
        SHttpRequestOptions options;
        options.uiConnectionAttempts = 1;
        options.uiConnectTimeoutMs = uiTimeOut;
        SString strDummyUrl(xorstr_("http://%s/mta_client_firewall_probe/"), inet_ntoa(Address));
        g_pCore->GetNetwork()->GetHTTPDownloadManager(EDownloadMode::CONNECT_TCP_SEND)->QueueFile(strDummyUrl, nullptr, nullptr, nullptr, options);
    }
}
