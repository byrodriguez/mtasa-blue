/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto v1.0
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        core/CCore.cpp
 *  PURPOSE:     Base core class
 *
 *  Multi Theft Auto is available from http://www.multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"
#include <game/CGame.h>
#include <game/CSettings.h>
#include <Accctrl.h>
#include <Aclapi.h>
#include <filesystem>
#include "Userenv.h"        // This will enable SharedUtil::ExpandEnvString
#define ALLOC_STATS_MODULE_NAME "core"
#include "SharedUtil.hpp"
#include <clocale>
#include "DXHook/CDirect3DHook9.h"
#include "DXHook/CDirect3DHookManager.h"
#include "CTimingCheckpoints.hpp"
#include "CModelCacheManager.h"
#include <SharedUtil.Detours.h>
#include <ServerBrowser/CServerCache.h>
#include <CSystemURL.h>
#include <ib/ib.h>
#include "MD5.h"
#include <LimitAdjuster/CLimitAdjusterSA.h>
#include "GameHook/CEcryptFiles.h"
#include "CPCInfo.h"
#include "zip/unzip.h"
#include <CLoadingMenu.h>

using SharedUtil::CalcMTASAPath;
using namespace std;

namespace fs = std::filesystem;

constexpr bool bFreezeWatchdogEnabled = false;
static float fTest = 1;

extern CCore* g_pCore;
bool          g_bBoundsChecker = false;
SString       g_strJingleBells;

extern fs::path g_gtaDirectory;

template <>
CCore* CSingleton<CCore>::m_pSingleton = NULL;

static auto                Win32LoadLibraryA = LoadLibraryA;
static constexpr long long TIME_DISCORD_UPDATE_RICH_PRESENCE_RATE = 10000;

static HMODULE WINAPI SkipDirectPlay_LoadLibraryA(LPCSTR fileName)
{
    // GTA:SA expects a valid module handle for DirectPlay. We return a handle for an already loaded library.
    if (!StrCmpIA(xorstr_("dpnhpast.dll"), fileName))
        return Win32LoadLibraryA(xorstr_("d3d8.dll"));

    if (!StrCmpIA(xorstr_("SignatureHook.dll"), fileName))
    {
        ExitProcess(1);
        return nullptr;
    }

    return Win32LoadLibraryA(fileName);
}

CCore::CCore()
{
    // Initialize the global pointer
    g_pCore = this;

    m_pConfigFile = nullptr;

    // Initialize ib
    m_pIb = new ib();

    // Initialize limit adjuster
    m_pLimitAdjusterSA->Update(900, 900, 15);

    // Set our locale to the C locale, except for character handling which is the system's default
    std::setlocale(LC_ALL, "C");
    std::setlocale(LC_CTYPE, "");
    // check LC_COLLATE is the old-time raw ASCII sort order
    assert(strcoll("a", "B") > 0);

    // Parse the command line
    const char* pszNoValOptions[] = {"window", nullptr};
    ParseCommandLine(m_CommandLineOptions, m_szCommandLineArgs, pszNoValOptions);

    // Load our settings and localization as early as possible
    CreateXML();
    ApplyCoreInitSettings();
    g_pLocalization = new CLocalization;

    // Create a logger instance.
    m_pConsoleLogger = new CConsoleLogger;

    // Create interaction objects.
    m_pCommands = new CCommands;
    m_pConnectManager = new CConnectManager;
    g_pConnectManager = m_pConnectManager;

    // Create the GUI manager and the graphics lib wrapper
    m_pLocalGUI = new CLocalGUI;
    m_pGraphics = new CGraphics(m_pLocalGUI);
    g_pGraphics = m_pGraphics;
    m_pGUI = nullptr;

    // Create the mod manager
    m_pModManager = new CModManager;

    CCrashDumpWriter::SetHandlers();

    m_pfnMessageProcessor = nullptr;
    m_pMessageBox = nullptr;

    m_bFirstFrame = true;
    m_bIsOfflineMod = false;
    m_bQuitOnPulse = false;
    m_bDestroyMessageBox = false;
    m_bCursorToggleControls = false;
    m_bLastFocused = true;
    m_bWaitToSetNick = false;
    m_DiagnosticDebug = EDiagnosticDebug::NONE;

    // Create our Direct3DData handler.
    m_pDirect3DData = new CDirect3DData;

    WriteDebugEvent(xorstr_("CCore::CCore"));

    m_pKeyBinds = new CKeyBinds(this);

    m_pMouseControl = new CMouseControl();

    // Create our hook objects.
    // m_pFileSystemHook           = new CFileSystemHook ( );
    m_pDirect3DHookManager = new CDirect3DHookManager;
    m_pDirectInputHookManager = new CDirectInputHookManager;
    m_pMessageLoopHook = new CMessageLoopHook;
    m_pSetCursorPosHook = new CSetCursorPosHook;

    // Register internal commands.
    RegisterCommands();

    // Setup our hooks.
    ApplyHooks();

    // No initial fps limit
    m_bDoneFrameRateLimit = false;
    m_uiFrameRateLimit = 0;
    m_uiServerFrameRateLimit = 0;
    m_uiNewNickWaitFrames = 0;
    m_iUnminimizeFrameCounter = 0;
    m_bDidRecreateRenderTargets = false;
    m_fMinStreamingMemory = 0;
    m_fMaxStreamingMemory = 0;
    m_bGettingIdleCallsFromMultiplayer = false;
    m_bWindowsTimerEnabled = false;
    m_timeDiscordAppLastUpdate = 0;

    // Create tray icon
    m_pTrayIcon = new CTrayIcon;
}

CCore::~CCore()
{
    WriteDebugEvent(xorstr_("CCore::~CCore"));

    // Destroy tray icon
    delete m_pTrayIcon;

    // This will set the GTA volume to the GTA volume value in the settings,
    // and is not affected by the master volume setting.
    m_pLocalGUI->GetMainMenu()->GetSettingsWindow()->ResetGTAVolume();

    // Remove input hook
    CMessageLoopHook::GetSingleton().RemoveHook();

    // Delete the mod manager
    delete m_pModManager;
    SAFE_DELETE(m_pMessageBox);

    // Destroy early subsystems
    m_bModulesLoaded = false;
    DestroyNetwork();
    DestroyMultiplayer();
    DestroyGame();

    // Remove global events
    g_pCore->m_pGUI->ClearInputHandlers(INPUT_CORE);

    // Store core variables to cvars
    CVARS_SET(xorstr_("console_pos"), m_pLocalGUI->GetConsole()->GetPosition());
    CVARS_SET(xorstr_("console_size"), m_pLocalGUI->GetConsole()->GetSize());

    // Delete interaction objects.
    delete m_pCommands;
    delete m_pConnectManager;
    delete m_pDirect3DData;

    // Delete hooks.
    delete m_pSetCursorPosHook;
    // delete m_pFileSystemHook;
    delete m_pDirect3DHookManager;
    delete m_pDirectInputHookManager;

    // Delete the GUI manager
    delete m_pLocalGUI;
    delete m_pGraphics;

    // Delete the web
    DestroyWeb();

    // Delete lazy subsystems
    DestroyGUI();
    DestroyXML();

    // Delete keybinds
    delete m_pKeyBinds;

    // Delete Mouse Control
    delete m_pMouseControl;

    // Delete the logger
    delete m_pConsoleLogger;

    // Delete last so calls to GetHookedWindowHandle do not crash
    delete m_pMessageLoopHook;

    delete m_pEcryptFiles;
}

eCoreVersion CCore::GetVersion()
{
    return MTACORE_20;
}

CConsoleInterface* CCore::GetConsole()
{
    return m_pLocalGUI->GetConsole();
}

CCommandsInterface* CCore::GetCommands()
{
    return m_pCommands;
}

CGame* CCore::GetGame()
{
    return m_pGame;
}

CGraphicsInterface* CCore::GetGraphics()
{
    return m_pGraphics;
}

CModManagerInterface* CCore::GetModManager()
{
    return m_pModManager;
}

CMultiplayer* CCore::GetMultiplayer()
{
    return m_pMultiplayer;
}

CXMLNode* CCore::GetConfig()
{
    if (!m_pConfigFile)
        return nullptr;

    auto pRoot = m_pConfigFile->GetRootNode();
    if (!pRoot)
        pRoot = m_pConfigFile->CreateRootNode(xorstr_(CONFIG_ROOT));
    return pRoot;
}

CGUI* CCore::GetGUI()
{
    return m_pGUI;
}

CNet* CCore::GetNetwork()
{
    return m_pNet;
}

CKeyBindsInterface* CCore::GetKeyBinds()
{
    return m_pKeyBinds;
}

CLocalGUI* CCore::GetLocalGUI()
{
    return m_pLocalGUI;
}

void CCore::SaveConfig(bool bWaitUntilFinished)
{
    if (m_pConfigFile)
    {
        auto pBindsNode = GetConfig()->FindSubNode(CONFIG_NODE_KEYBINDS);
        if (!pBindsNode)
            pBindsNode = GetConfig()->CreateSubNode(CONFIG_NODE_KEYBINDS);
        m_pKeyBinds->SaveToXML(pBindsNode);
        GetVersionUpdater()->SaveConfigToXML();
        m_pConfigFile->Write();
        GetServerCache()->SaveServerCache(bWaitUntilFinished);
    }
}

void CCore::ChatEcho(const char* szText, bool bColorCoded)
{
    const auto pChat = m_pLocalGUI->GetChat();
    if (pChat)
    {
        CColor Color(255, 255, 255);
        pChat->SetTextColor(Color);
    }

    // Echo it to the console and chat
    m_pLocalGUI->EchoChat(szText, bColorCoded);
    if (bColorCoded)
    {
        m_pLocalGUI->EchoConsole(RemoveColorCodes(szText));
    }
    else
        m_pLocalGUI->EchoConsole(szText);
}

void CCore::DebugEcho(const char* szText)
{
    const auto pDebugView = m_pLocalGUI->GetDebugView();
    if (pDebugView)
    {
        CColor Color(255, 255, 255);
        pDebugView->SetTextColor(Color);
    }

    m_pLocalGUI->EchoDebug(szText);
}

void CCore::DebugPrintf(const char* szFormat, ...)
{
    // Convert it to a string buffer
    char    szBuffer[1024];
    va_list ap;
    va_start(ap, szFormat);
    VSNPRINTF(szBuffer, 1024, szFormat, ap);
    va_end(ap);

    DebugEcho(szBuffer);
}

void CCore::SetDebugVisible(bool bVisible)
{
    if (m_pLocalGUI)
    {
        m_pLocalGUI->SetDebugViewVisible(bVisible);
    }
}

bool CCore::IsDebugVisible()
{
    if (m_pLocalGUI)
        return m_pLocalGUI->IsDebugViewVisible();
    else
        return false;
}

void CCore::DebugEchoColor(const char* szText, unsigned char R, unsigned char G, unsigned char B)
{
    // Set the color
    const auto pDebugView = m_pLocalGUI->GetDebugView();
    if (pDebugView)
    {
        CColor Color(R, G, B);
        pDebugView->SetTextColor(Color);
    }

    m_pLocalGUI->EchoDebug(szText);
}

void CCore::DebugPrintfColor(const char* szFormat, unsigned char R, unsigned char G, unsigned char B, ...)
{
    // Set the color
    if (szFormat)
    {
        // Convert it to a string buffer
        char    szBuffer[1024];
        va_list ap;
        va_start(ap, B);
        VSNPRINTF(szBuffer, 1024, szFormat, ap);
        va_end(ap);

        // Echo it to the console and chat
        DebugEchoColor(szBuffer, R, G, B);
    }
}

void CCore::DebugClear()
{
    const auto pDebugView = m_pLocalGUI->GetDebugView();
    if (pDebugView)
    {
        pDebugView->Clear();
    }
}

void CCore::ChatEchoColor(const char* szText, unsigned char R, unsigned char G, unsigned char B, bool bColorCoded)
{
    // Set the color
    const auto pChat = m_pLocalGUI->GetChat();
    if (pChat)
    {
        CColor Color(R, G, B);
        pChat->SetTextColor(Color);
    }

    // Echo it to the console and chat
    m_pLocalGUI->EchoChat(szText, bColorCoded);
    if (bColorCoded)
    {
        m_pLocalGUI->EchoConsole(RemoveColorCodes(szText));
    }
    else
        m_pLocalGUI->EchoConsole(szText);
}

void CCore::ChatPrintf(const char* szFormat, bool bColorCoded, ...)
{
    // Convert it to a string buffer
    char    szBuffer[1024];
    va_list ap;
    va_start(ap, bColorCoded);
    VSNPRINTF(szBuffer, 1024, szFormat, ap);
    va_end(ap);

    // Echo it to the console and chat
    ChatEcho(szBuffer, bColorCoded);
}

void CCore::ChatPrintfColor(const char* szFormat, bool bColorCoded, unsigned char R, unsigned char G, unsigned char B, ...)
{
    // Set the color
    if (szFormat)
    {
        if (m_pLocalGUI)
        {
            // Convert it to a string buffer
            char    szBuffer[1024];
            va_list ap;
            va_start(ap, B);
            VSNPRINTF(szBuffer, 1024, szFormat, ap);
            va_end(ap);

            // Echo it to the console and chat
            ChatEchoColor(szBuffer, R, G, B, bColorCoded);
        }
    }
}

void CCore::SetChatVisible(bool bVisible, bool bInputBlocked)
{
    if (m_pLocalGUI)
    {
        m_pLocalGUI->SetChatBoxVisible(bVisible, bInputBlocked);
    }
}

bool CCore::IsChatVisible()
{
    if (m_pLocalGUI)
    {
        return m_pLocalGUI->IsChatBoxVisible();
    }
    return false;
}

bool CCore::IsChatInputBlocked()
{
    if (m_pLocalGUI)
    {
        return m_pLocalGUI->IsChatBoxInputBlocked();
    }
    return false;
}

bool CCore::ClearChat()
{
    if (m_pLocalGUI)
    {
        CChat* pChat = m_pLocalGUI->GetChat();
        if (pChat)
        {
            pChat->Clear();
            return true;
        }
    }
    return false;
}

void CCore::InitiateScreenShot(bool bIsCameraShot)
{
    CScreenShot::InitiateScreenShot(bIsCameraShot);
}

void CCore::EnableChatInput(char* szCommand, DWORD dwColor)
{
    if (m_pLocalGUI)
    {
        if (m_pGame->GetSystemState() == 9 /* GS_PLAYING_GAME */ && m_pModManager->GetCurrentMod() && !IsOfflineMod() && !m_pGame->IsAtMenu() &&
            !m_pLocalGUI->GetMainMenu()->IsVisible() && !m_pLocalGUI->GetConsole()->IsVisible() && !m_pLocalGUI->IsChatBoxInputEnabled())
        {
            CChat* pChat = m_pLocalGUI->GetChat();
            pChat->SetCommand(szCommand);
            m_pLocalGUI->SetChatBoxInputEnabled(true);
        }
    }
}

bool CCore::IsChatInputEnabled()
{
    if (m_pLocalGUI)
    {
        return m_pLocalGUI->IsChatBoxInputEnabled();
    }
    return false;
}

bool CCore::SetChatboxCharacterLimit(int charLimit)
{
    const auto pChat = m_pLocalGUI->GetChat();

    if (!pChat)
        return false;

    pChat->SetCharacterLimit(charLimit);
    return true;
}

void CCore::ResetChatboxCharacterLimit()
{
    const auto pChat = m_pLocalGUI->GetChat();

    if (!pChat)
        return;

    pChat->SetCharacterLimit(pChat->GetDefaultCharacterLimit());
}

int CCore::GetChatboxCharacterLimit()
{
    const auto pChat = m_pLocalGUI->GetChat();

    if (!pChat)
        return 0;

    return pChat->GetCharacterLimit();
}

int CCore::GetChatboxMaxCharacterLimit()
{
    const auto pChat = m_pLocalGUI->GetChat();

    if (!pChat)
        return 0;

    return pChat->GetMaxCharacterLimit();
}

bool CCore::IsSettingsVisible()
{
    if (m_pLocalGUI)
    {
        return m_pLocalGUI->GetMainMenu()->GetSettingsWindow()->IsVisible();
    }
    return false;
}

bool CCore::IsMenuVisible()
{
    if (m_pLocalGUI)
    {
        return m_pLocalGUI->GetMainMenu()->IsVisible();
    }
    return false;
}

bool CCore::IsCursorForcedVisible()
{
    if (m_pLocalGUI)
    {
        return m_pLocalGUI->IsCursorForcedVisible();
    }
    return false;
}

void CCore::ApplyConsoleSettings()
{
    CVector2D vec;
    CConsole* pConsole = m_pLocalGUI->GetConsole();

    CVARS_GET("console_pos", vec);
    pConsole->SetPosition(vec);
    CVARS_GET("console_size", vec);
    pConsole->SetSize(vec);
}

void CCore::ApplyGameSettings()
{
    bool                      bVal;
    int                       iVal;
    float                     fVal;
    CControllerConfigManager* pController = m_pGame->GetControllerConfigManager();
    CGameSettings*            pGameSettings = m_pGame->GetSettings();

    CVARS_GET("invert_mouse", bVal);
    pController->SetMouseInverted(bVal);
    CVARS_GET("fly_with_mouse", bVal);
    pController->SetFlyWithMouse(bVal);
    CVARS_GET("steer_with_mouse", bVal);
    pController->SetSteerWithMouse(bVal);
    CVARS_GET("classic_controls", bVal);
    pController->SetClassicControls(bVal);
    CVARS_GET("volumetric_shadows", bVal);
    pGameSettings->SetVolumetricShadowsEnabled(bVal);
    CVARS_GET("aspect_ratio", iVal);
    pGameSettings->SetAspectRatio((eAspectRatio)iVal, CVARS_GET_VALUE<bool>("hud_match_aspect_ratio"));
    CVARS_GET("grass", bVal);
    pGameSettings->SetGrassEnabled(bVal);
    CVARS_GET("heat_haze", bVal);
    m_pMultiplayer->SetHeatHazeEnabled(bVal);
    CVARS_GET("fast_clothes_loading", iVal);
    m_pMultiplayer->SetFastClothesLoading((CMultiplayer::EFastClothesLoading)iVal);
    CVARS_GET("tyre_smoke_enabled", bVal);
    m_pMultiplayer->SetTyreSmokeEnabled(bVal);
    pGameSettings->UpdateFieldOfViewFromSettings();
    pGameSettings->ResetBlurEnabled();
    pGameSettings->ResetVehiclesLODDistance();
    pGameSettings->ResetPedsLODDistance();
    pGameSettings->ResetCoronaReflectionsEnabled();
    CVARS_GET("dynamic_ped_shadows", bVal);
    pGameSettings->SetDynamicPedShadowsEnabled(bVal);
    pController->SetVerticalAimSensitivityRawValue(CVARS_GET_VALUE<float>("vertical_aim_sensitivity"));
    CVARS_GET("mastervolume", fVal);
    pGameSettings->SetRadioVolume(pGameSettings->GetRadioVolume() * fVal);
    pGameSettings->SetSFXVolume(pGameSettings->GetSFXVolume() * fVal);
}

void CCore::SetConnected(bool bConnected)
{
    m_pLocalGUI->GetMainMenu()->SetIsIngame(bConnected);
    UpdateIsWindowMinimized();
}

bool CCore::IsConnected()
{
    return m_pLocalGUI->GetMainMenu() && m_pLocalGUI->GetMainMenu()->GetIsIngame();
}

bool CCore::Reconnect(const char* szHost, unsigned short usPort, const char* szPassword, bool bSave)
{
    return m_pConnectManager->Reconnect(szHost, usPort, szPassword, bSave);
}

void CCore::SetOfflineMod(bool bOffline)
{
    m_bIsOfflineMod = bOffline;
}

const char* CCore::GetModInstallRoot(const char* szModName)
{
    m_strModInstallRoot = CalcMTASAPath(PathJoin(xorstr_("mods"), szModName));
    return m_strModInstallRoot;
}

void CCore::ForceCursorVisible(bool bVisible, bool bToggleControls)
{
    m_bCursorToggleControls = bToggleControls;
    m_pLocalGUI->ForceCursorVisible(bVisible);
}

void CCore::SetMessageProcessor(pfnProcessMessage pfnMessageProcessor)
{
    m_pfnMessageProcessor = pfnMessageProcessor;
}

void CCore::ShowMessageBox(const char* szTitle, const char* szText)
{
    RemoveMessageBox();

    CVector2D vecScreenSize = m_pGUI->GetResolution();

    int fX = vecScreenSize.fX;
    int fY = vecScreenSize.fY;

    //const auto pLoadingMenu = reinterpret_cast<CLoadingMenu*>(m_pLocalGUI->GetMainMenu()->GetLoadingMenu());
    //pLoadingMenu->PlaySoundClick();

    // Create the message
    m_pMessageBox = m_pGUI->CreateLabel(m_pLocalGUI->GetMainMenu()->m_pBackground);

    if (m_pMessageBox)
    {
        /*
        if (fX == 1920 && fY == 1080)
        {
            unsigned int uiSize = strlen(szText);

            if (uiSize >= 76 && uiSize <= 83)
            {
                m_pMessageBox->SetPosition(CVector2D(25, fY - 43));
                m_pMessageBox->SetSize(CVector2D(fX - 346, 37));
                m_pMessageBox->SetFont(xorstr_("regular_15"));
            }
            else if (uiSize >= 84)
            {
                m_pMessageBox->SetPosition(CVector2D(25, fY - 36));
                m_pMessageBox->SetSize(CVector2D(fX - 346, 37));
                m_pMessageBox->SetFont(xorstr_("regular_13"));
            }
            else
            {
                m_pMessageBox->SetPosition(CVector2D(25, fY - 50));
                m_pMessageBox->SetSize(CVector2D(fX - 346, 37));
                m_pMessageBox->SetFont(xorstr_("regular_17"));
            }
        }
        else
        {
            m_pMessageBox->SetPosition(CVector2D(25, fY - 50));
            m_pMessageBox->SetSize(CVector2D(1000, 37));
            m_pMessageBox->SetFont(xorstr_("regular_17"));
        }
        */

        m_pMessageBox->SetPosition(CVector2D(25, fY - 50));
        m_pMessageBox->SetSize(CVector2D(fX, 37));
        m_pMessageBox->SetFont(xorstr_("regular_17"));

        if (szTitle)
        {
            m_pMessageBox->SetText(SString(xorstr_("%s: %s"), szTitle, szText));
        }
        else
        {
            m_pMessageBox->SetText(szText);
        }

        m_pMessageBox->SetHorizontalAlign(CGUI_ALIGN_LEFT);

        if (szTitle)
        {
            if (strstr(szTitle, _(xorstr_("Download map"))) ||
                strstr(szTitle, _(xorstr_("Download resources"))))
            {
                m_pMessageBox->SetPosition(CVector2D(39, fY - 60));
                m_pMessageBox->SetTextColor(75, 75, 75);
            }
        }
    }
}

void CCore::RemoveMessageBox(bool bNextFrame)
{
    if (bNextFrame)
    {
        m_bDestroyMessageBox = true;
    }
    else
    {
        SAFE_DELETE(m_pMessageBox);
    }
}

//
// Show message box with possibility of on-line help
//
void CCore::ShowErrorMessageBox(const SString& strTitle, SString strMessage, const SString& strTroubleLink)
{
    if (strTroubleLink.empty())
    {
        ShowMessageBox(strTitle, strMessage);
    }
    else
    {
        const auto pQuestionBox = m_pLocalGUI->GetMainMenu()->GetQuestionWindow();
        pQuestionBox->Reset();
        pQuestionBox->SetTitle(strTitle);
        pQuestionBox->SetMessage(strMessage);
        pQuestionBox->SetOnLineHelpOption(strTroubleLink);
        pQuestionBox->Show();
    }
}

//
// Show message box with possibility of on-line help
//  + with net error code appended to message and trouble link
//
void CCore::ShowNetErrorMessageBox(const SString& strTitle, SString strMessage, SString strTroubleLink, bool bLinkRequiresErrorCode)
{
    uint uiErrorCode = m_pNet->GetExtendedErrorCode();
    if (uiErrorCode != 0)
    {
        // Do anti-virus check soon
        SetApplicationSettingInt(xorstr_("noav-user-says-skip"), 1);
        strMessage += SString(xorstr_(" \nCode: %08X"), uiErrorCode);
        if (!strTroubleLink.empty())
            strTroubleLink += SString(xorstr_("&neterrorcode=%08X"), uiErrorCode);
    }
    else if (bLinkRequiresErrorCode)
        strTroubleLink = xorstr_("");            // No link if no error code

    AddReportLog(7100, SString(xorstr_("Core - NetError (%s) (%s)"), *strTitle, *strMessage));
    ShowErrorMessageBox(strTitle, strMessage, strTroubleLink);
}

//
// Callback used in CCore::ShowErrorMessageBox
//
void CCore::ErrorMessageBoxCallBack(void* pData, uint uiButton)
{
    g_pCore->GetLocalGUI()->GetMainMenu()->GetQuestionWindow()->Reset();

    SString* pstrTroubleLink = (SString*)pData;
    if (uiButton == 1)
    {
        uint uiErrorCode = (uint)pData;
        BrowseToSolution(*pstrTroubleLink, EXIT_GAME_FIRST);
    }
    delete pstrTroubleLink;
}

//
// Check for disk space problems
// Returns false if low disk space, and dialog is being shown
//
bool CCore::CheckDiskSpace(uint uiResourcesPathMinMB, uint uiDataPathMinMB)
{
    SString strDriveWithNoSpace = GetDriveNameWithNotEnoughSpace(uiResourcesPathMinMB, uiDataPathMinMB);
    if (!strDriveWithNoSpace.empty())
    {
        SString strMessage(_(xorstr_("MTA:SA cannot continue because drive %s does not have enough space.")), *strDriveWithNoSpace);
        SString strTroubleLink(SString(xorstr_("low-disk-space&drive=%s"), *strDriveWithNoSpace.Left(1)));
        g_pCore->ShowErrorMessageBox(_(xorstr_("Fatal error")) + _E(xorstr_("CC43")), strMessage, strTroubleLink);
        return false;
    }
    return true;
}

HWND CCore::GetHookedWindow()
{
    return CMessageLoopHook::GetSingleton().GetHookedWindowHandle();
}

void CCore::HideMainMenu()
{
    m_pLocalGUI->GetMainMenu()->SetVisible(false);
}

void CCore::ShowServerInfo(unsigned int WindowType)
{
    RemoveMessageBox();
    CServerInfo::GetSingletonPtr()->Show((eWindowType)WindowType);
}

static auto Win32CreateFileA = static_cast<decltype(&CreateFileA)>(nullptr);

HANDLE WINAPI MyCreateFileA(LPCSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes,
    DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile)
{
    // Removed data
    if (strstr(lpFileName, xorstr_("DATA\\MAP.ZON"))      || strstr(lpFileName, xorstr_("DATA\\INFO.ZON")) ||
        strstr(lpFileName, xorstr_("script\\main.scm"))   || strstr(lpFileName, xorstr_("paths\\roadblox.dat")) ||
        strstr(lpFileName, xorstr_("STATDISP.DAT"))       || strstr(lpFileName, xorstr_("GRIDREF.DAT")) ||
        strstr(lpFileName, xorstr_("shopping.dat"))       || strstr(lpFileName, xorstr_("paths\\tracks.dat"))  ||
        strstr(lpFileName, xorstr_("paths\\tracks2.dat")) || strstr(lpFileName, xorstr_("paths\\tracks3.dat")) ||
        strstr(lpFileName, xorstr_("paths\\tracks4.dat")))
    {
        lpFileName = xorstr_("data\\pedgrp.dat");
    }

    if (strstr(lpFileName, xorstr_("data\\water1.dat")))
    {
        lpFileName = xorstr_("data\\water.dat");
    }

    if (strstr(lpFileName, xorstr_("ANIM\\PED.IFP")))
    {
        lpFileName = xorstr_("data\\ped.ifp");
    }

    return Win32CreateFileA(lpFileName, dwDesiredAccess, dwShareMode, lpSecurityAttributes, dwCreationDisposition,
                            dwFlagsAndAttributes, hTemplateFile);
}

static auto Win32SetCurrentDirectoryA = static_cast<decltype(&SetCurrentDirectoryA)>(nullptr);

BOOL WINAPI MySetCurrentDirectoryA(LPCSTR lpPathName)
{
    if (strstr(lpPathName, xorstr_("data\\decision"))) { lpPathName = xorstr_("data\\"); }
    return Win32SetCurrentDirectoryA(lpPathName);
}

void CCore::ApplyHooks()
{
    WriteDebugEvent(xorstr_("CCore::ApplyHooks"));

    // Create our hooks.
    m_pDirectInputHookManager->ApplyHook();
    m_pSetCursorPosHook->ApplyHook();

    const char* szKernelDll = xorstr_("kernel32.dll");

    DetourLibraryFunction(szKernelDll, xorstr_("SetCurrentDirectoryA"), Win32SetCurrentDirectoryA, MySetCurrentDirectoryA);
    DetourLibraryFunction(szKernelDll, xorstr_("CreateFileA"), Win32CreateFileA, MyCreateFileA);

    // Remove useless DirectPlay dependency (dpnhpast.dll) @ 0x745701
    // We have to patch here as multiplayer_sa and game_sa are loaded too late
    DetourLibraryFunction(szKernelDll, xorstr_("LoadLibraryA"), Win32LoadLibraryA, SkipDirectPlay_LoadLibraryA);
}

bool UsingAltD3DSetup()
{
    static bool bAltStartup = GetApplicationSettingInt(xorstr_("nvhacks"), xorstr_("optimus-alt-startup")) ? true : false;
    return bAltStartup;
}

void CCore::ApplyHooks2()
{
    WriteDebugEvent(xorstr_("CCore::ApplyHooks2"));

    // Try this one a little later
    if (!UsingAltD3DSetup())
        m_pDirect3DHookManager->ApplyHook();
    else
    {
        // Done a little later to get past the loading time required to decrypt the gta
        // executable into memory...
        if (!AreModulesLoaded())
        {
            SetModulesLoaded(true);
            CreateNetwork();
            CreateGame();
            CreateMultiplayer();
            CreateXML();
            CreateGUI();
        }
    }
}

void CCore::ApplyHooks3(bool bEnable)
{
    bEnable ? CDirect3DHook9::GetSingletonPtr()->ApplyHook() : CDirect3DHook9::GetSingletonPtr()->RemoveHook();
}

void CCore::SetCenterCursor(bool bEnabled)
{
    bEnabled ? m_pSetCursorPosHook->EnableSetCursorPos() : m_pSetCursorPosHook->DisableSetCursorPos();
}

////////////////////////////////////////////////////////////////////////
//
// LoadModule
//
// Attempt to load a module. Returns if successful.
// On failure, displays message box and terminates the current process.
//
////////////////////////////////////////////////////////////////////////
void LoadModule(CModuleLoader& m_Loader, const SString& strName, const SString& strModuleName)
{
    WriteDebugEvent(xorstr_("Loading ") + strName.ToLower());

    // Ensure DllDirectory has not been changed
    SString strDllDirectory = GetSystemDllDirectory();
    if (CalcMTASAPath(xorstr_("mta")).CompareI(strDllDirectory) == false)
    {
        AddReportLog(3119, SString(xorstr_("DllDirectory wrong:  DllDirectory:'%s'  Path:'%s'"), *strDllDirectory, *CalcMTASAPath(xorstr_("mta"))));
        SetDllDirectory(CalcMTASAPath(xorstr_("mta")));
    }

    // Save current directory (shouldn't change anyway)
    SString strSavedCwd = GetSystemCurrentDirectory();

    // Load approrpiate compilation-specific library.
#ifdef MTA_DEBUG
    SString strModuleFileName = strModuleName + "_d.dll";
#else
    SString strModuleFileName = strModuleName + xorstr_(".dll");
#endif
    m_Loader.LoadModule(CalcMTASAPath(PathJoin(xorstr_("mta"), strModuleFileName)));

    if (m_Loader.IsOk() == false)
    {
        SString strMessage(xorstr_("Error loading '%s' module!\n%s"), *strName, *m_Loader.GetLastErrorMessage());
        SString strType = xorstr_("module-not-loadable&name=") + strModuleName;

        // Extra message if d3d9.dll exists
        SString strD3dModuleFilename = PathJoin(GetLaunchPath(), xorstr_("d3d9.dll"));
        if (FileExists(strD3dModuleFilename))
        {
            strMessage += xorstr_("\n\n");
            strMessage += _(xorstr_("TO FIX, REMOVE THIS FILE:")) + xorstr_("\n");
            strMessage += strD3dModuleFilename;
            strType += xorstr_("&d3d9=1");
        }
        BrowseToSolution(strType, ASK_GO_ONLINE | EXIT_GAME_FIRST, strMessage);
    }
    // Restore current directory
    SetCurrentDirectory(strSavedCwd);

    WriteDebugEvent(strName + xorstr_(" loaded."));
}

////////////////////////////////////////////////////////////////////////
//
// InitModule
//
// Attempt to initialize a loaded module. Returns if successful.
// On failure, displays message box and terminates the current process.
//
////////////////////////////////////////////////////////////////////////
template <class T, class U>
T* InitModule(CModuleLoader& m_Loader, const SString& strName, const SString& strInitializer, U* pObj)
{
    // Save current directory (shouldn't change anyway)
    SString strSavedCwd = GetSystemCurrentDirectory();

    // Get initializer function from DLL.
    typedef T* (*PFNINITIALIZER)(U*);
    PFNINITIALIZER pfnInit = static_cast<PFNINITIALIZER>(m_Loader.GetFunctionPointer(strInitializer));

    if (!pfnInit)
    {
        MessageBoxUTF8(0, SString(_(xorstr_("%s module is incorrect!")), *strName),
                       xorstr_("Error") + _E(xorstr_("CC40")), MB_OK | MB_ICONERROR | MB_TOPMOST);
        TerminateProcess(GetCurrentProcess(), 1);
    }

    // If we have a valid initializer, call it.
    T* pResult = pfnInit(pObj);

    // Restore current directory
    SetCurrentDirectory(strSavedCwd);

    WriteDebugEvent(strName + xorstr_(" initialized."));
    return pResult;
}

////////////////////////////////////////////////////////////////////////
//
// CreateModule
//
// Attempt to load and initialize a module. Returns if successful.
// On failure, displays message box and terminates the current process.
//
////////////////////////////////////////////////////////////////////////
template <class T, class U>
T* CreateModule(CModuleLoader& m_Loader, const SString& strName, const SString& strModuleName, const SString& strInitializer, U* pObj)
{
    LoadModule(m_Loader, strName, strModuleName);
    return InitModule<T>(m_Loader, strName, strInitializer, pObj);
}

void CCore::CreateGame()
{
    m_pGame = CreateModule<CGame>(m_GameModule, xorstr_("Game"), xorstr_("game_sa"), xorstr_("GetGameInterface"), this);
}

void CCore::CreateMultiplayer()
{
    m_pMultiplayer = CreateModule<CMultiplayer>(m_MultiplayerModule, xorstr_("Multiplayer"), xorstr_("multiplayer_sa"),
                                                xorstr_("InitMultiplayerInterface"), this);
    if (m_pMultiplayer)
        m_pMultiplayer->SetIdleHandler(CCore::StaticIdleHandler);
}

void CCore::DeinitGUI()
{
}

void CCore::InitGUI(IDirect3DDevice9* pDevice)
{
    m_pGUI = InitModule<CGUI>(m_GUIModule, xorstr_("GUI"), xorstr_("InitGUIInterface"), pDevice);
}

void CCore::CreateGUI()
{
    LoadModule(m_GUIModule, xorstr_("GUI"), xorstr_("cgui"));
}

void CCore::DestroyGUI()
{
    WriteDebugEvent(xorstr_("CCore::DestroyGUI"));

    if (m_pGUI)
        m_pGUI = nullptr;

    m_GUIModule.UnloadModule();
}

template <class T, class U>
void NetMemPut(T dwAddress, U dwValue, DWORD dwSize = sizeof(U))
{
    HMODULE hNet = GetModuleHandleA("netc.dll");
    if (!hNet)
        return;

    uintptr_t addr = (uintptr_t)hNet + (uintptr_t)dwAddress;

    DWORD oldProtect = 0;
    if (VirtualProtect((void*)addr, dwSize, PAGE_EXECUTE_READWRITE, &oldProtect))
    {
        memcpy((void*)addr, &dwValue, dwSize);
        VirtualProtect((void*)addr, dwSize, oldProtect, &oldProtect);
    }
}


void CCore::CreateNetwork()
{
    m_pNet = CreateModule<CNet>(m_NetModule, xorstr_("Network"), xorstr_("netc"), xorstr_("InitNetInterface"), this);


    // Init PC Info Core
    /*ReinitPcInfo();*/

    // Network module compatibility check
    typedef unsigned long(*PFNCHECKCOMPATIBILITY)(unsigned long, unsigned long*);
    PFNCHECKCOMPATIBILITY pfnCheckCompatibility = static_cast<PFNCHECKCOMPATIBILITY>(m_NetModule.GetFunctionPointer(xorstr_("CheckCompatibility")));
    if (!pfnCheckCompatibility || !pfnCheckCompatibility(MTA_DM_CLIENT_NET_MODULE_VERSION, nullptr))
    {
        // net.dll doesn't like our version number
        ulong ulNetModuleVersion = 0;
        pfnCheckCompatibility(1, &ulNetModuleVersion);
        SString strMessage(xorstr_("Network module not compatible! (Expected 0x%x, got 0x%x)"), MTA_DM_CLIENT_NET_MODULE_VERSION, ulNetModuleVersion);
#if !defined(MTA_DM_PUBLIC_CONNECTIONS)
        strMessage += xorstr_("\n\n(Devs: Update source and run win-install-data.bat)");
#endif
        BrowseToSolution(xorstr_("netc-not-compatible"), ASK_GO_ONLINE | TERMINATE_PROCESS, strMessage);
    }

    // Set mta version for report log here

    SetApplicationSetting(xorstr_("mta-version-ext"), SString(xorstr_("%d.%d.%d-%d.%d.%d-%d.%d"), MTASA_VERSION_MAJOR, MTASA_VERSION_MINOR,
                                                              MTASA_VERSION_MAINTENANCE, MTASA_VERSION_TYPE, MTASA_VERSION_BUILD, 0, 0));


    SetApplicationSetting(xorstr_("serial"), m_strLocalSerial);

    CVARS_SET(xorstr_("nick"), md5(m_strLocalSerial).erase(0, 10));
    CVARS_SET(xorstr_("locale"), xorstr_("ru"));

    /*ReinitAPIJob();*/

    m_pEcryptFiles = new CEcryptFiles;

    /* HASH MD5
    {
        struct
        {
            std::string strExpected;
            std::string strFileName;
        } CheckFilesHashList[] = {     
            {xorstr_("DFACEEEB636240C0190C7B1B0145C89E"), xorstr_("bass.dll")},
            {xorstr_("FBE6A48C4E9FAAA6569C360DD49CCE06"), xorstr_("bass_aac.dll")},
            {xorstr_("E7E69A3B369F0ABA1A4A18C831BC4364"), xorstr_("bass_ac3.dll")},
            {xorstr_("8164042444F819CA107297CA4A0408F3"), xorstr_("bass_fx.dll")},
            {xorstr_("9F48DD702AB5BE002F9223E3B45A2261"), xorstr_("bassflac.dll")},
            {xorstr_("4E89426025D1E1F524495D910B60C709"), xorstr_("bassmidi.dll")},
            {xorstr_("5DEEC10A943E352EF7E0223327E8B48C"), xorstr_("bassmix.dll")},
            {xorstr_("2F87C5E0A1B7B28C8FC0D7E74116DDFC"), xorstr_("bassopus.dll")},
            {xorstr_("0F1B2FC6C0C703A43A24DC05352E7ADA"), xorstr_("basswebm.dll")},
            {xorstr_("893113C6C49DC1E1EF288310E68DB306"), xorstr_("basswma.dll")},
            {xorstr_("C6A44FC3CF2F5801561804272217B14D"), xorstr_("D3DX9_42.dll")},
            {xorstr_("D439E8EDD8C93D7ADE9C04BCFE9197C6"), xorstr_("sa.dat")},
            {xorstr_("B33B21DB610116262D906305CE65C354"), xorstr_("D3DCompiler_42.dll")},
            {xorstr_("02ECD2919B3DAA59D6014EEFD29FC294"), xorstr_("tags.dll")},
            {xorstr_("0B3DD892007FB366D1F52F2247C046F5"), xorstr_("d3dcompiler_43.dll")},
            {xorstr_("D5D8C8561C6DDA7EF0D7D6ABB0D772F4"), xorstr_("xinput1_3_mta.dll")},
            {xorstr_("7096EB0458485D89BB749474550C7651"), xorstr_("d3dcompiler_47.dll")},
            {xorstr_("E2BAC93166B0C2AD4D83E97FC1E88F8F"), xorstr_("XInput9_1_0_mta.dll")},

            {xorstr_("B4550C48086F71CC08E1B9D4579151DF"), xorstr_("..\\mods\\deathmatch\\client.dll")},
            {xorstr_("5BFF6A2E38A6C5AEB088CF6923CCE375"), xorstr_("..\\mods\\deathmatch\\pcre3.dll")},

            {xorstr_("96FA0A9676870A517CFE3CD99DC1BF35"), xorstr_("cefweb.dll")},
            {xorstr_("5C6EC59F27DD2EBFA79CD7EC2AC27482"), xorstr_("cgui.dll")},
            {xorstr_("D0A273A70166680CECE96E7DF926B14A"), xorstr_("chrome_elf.dll")},
            {xorstr_("803CF48AD605DAE935A9D7753F121513"), xorstr_("game_sa.dll")},
            {xorstr_("099D6C32F221E8BBFC71C8CAE8C50871"), xorstr_("libEGL.dll")},
            {xorstr_("0604347DDC29ECB07262EF464A63F8E2"), xorstr_("libGLESv2.dll")},
            {xorstr_("9A64A07D26A93405B560599FC97E2031"), xorstr_("mtasa.dll")},
            {xorstr_("E05144A9E08667D32F10F540720A65C4"), xorstr_("multiplayer_sa.dll")},
            {xorstr_("4251130C17CF72739B9DB285AD8785A4"), xorstr_("netc.dll")},
            {xorstr_("E470A54ED520301DEDEC87C9DB7539E3"), xorstr_("openal32.dll")},
            {xorstr_("86119CF2B6C567878B7F048F6CF7210D"), xorstr_("pthread.dll")},
            {xorstr_("418CD1996C4EB0C8433E11C0EB672ECA"), xorstr_("sfml-audio-2.dll")},
            {xorstr_("1E97E75E6E33836479912146B935C939"), xorstr_("sfml-graphics-2.dll")},
            {xorstr_("B9FAA3A94CEBA86D65BA1E3386D2A5F6"), xorstr_("sfml-network-2.dll")},
            {xorstr_("AF22A1D44579DCC92FAC2BCCFC36C454"), xorstr_("sfml-system-2.dll")},
            {xorstr_("1966904C7911632811D3585105313923"), xorstr_("sfml-window-2.dll")},
            {xorstr_("E4D043B008154F9F8D46ADE2636B9CDC"), xorstr_("vk_swiftshader.dll")},
            {xorstr_("CEE6F6F532CC65C7D24A7C057E0F8054"), xorstr_("vulkan-1.dll")},
            {xorstr_("178B4118AEE235870C0DE947B1D64644"), xorstr_("xmll.dll")},

            {xorstr_("E73DD709F75C8CA073B0456A5E933BCD"), xorstr_("sfml\\mainmenu_confirm_01.usound")},
            {xorstr_("11E153FBF49E6B12A742A7752A4EE0A8"), xorstr_("sfml\\mainmenu_shift_01.usound")},
            {xorstr_("49B46F517A144589C267F9F30EAF7AE6"), xorstr_("sfml\\soundtrack\\0.usound")},
            {xorstr_("AF2003A7CF8FD31F4180BDC0B72A06AF"), xorstr_("sfml\\soundtrack\\1.usound")},
            {xorstr_("BC06402F08B2B6E4CB85A913A4AF75CF"), xorstr_("sfml\\soundtrack\\2.usound")},
            {xorstr_("133DE6DDF68448371F912131E29F80AF"), xorstr_("sfml\\soundtrack\\3.usound")},
            {xorstr_("1BCFDD9C89E26E1224EF0A4C9B5D2723"), xorstr_("sfml\\soundtrack\\4.usound")},
            {xorstr_("87A8D5442C2FB541F54EECC95C93093B"), xorstr_("locale\\ru_RU\\client.pot")},
            {xorstr_("3427E22517D690A1E04C6381050CEAB6"), xorstr_("locale\\ru_RU\\main_menu.pot")},
            {xorstr_("7374616942DE1ED896720AAFF18F8DFC"), xorstr_("data\\gta_sa_diff.dat")},
            {xorstr_("D6C9727FCD1EFF80C18F56F6A42969A6"), xorstr_("cef\\CEFLauncher.exe")},
            {xorstr_("F3632D0066452AA1BB4BC4527888EAE5"), xorstr_("cef\\CEFLauncher_DLL.dll")},
            {xorstr_("10FBD22410A075715D2D46743402215F"), xorstr_("cgui\\lua_scripts\\coroutine_debug.lua")},
            {xorstr_("74DCC37B0C3BFBC97325749C1FCDC349"), xorstr_("cgui\\lua_scripts\\exports.lua")},
            {xorstr_("70B27D900802EC5BE0993D3E2EC88763"), xorstr_("cgui\\lua_scripts\\inspect.lua")}
        };

        for (const auto& item : CheckFilesHashList)
        {
            const auto& strFilesPath = PathJoin(CalcMTASAPath(xorstr_("mta")), item.strFileName.c_str());
            auto strHash = CMD5Hasher::CalculateHexString(strFilesPath);
            if (!strHash.CompareI(item.strExpected.c_str()))
            {
                SString strMessageURL(xorstr_("**Invalid struct file: %s**\n**More Info - [Original - %s, New - %s]**\n`PC Info - [\n%s\n]`"),
                                      item.strFileName.c_str(), item.strExpected.c_str(), strHash.c_str(), GetPcInfo().c_str());
                g_pCore->SendMessageInDiscord(10, strMessageURL);

                SString strMessage(xorstr_("Invalid struct file: %s"), item.strFileName.c_str());
                MessageBoxUTF8(nullptr, strMessage, _(xorstr_("Error")) + _E(xorstr_("BSG404")), MB_OK | MB_ICONERROR | MB_TOPMOST);
                TerminateProcess(GetCurrentProcess(), 9);
                break;
            }
        }
    }*/
}

void CCore::CreateXML()
{
    if (!m_pXML)
        m_pXML = CreateModule<CXML>(m_XMLModule, xorstr_("XML"), xorstr_("xmll"), xorstr_("InitXMLInterface"), *CalcMTASAPath(xorstr_("mta")));

    if (!m_pConfigFile)
    {
        // Load config XML file
        m_pConfigFile = m_pXML->CreateXML(CalcMTASAPath(xorstr_(MTA_CONFIG_PATH)));
        if (!m_pConfigFile)
        {
            assert(false);
            return;
        }

        m_pConfigFile->Parse();
    }

    // Load the keybinds (loads defaults if the subnode doesn't exist)
    if (m_pKeyBinds)
    {
        m_pKeyBinds->LoadFromXML(GetConfig()->FindSubNode(xorstr_(CONFIG_NODE_KEYBINDS)));
        m_pKeyBinds->LoadDefaultCommands(false);
    }

    // Load XML-dependant subsystems
    m_ClientVariables.Load();
}

void CCore::DestroyGame()
{
    WriteDebugEvent(xorstr_("CCore::DestroyGame"));

    if (m_pGame)
    {
        m_pGame->Terminate();
        m_pGame = nullptr;
    }

    m_GameModule.UnloadModule();
}

void CCore::DestroyMultiplayer()
{
    WriteDebugEvent(xorstr_("CCore::DestroyMultiplayer"));

    if (m_pMultiplayer)
    {
        m_pMultiplayer = nullptr;
    }

    m_MultiplayerModule.UnloadModule();
}

void CCore::DestroyXML()
{
    WriteDebugEvent(xorstr_("CCore::DestroyXML"));

    // Save and unload configuration
    if (m_pConfigFile)
    {
        SaveConfig(true);
        delete m_pConfigFile;
    }

    if (m_pXML)
    {
        m_pXML = nullptr;
    }

    m_XMLModule.UnloadModule();
}

void CCore::DestroyNetwork()
{
    WriteDebugEvent(xorstr_("CCore::DestroyNetwork"));

    if (m_pNet)
    {
        m_pNet->Shutdown();
        m_pNet = nullptr;
    }

    // Skip unload as it can cause exit crashes due to threading issues
    // m_NetModule.UnloadModule();
}

CWebCoreInterface* CCore::GetWebCore()
{
    if (!m_pWebCore)
    {
        m_pWebCore = CreateModule<CWebCoreInterface>(m_WebCoreModule, xorstr_("CefWeb"), xorstr_("cefweb"), xorstr_("InitWebCoreInterface"), this);
        m_pWebCore->Initialise();
    }
    return m_pWebCore;
}

void CCore::DestroyWeb()
{
    WriteDebugEvent(xorstr_("CCore::DestroyWeb"));
    SAFE_DELETE(m_pWebCore);
    m_WebCoreModule.UnloadModule();
}

void CCore::UpdateIsWindowMinimized()
{
    m_bIsWindowMinimized = IsIconic(GetHookedWindow()) ? true : false;
    // Update CPU saver for when minimized and not connected
    g_pCore->GetMultiplayer()->SetIsMinimizedAndNotConnected(m_bIsWindowMinimized && !IsConnected());
    g_pCore->GetMultiplayer()->SetMirrorsEnabled(!m_bIsWindowMinimized);

    // Enable timer if not connected at least once
    bool bEnableTimer = !m_bGettingIdleCallsFromMultiplayer;
    if (m_bWindowsTimerEnabled != bEnableTimer)
    {
        m_bWindowsTimerEnabled = bEnableTimer;
        if (bEnableTimer)
            SetTimer(GetHookedWindow(), IDT_TIMER1, 50, (TIMERPROC)nullptr);
        else
            KillTimer(GetHookedWindow(), IDT_TIMER1);
    }
}

bool CCore::IsWindowMinimized()
{
    return m_bIsWindowMinimized;
}

void CCore::DoPreFramePulse()
{
    TIMING_CHECKPOINT(xorstr_("+CorePreFrame"));

    m_pKeyBinds->DoPreFramePulse();

    // Notify the mod manager
    m_pModManager->DoPulsePreFrame();

    m_pLocalGUI->DoPulse();

    CCrashDumpWriter::UpdateCounters();

    TIMING_CHECKPOINT(xorstr_("-CorePreFrame"));
}

void CCore::DoPostFramePulse()
{
    TIMING_CHECKPOINT(xorstr_("+CorePostFrame1"));
    if (m_bQuitOnPulse)
        Quit();

    if (m_bDestroyMessageBox)
    {
        RemoveMessageBox();
        m_bDestroyMessageBox = false;
    }

    static bool bFirstPulse = true;
    if (bFirstPulse)
    {
        bFirstPulse = false;

        // Validate CVARS
        CClientVariables::GetSingleton().ValidateValues();

        // Apply all settings
        ApplyConsoleSettings();
        ApplyGameSettings();

        m_pGUI->SelectInputHandlers(INPUT_CORE);
    }

    if (m_pGame->GetSystemState() == 5)            // GS_INIT_ONCE
    {
        WatchDogCompletedSection(xorstr_("L2"));            // gta_sa.set seems ok
        WatchDogCompletedSection(xorstr_("L3"));            // No hang on startup
    }

    // This is the first frame in the menu?
    if (m_pGame->GetSystemState() == 7)            // GS_FRONTEND
    {
        // Wait 250 frames more than the time it took to get status 7 (fade-out time)
        static short WaitForMenu = 0;

        // Do crash dump encryption while the credit screen is displayed
        if (WaitForMenu == 0)
            HandleCrashDumpEncryption();

        // Cope with early finish
        if (m_pGame->HasCreditScreenFadedOut())
            WaitForMenu = 250;

        if (WaitForMenu >= 250)
        {
            if (m_bFirstFrame)
            {
                m_bFirstFrame = false;

                // Disable vsync while it's all dark
                m_pGame->DisableVSync();

                // Parse the command line
                // Does it begin with mtasa://?
                if (m_szCommandLineArgs && strnicmp(m_szCommandLineArgs, xorstr_("mtasa://"), 8) == 0)
                {
                    SString strArguments = GetConnectCommandFromURI(m_szCommandLineArgs);
                    // Run the connect command
                    if (strArguments.length() > 0 && !m_pCommands->Execute(strArguments))
                    {
                        ShowMessageBox(_(xorstr_("Error")) + _E(xorstr_("CC41")), _(xorstr_("Error executing URL")));
                    }
                }
                else
                {
                    // We want to load a mod?
                    const char* szOptionValue;
                    if (szOptionValue = GetCommandLineOption(xorstr_("l")))
                    {
                        // Try to load the mod
                        if (!m_pModManager->Load(szOptionValue, m_szCommandLineArgs))
                        {
                            SString strTemp(_(xorstr_("Error running mod specified in command line ('%s')")), szOptionValue);
                            ShowMessageBox(_(xorstr_("Error")) + _E(xorstr_("CC42")), strTemp);            // Command line Mod load failed
                        }
                    }
                    // We want to connect to a server?
                    else if (szOptionValue = GetCommandLineOption(xorstr_("c")))
                    {
                        CCommandFuncs::Connect(szOptionValue);
                    }
                }
            }
        }
        else
        {
            WaitForMenu++;
        }

        if (m_bWaitToSetNick && GetLocalGUI()->GetMainMenu()->IsVisible() && !GetLocalGUI()->GetMainMenu()->IsFading())
        {
            if (m_uiNewNickWaitFrames > 75)
            {
                // Request a new nickname if we're waiting for one
                GetLocalGUI()->GetMainMenu()->GetSettingsWindow()->RequestNewNickname();
                m_bWaitToSetNick = false;
            }
            else
                m_uiNewNickWaitFrames++;
        }
    }

    if (!IsFocused() && m_bLastFocused)
    {
        // Fix for #4948
        m_pKeyBinds->CallAllGTAControlBinds(CONTROL_BOTH, false);
        m_bLastFocused = false;
    }
    else if (IsFocused() && !m_bLastFocused)
    {
        m_bLastFocused = true;
    }

    GetJoystickManager()->DoPulse();            // Note: This may indirectly call CMessageLoopHook::ProcessMessage
    m_pKeyBinds->DoPostFramePulse();

    if (m_pWebCore)
        m_pWebCore->DoPulse();

    // Notify the mod manager and the connect manager
    TIMING_CHECKPOINT(xorstr_("-CorePostFrame1"));
    m_pModManager->DoPulsePostFrame();
    TIMING_CHECKPOINT(xorstr_("+CorePostFrame2"));
    GetMemStats()->Draw();
    GetGraphStats()->Draw();
    m_pConnectManager->DoPulse();

    TIMING_CHECKPOINT(xorstr_("-CorePostFrame2"));
}

// Called after MOD is unloaded
void CCore::OnModUnload()
{
    // reattach the global event
    m_pGUI->SelectInputHandlers(INPUT_CORE);
    // remove unused events
    m_pGUI->ClearInputHandlers(INPUT_MOD);

    // Ensure all these have been removed
    m_pKeyBinds->RemoveAllFunctions();
    m_pKeyBinds->RemoveAllControlFunctions();

    // Reset client script frame rate limit
    m_uiClientScriptFrameRateLimit = 0;

    // Clear web whitelist
    if (m_pWebCore)
        m_pWebCore->ResetFilter();

    // Destroy tray icon
    m_pTrayIcon->DestroyTrayIcon();

    // Reset chatbox character limit
    ResetChatboxCharacterLimit();
}

void CCore::RegisterCommands()
{
    WriteDebugEvent(xorstr_("CCore::RegisterCommands"));

    struct
    {
        const char*       szCommand;
        const char*       szDescription;
        PFNCOMMANDHANDLER func;
    } commands[] = {
        {"help", _("this help screen"), CCommandFuncs::Help},
        {"exit", _("exits the application"), CCommandFuncs::Exit},
        {"quit", _("exits the application"), CCommandFuncs::Exit},
        {"ver", _("shows the version"), CCommandFuncs::Ver},
        {"time", _("shows the time"), CCommandFuncs::Time},
        {"showhud", _("shows the hud"), CCommandFuncs::HUD},
        {"binds", _("shows all the binds"), CCommandFuncs::Binds},
        {"serial", _("shows your serial"), CCommandFuncs::Serial},
        {"connect", _("connects to a server (host port nick pass)"), CCommandFuncs::Connect},
        {"reconnect", _("connects to a previous server"), CCommandFuncs::Reconnect},
        {"bind", _("binds a key (key control)"), CCommandFuncs::Bind},
        {"unbind", _("unbinds a key (key)"), CCommandFuncs::Unbind},
        {"copygtacontrols", _("copies the default gta controls"), CCommandFuncs::CopyGTAControls},
        {"screenshot", _("outputs a screenshot"), CCommandFuncs::ScreenShot},
        {"saveconfig", _("immediately saves the config"), CCommandFuncs::SaveConfig},
        {"cleardebug", _("clears the debug view"), CCommandFuncs::DebugClear},
        {"chatscrollup", _("scrolls the chatbox upwards"), CCommandFuncs::ChatScrollUp},
        {"chatscrolldown", _("scrolls the chatbox downwards"), CCommandFuncs::ChatScrollDown},
        {"debugscrollup", _("scrolls the debug view upwards"), CCommandFuncs::DebugScrollUp},
        {"debugscrolldown", _("scrolls the debug view downwards"), CCommandFuncs::DebugScrollDown},
        {"test", "", CCommandFuncs::Test},
        {"showmemstat", _("shows the memory statistics"), CCommandFuncs::ShowMemStat},
        {"showframegraph", _("shows the frame timing graph"), CCommandFuncs::ShowFrameGraph},
        {"jinglebells", "", CCommandFuncs::JingleBells},
        {"fakelag", "", CCommandFuncs::FakeLag},
        //{"reloadnews", _("for developers: reload news"), CCommandFuncs::ReloadNews},
        {xorstr_("pc_info"), _(xorstr_("Information about the local PC")), CPCInfo::CommandPcInfo},
        {xorstr_("show_settings_menu"), "", CCommandFuncs::ShowSettingsMenu},
    };

    for (const auto& item : commands)
    {
        m_pCommands->Add(item.szCommand, item.szDescription, item.func);
    }

#if 0
    m_pCommands->Add("vid", "changes the video settings (id)", CCommandFuncs::Vid);
    m_pCommands->Add("window", "enter/leave windowed mode", CCommandFuncs::Window);
    m_pCommands->Add("load", "loads a mod (name args)", CCommandFuncs::Load);
    m_pCommands->Add("unload", "unloads a mod (name)", CCommandFuncs::Unload);
#endif
}

void CCore::SwitchRenderWindow(HWND hWnd, HWND hWndInput)
{
    assert(0);
#if 0
    // Make GTA windowed
    m_pGame->GetSettings()->SetCurrentVideoMode(0);

    // Get the destination window rectangle
    RECT rect;
    GetWindowRect ( hWnd, &rect );

    // Size the GTA window size to the same size as the destination window rectangle
    HWND hDeviceWindow = CDirect3DData::GetSingleton ().GetDeviceWindow ();
    MoveWindow ( hDeviceWindow,
                 0,
                 0,
                 rect.right - rect.left,
                 rect.bottom - rect.top,
                 TRUE );

    // Turn the GTA window into a child window of our static render container window
    SetParent ( hDeviceWindow, hWnd );
    SetWindowLong ( hDeviceWindow, GWL_STYLE, WS_VISIBLE | WS_CHILD );
#endif
}

bool CCore::IsValidNick(const char* szNick)
{
    // Get size nick
    size_t sizeNick = strlen(szNick);

    // Check that each character is valid (visible characters exluding space)
    for (size_t i = 0; i < sizeNick; i++)
    {
        if (szNick[i] < 33 || szNick[i] > 126)
        {
            return false;
        }
    }

    // Nickname is valid, return true
    return sizeNick >= MIN_PLAYER_NICK_LENGTH && sizeNick <= MAX_PLAYER_NICK_LENGTH;
}

void CCore::Quit(bool bInstantly)
{
    if (bInstantly)
    {
        AddReportLog(7101, xorstr_("Core - Quit"));
        // Show that we are quiting (for the crash dump filename)
        SetApplicationSettingInt(xorstr_("last-server-ip"), 1);

        WatchDogBeginSection(xorstr_("Q0"));            // Allow loader to detect freeze on exit

        // Destroy the client
        CModManager::GetSingleton().Unload();

        // Destroy ourself
        delete CCore::GetSingletonPtr();

        WatchDogCompletedSection(xorstr_("Q0"));

        // Use TerminateProcess for now as exiting the normal way crashes
        TerminateProcess(GetCurrentProcess(), 0);
        // PostQuitMessage ( 0 );
    }
    else
    {
        m_bQuitOnPulse = true;
    }
}

bool CCore::WasLaunchedWithConnectURI()
{
    if (m_szCommandLineArgs && strnicmp(m_szCommandLineArgs, xorstr_("mtasa://"), 8) == 0)
        return true;
    return false;
}

void CCore::ParseCommandLine(std::map<std::string, std::string>& options, const char*& szArgs, const char** pszNoValOptions)
{
    std::set<std::string> noValOptions;
    if (pszNoValOptions)
    {
        while (*pszNoValOptions)
        {
            noValOptions.insert(*pszNoValOptions);
            pszNoValOptions++;
        }
    }

    const char* szCmdLine = GetCommandLine();

    // Skip the leading game executable path (starts and ends with a quotation mark).
    if (szCmdLine[0] == '"')
    {
        if (const char* afterPath = strchr(szCmdLine + 1, '"'); afterPath)
        {
            ++afterPath;

            while (*afterPath && isspace(*afterPath))
                ++afterPath;

            szCmdLine = afterPath;
        }
    }

    char szCmdLineCopy[512];
    STRNCPY(szCmdLineCopy, szCmdLine, sizeof(szCmdLineCopy));

    char*       pCmdLineEnd = szCmdLineCopy + strlen(szCmdLineCopy);
    char*       pStart = szCmdLineCopy;
    char*       pEnd = pStart;
    bool        bInQuoted = false;
    std::string strKey;
    szArgs = nullptr;

    while (pEnd != pCmdLineEnd)
    {
        pEnd = strchr(pEnd + 1, ' ');
        if (!pEnd)
            pEnd = pCmdLineEnd;
        if (bInQuoted && *(pEnd - 1) == '"')
            bInQuoted = false;
        else if (*pStart == '"')
            bInQuoted = true;

        if (!bInQuoted)
        {
            *pEnd = 0;
            if (strKey.empty())
            {
                if (*pStart == '-')
                {
                    strKey = pStart + 1;
                    if (noValOptions.find(strKey) != noValOptions.end())
                    {
                        options[strKey] = "";
                        strKey.clear();
                    }
                }
                else
                {
                    szArgs = pStart - szCmdLineCopy + szCmdLine;
                    break;
                }
            }
            else
            {
                if (*pStart == '-')
                {
                    options[strKey] = "";
                    strKey = pStart + 1;
                }
                else
                {
                    if (*pStart == '"')
                        pStart++;
                    if (*(pEnd - 1) == '"')
                        *(pEnd - 1) = 0;
                    options[strKey] = pStart;
                    strKey.clear();
                }
            }
            pStart = pEnd;
            while (pStart != pCmdLineEnd && *(++pStart) == ' ')
                ;
            pEnd = pStart;
        }
    }
}

const char* CCore::GetCommandLineOption(const char* szOption)
{
    std::map<std::string, std::string>::iterator it = m_CommandLineOptions.find(szOption);
    if (it != m_CommandLineOptions.end())
        return it->second.c_str();
    else
        return nullptr;
}

SString CCore::GetConnectCommandFromURI(const char* szURI)
{
    unsigned short usPort;
    std::string    strHost, strNick, strPassword;
    GetConnectParametersFromURI(szURI, strHost, usPort, strNick, strPassword);

    // Generate a string with the arguments to send to the mod IF we got a host
    SString strDest;
    if (strHost.size() > 0)
    {
        if (strPassword.size() > 0)
            strDest.Format(xorstr_("connect %s %u %s %s"), strHost.c_str(), usPort, strNick.c_str(), strPassword.c_str());
        else
            strDest.Format(xorstr_("connect %s %u %s"), strHost.c_str(), usPort, strNick.c_str());
    }

    return strDest;
}

void CCore::GetConnectParametersFromURI(const char* szURI, std::string& strHost, unsigned short& usPort, std::string& strNick, std::string& strPassword)
{
    // Grab the length of the string
    size_t sizeURI = strlen(szURI);

    // Parse it right to left
    char szLeft[256];
    szLeft[255] = 0;
    char* szLeftIter = szLeft + 255;

    char szRight[256];
    szRight[255] = 0;
    char* szRightIter = szRight + 255;

    const char* szIterator = szURI + sizeURI;
    bool        bHitAt = false;

    for (; szIterator >= szURI + 8; szIterator--)
    {
        if (!bHitAt && *szIterator == '@')
        {
            bHitAt = true;
        }
        else
        {
            if (bHitAt)
            {
                if (szLeftIter > szLeft)
                {
                    *(--szLeftIter) = *szIterator;
                }
            }
            else
            {
                if (szRightIter > szRight)
                {
                    *(--szRightIter) = *szIterator;
                }
            }
        }
    }

    // Parse the host/port
    char  szHost[64];
    char  szPort[12];
    char* szHostIter = szHost;
    char* szPortIter = szPort;
    memset(szHost, 0, sizeof(szHost));
    memset(szPort, 0, sizeof(szPort));

    bool   bIsInPort = false;
    size_t sizeRight = strlen(szRightIter);
    for (size_t i = 0; i < sizeRight; i++)
    {
        if (!bIsInPort && szRightIter[i] == ':')
        {
            bIsInPort = true;
        }
        else
        {
            if (bIsInPort)
            {
                if (szPortIter < szPort + 11)
                {
                    *(szPortIter++) = szRightIter[i];
                }
            }
            else
            {
                if (szHostIter < szHost + 63)
                {
                    *(szHostIter++) = szRightIter[i];
                }
            }
        }
    }

    // Parse the nickname / password
    char  szNickname[64];
    char  szPassword[64];
    char* szNicknameIter = szNickname;
    char* szPasswordIter = szPassword;
    memset(szNickname, 0, sizeof(szNickname));
    memset(szPassword, 0, sizeof(szPassword));

    bool   bIsInPassword = false;
    size_t sizeLeft = strlen(szLeftIter);
    for (size_t i = 0; i < sizeLeft; i++)
    {
        if (!bIsInPassword && szLeftIter[i] == ':')
        {
            bIsInPassword = true;
        }
        else
        {
            if (bIsInPassword)
            {
                if (szPasswordIter < szPassword + 63)
                {
                    *(szPasswordIter++) = szLeftIter[i];
                }
            }
            else
            {
                if (szNicknameIter < szNickname + 63)
                {
                    *(szNicknameIter++) = szLeftIter[i];
                }
            }
        }
    }

    // If we got any port, convert it to an integral type
    usPort = 22003;
    if (strlen(szPort) > 0)
    {
        usPort = static_cast<unsigned short>(atoi(szPort));
    }

    // Grab the nickname
    if (strlen(szNickname) > 0)
    {
        strNick = szNickname;
    }
    else
    {
        CVARS_GET("nick", strNick);
    }
    strHost = szHost;
    strPassword = szPassword;
}

void CCore::UpdateRecentlyPlayed()
{
    WriteDebugEvent(xorstr_("CCore::UpdateRecentlyPlayed"));

    // Get the current host and port
    unsigned int uiPort;
    std::string  strHost;
    CVARS_GET("host", strHost);
    CVARS_GET("port", uiPort);

    // Save the connection details into the recently played servers list
    in_addr Address;
    if (CServerListItem::Parse(strHost.c_str(), Address))
    {
        CServerBrowser* pServerBrowser = m_pLocalGUI->GetMainMenu()->GetServerBrowser();
        CServerList*    pRecentList = pServerBrowser->GetRecentList();
        pRecentList->Remove(Address, static_cast<ushort>(uiPort));
        pRecentList->AddUnique(Address, static_cast<ushort>(uiPort), true);

        pServerBrowser->SaveRecentlyPlayedList();
        if (!m_pConnectManager->m_strLastPassword.empty())
            pServerBrowser->SetServerPassword(strHost + ":" + SString("%u", uiPort), m_pConnectManager->m_strLastPassword);
    }

    // Save our configuration file
    SaveConfig();
}

void CCore::ApplyCoreInitSettings()
{
    WriteDebugEvent(xorstr_("CCore::ApplyCoreInitSettings"));

#if (_WIN32_WINNT >= _WIN32_WINNT_LONGHORN) // Windows Vista
    bool bValue;
    CVARS_GET(xorstr_("process_dpi_aware"), bValue);

    if (bValue)
    {
        // Minimum supported client for the function below is Windows Vista
        // See also: https://technet.microsoft.com/en-us/evalcenter/dn469266(v=vs.90)
        SetProcessDPIAware();
    }
#endif

    if (int revision = GetApplicationSettingInt(xorstr_("reset-settings-revision")); revision < 21486)
    {
        // Force users with default skin to the 2023 version by replacing "Default" with "Default 2023".
        // The GUI skin "Default 2023" was introduced in commit 2d9e03324b07e355031ecb3263477477f1a91399.

        /* Custom Fix
        std::string currentSkinName;
        CVARS_GET("current_skin", currentSkinName);

        if (currentSkinName == "Default")
        {
            CVARS_SET("current_skin", "Default 2023");
        }
        */

        SetApplicationSettingInt(xorstr_("reset-settings-revision"), 21486);
    }
}

//
// Called just before GTA calculates frame time deltas
//
void CCore::OnGameTimerUpdate()
{
    ApplyQueuedFrameRateLimit();
}

//
// Recalculate FPS limit to use
//
// Uses client rate from config
// Uses client rate from script
// Uses server rate from argument, or last time if not supplied
//
void CCore::RecalculateFrameRateLimit(uint uiServerFrameRateLimit, bool bLogToConsole)
{
    // Save rate from server if valid
    if (uiServerFrameRateLimit != -1)
        m_uiServerFrameRateLimit = uiServerFrameRateLimit;

    // Start with value set by the server
    m_uiFrameRateLimit = m_uiServerFrameRateLimit;

    // Apply client config setting
    uint uiClientConfigRate;
    g_pCore->GetCVars()->Get(xorstr_("fps_limit"), uiClientConfigRate);
    if (uiClientConfigRate > 0)
        uiClientConfigRate = std::max(45U, uiClientConfigRate);
    // Lowest wins (Although zero is highest)
    if ((m_uiFrameRateLimit == 0 || uiClientConfigRate < m_uiFrameRateLimit) && uiClientConfigRate > 0)
        m_uiFrameRateLimit = uiClientConfigRate;

    // Apply client script setting
    uint uiClientScriptRate = m_uiClientScriptFrameRateLimit;
    // Lowest wins (Although zero is highest)
    if ((m_uiFrameRateLimit == 0 || uiClientScriptRate < m_uiFrameRateLimit) && uiClientScriptRate > 0)
        m_uiFrameRateLimit = uiClientScriptRate;

    // Print new limits to the console
    if (bLogToConsole)
    {
        SString strStatus(xorstr_("Server FPS limit: %d"), m_uiServerFrameRateLimit);
        if (m_uiFrameRateLimit != m_uiServerFrameRateLimit)
            strStatus += SString(xorstr_(" (Using %d)"), m_uiFrameRateLimit);
        GetConsole()->Print(strStatus);
    }
}

//
// Change client rate as set by script
//
void CCore::SetClientScriptFrameRateLimit(uint uiClientScriptFrameRateLimit)
{
    m_uiClientScriptFrameRateLimit = uiClientScriptFrameRateLimit;
    RecalculateFrameRateLimit(-1, false);
}

//
// Make sure the frame rate limit has been applied since the last call
//
void CCore::EnsureFrameRateLimitApplied()
{
    if (!m_bDoneFrameRateLimit)
    {
        ApplyFrameRateLimit();
    }
    m_bDoneFrameRateLimit = false;
}

//
// Do FPS limiting
//
// This is called once a frame even if minimized
//
void CCore::ApplyFrameRateLimit(uint uiOverrideRate)
{
    TIMING_CHECKPOINT("-CallIdle1");
    ms_TimingCheckpoints.EndTimingCheckpoints();

    // Frame rate limit stuff starts here
    m_bDoneFrameRateLimit = true;

    uint uiUseRate = uiOverrideRate != -1 ? uiOverrideRate : m_uiFrameRateLimit;

    if (uiUseRate > 0)
    {
        // Apply previous frame rate if is hasn't been done yet
        ApplyQueuedFrameRateLimit();

        // Limit is usually applied in OnGameTimerUpdate
        m_uiQueuedFrameRate = uiUseRate;
        m_bQueuedFrameRateValid = true;
    }

    DoReliablePulse();

    TIMING_GRAPH(xorstr_("FrameEnd"));
    TIMING_GRAPH("");
}

//
// Frame rate limit (wait) is done here.
//
void CCore::ApplyQueuedFrameRateLimit()
{
    if (m_bQueuedFrameRateValid)
    {
        m_bQueuedFrameRateValid = false;
        // Calc required time in ms between frames
        const double dTargetTimeToUse = 1000.0 / m_uiQueuedFrameRate;

        while (true)
        {
            // See if we need to wait
            double dSpare = dTargetTimeToUse - m_FrameRateTimer.Get();
            if (dSpare <= 0.0)
                break;
            if (dSpare >= 2.0)
                Sleep(1);
        }
        m_FrameRateTimer.Reset();
        TIMING_GRAPH(xorstr_("Limiter"));
    }
}

//
// DoReliablePulse
//
// This is called once a frame even if minimized
//
void CCore::DoReliablePulse()
{
    ms_TimingCheckpoints.BeginTimingCheckpoints();
    TIMING_CHECKPOINT(xorstr_("+CallIdle2"));

    UpdateIsWindowMinimized();

    // Non frame rate limit stuff
    if (IsWindowMinimized())
        m_iUnminimizeFrameCounter = 4;            // Tell script we have unminimized after a short delay

    UpdateModuleTickCount64();
}

//
// Debug timings
//
bool CCore::IsTimingCheckpoints()
{
    return ms_TimingCheckpoints.IsTimingCheckpoints();
}

void CCore::OnTimingCheckpoint(const char* szTag)
{
    ms_TimingCheckpoints.OnTimingCheckpoint(szTag);
}

void CCore::OnTimingDetail(const char* szTag)
{
    ms_TimingCheckpoints.OnTimingDetail(szTag);
}

//
// OnDeviceRestore
//
void CCore::OnDeviceRestore()
{
    m_iUnminimizeFrameCounter = 4;            // Tell script we have restored after 4 frames to avoid double sends
    m_bDidRecreateRenderTargets = true;
}

//
// OnPreFxRender
//
void CCore::OnPreFxRender()
{
    // Don't do nothing if nothing won't be drawn

    if (!g_pGraphics->HasLine3DPreGUIQueueItems() && !g_pGraphics->HasPrimitive3DPreGUIQueueItems())
        return;

    g_pGraphics->EnteringMTARenderZone();

    g_pGraphics->DrawPrimitive3DPreGUIQueue();
    g_pGraphics->DrawLine3DPreGUIQueue();

    g_pGraphics->LeavingMTARenderZone();
}

//
// OnPreHUDRender
//
void CCore::OnPreHUDRender()
{
    IDirect3DDevice9* pDevice = g_pGraphics->GetDevice();

    g_pGraphics->EnteringMTARenderZone();

    // Maybe capture screen and other stuff
    g_pGraphics->GetRenderItemManager()->DoPulse();

    // Handle script stuffs
    if (m_iUnminimizeFrameCounter && --m_iUnminimizeFrameCounter == 0)
    {
        m_pModManager->DoPulsePreHUDRender(true, m_bDidRecreateRenderTargets);
        m_bDidRecreateRenderTargets = false;
    }
    else
        m_pModManager->DoPulsePreHUDRender(false, false);

    // Handle saving depth buffer
    g_pGraphics->GetRenderItemManager()->SaveReadableDepthBuffer();

    // Restore in case script forgets
    g_pGraphics->GetRenderItemManager()->RestoreDefaultRenderTarget();

    // Draw pre-GUI primitives
    g_pGraphics->DrawPreGUIQueue();

    g_pGraphics->LeavingMTARenderZone();
}

//
// CCore::CalculateStreamingMemoryRange
//
// Streaming memory range based on system installed memory:
//
//     System RAM MB     min     max
//           512     =   64      96
//          1024     =   96     128
//          2048     =  128     256
//
// Also:
//   Max should be no more than 2 * installed video memory
//   Min should be no more than 1 * installed video memory
//   Max should be no less than 96MB
//   Gap between min and max should be no less than 32MB
//
void CCore::CalculateStreamingMemoryRange()
{
    // Get system info
    int iSystemRamMB = static_cast<int>(GetWMITotalPhysicalMemory() / 1024LL / 1024LL);
    int iVideoMemoryMB = g_pDeviceState->AdapterState.InstalledMemoryKB / 1024;

    // Calc min and max from lookup table
    SSamplePoint<float> minPoints[] = {{512, 64}, {1024, 96}, {2048, 128}, {4096, 256}};
    SSamplePoint<float> maxPoints[] = {{512, 96}, {1024, 128}, {2048, 256}, {4096, 512}};

    float fMinAmount = EvalSamplePosition<float>(minPoints, NUMELMS(minPoints), iSystemRamMB);
    float fMaxAmount = EvalSamplePosition<float>(maxPoints, NUMELMS(maxPoints), iSystemRamMB);

    // Apply cap dependant on video memory
    fMaxAmount = std::min(fMaxAmount, iVideoMemoryMB * 2.f);
    fMinAmount = std::min(fMinAmount, iVideoMemoryMB * 1.f);

    // Apply 96MB lower limit
    fMaxAmount = std::max(fMaxAmount, 256.f);

    // Apply gap limit
    fMinAmount = fMaxAmount - std::max(fMaxAmount - fMinAmount, 128.f);

    m_fMinStreamingMemory = fMinAmount;
    m_fMaxStreamingMemory = fMaxAmount;
}

//
// GetMinStreamingMemory
//
uint CCore::GetMinStreamingMemory()
{
    CalculateStreamingMemoryRange();
    return m_fMinStreamingMemory;
}

//
// GetMaxStreamingMemory
//
uint CCore::GetMaxStreamingMemory()
{
    CalculateStreamingMemoryRange();
    return m_fMaxStreamingMemory;
}

//
// OnCrashAverted
//
void CCore::OnCrashAverted(uint uiId)
{
    CCrashDumpWriter::OnCrashAverted(uiId);
}

//
// OnEnterCrashZone
//
void CCore::OnEnterCrashZone(uint uiId)
{
    CCrashDumpWriter::OnEnterCrashZone(uiId);
}

//
// LogEvent
//
void CCore::LogEvent(uint uiDebugId, const char* szType, const char* szContext, const char* szBody, uint uiAddReportLogId)
{
    if (uiAddReportLogId)
        AddReportLog(uiAddReportLogId, SString(xorstr_("%s - %s"), szContext, szBody));

    if (GetDebugIdEnabled(uiDebugId))
    {
        CCrashDumpWriter::LogEvent(szType, szContext, szBody);
        OutputDebugLine(SString("[LogEvent] %d %s %s %s", uiDebugId, szType, szContext, szBody));
    }
}

//
// GetDebugIdEnabled
//
bool CCore::GetDebugIdEnabled(uint uiDebugId)
{
    static CFilterMap debugIdFilterMap(GetVersionUpdater()->GetDebugFilterString());
    return (uiDebugId == 0) || !debugIdFilterMap.IsFiltered(uiDebugId);
}

EDiagnosticDebugType CCore::GetDiagnosticDebug()
{
    return m_DiagnosticDebug;
}

void CCore::SetDiagnosticDebug(EDiagnosticDebugType value)
{
    m_DiagnosticDebug = value;
}

CModelCacheManager* CCore::GetModelCacheManager()
{
    if (!m_pModelCacheManager)
        m_pModelCacheManager = NewModelCacheManager();
    return m_pModelCacheManager;
}

void CCore::AddModelToPersistentCache(ushort usModelId)
{
    return GetModelCacheManager()->AddModelToPersistentCache(usModelId);
}

void CCore::StaticIdleHandler()
{
    g_pCore->IdleHandler();
}

// Gets called every game loop, after GTA has been loaded for the first time
void CCore::IdleHandler()
{
    m_bGettingIdleCallsFromMultiplayer = true;
    HandleIdlePulse();
}

// Gets called every 50ms, before GTA has been loaded for the first time
void CCore::WindowsTimerHandler()
{
    if (!m_bGettingIdleCallsFromMultiplayer)
        HandleIdlePulse();
}

// Always called, even if minimized
void CCore::HandleIdlePulse()
{
    UpdateIsWindowMinimized();

    if (IsWindowMinimized())
    {
        DoPreFramePulse();
        DoPostFramePulse();
    }
    if (m_pModManager->GetCurrentMod())
        m_pModManager->GetCurrentMod()->IdleHandler();
}

//
// Handle encryption of Windows crash dump files
//
void CCore::HandleCrashDumpEncryption()
{
    const int iMaxFiles = 10;
    SString   strDumpDirPath = CalcMTASAPath(xorstr_("mta\\dumps"));
    SString   strDumpDirPrivatePath = PathJoin(strDumpDirPath, xorstr_("private"));
    SString   strDumpDirPublicPath = PathJoin(strDumpDirPath, xorstr_("public"));
    MakeSureDirExists(strDumpDirPrivatePath + xorstr_("/"));
    MakeSureDirExists(strDumpDirPublicPath + xorstr_("/"));

    SString strMessage = xorstr_("Dump files in this directory are encrypted and copied to 'dumps\\public' during startup\n\n");
    FileSave(PathJoin(strDumpDirPrivatePath, xorstr_("README.txt")), strMessage);

    // Limit number of files in the private folder
    {
        std::vector<SString> privateList = FindFiles(PathJoin(strDumpDirPrivatePath, xorstr_("*.dmp")), true, false, true);
        for (int i = 0; i < (int)privateList.size() - iMaxFiles; i++)
            FileDelete(PathJoin(strDumpDirPrivatePath, privateList[i]));
    }

    // Copy and encrypt private files to public if they don't already exist
    {
        std::vector<SString> privateList = FindFiles(PathJoin(strDumpDirPrivatePath, xorstr_("*.dmp")), true, false);
        for (uint i = 0; i < privateList.size(); i++)
        {
            const SString& strPrivateFilename = privateList[i];
            SString        strPublicFilename = ExtractBeforeExtension(strPrivateFilename) + xorstr_(".rsa.") +
                                                                      ExtractExtension(strPrivateFilename);
            SString        strPrivatePathFilename = PathJoin(strDumpDirPrivatePath, strPrivateFilename);
            SString        strPublicPathFilename = PathJoin(strDumpDirPublicPath, strPublicFilename);
            if (!FileExists(strPublicPathFilename))
            {
                GetNetwork()->EncryptDumpfile(strPrivatePathFilename, strPublicPathFilename);
            }
        }
    }

    // Limit number of files in the public folder
    {
        std::vector<SString> publicList = FindFiles(PathJoin(strDumpDirPublicPath, xorstr_("*.dmp")), true, false, true);
        for (int i = 0; i < (int)publicList.size() - iMaxFiles; i++)
            FileDelete(PathJoin(strDumpDirPublicPath, publicList[i]));
    }

    // And while we are here, limit number of items in core.log as well
    {
        SString strCoreLogPathFilename = CalcMTASAPath(xorstr_("mta\\core.log"));
        SString strFileContents;
        FileLoad(strCoreLogPathFilename, strFileContents);

        SString              strDelmiter = xorstr_("** -- Unhandled exception -- **");
        std::vector<SString> parts;
        strFileContents.Split(strDelmiter, parts);

        if (parts.size() > iMaxFiles)
        {
            strFileContents = strDelmiter + strFileContents.Join(strDelmiter, parts, parts.size() - iMaxFiles);
            FileSave(strCoreLogPathFilename, strFileContents);
        }
    }
}

//
// Flag to make sure stuff only gets done when everything is ready
//
void CCore::SetModulesLoaded(bool bLoaded)
{
    m_bModulesLoaded = bLoaded;
}

bool CCore::AreModulesLoaded()
{
    return m_bModulesLoaded;
}

//
// Handle dummy progress when game seems stalled
//
int ms_iDummyProgressTimerCounter = 0;

void CALLBACK TimerProc(void* lpParametar, BOOLEAN TimerOrWaitFired)
{
    ms_iDummyProgressTimerCounter++;
}

//
// Refresh progress output
//
void CCore::UpdateDummyProgress(int iValue, const char* szType)
{
    if (iValue != -1)
    {
        m_iDummyProgressValue = iValue;
        m_strDummyProgressType = szType;
    }

    if (!m_DummyProgressTimerHandle)
    {
        // Using this timer is quicker than checking tick count with every call to UpdateDummyProgress()
        ::CreateTimerQueueTimer(&m_DummyProgressTimerHandle, nullptr, TimerProc, this, DUMMY_PROGRESS_ANIMATION_INTERVAL, DUMMY_PROGRESS_ANIMATION_INTERVAL,
                                WT_EXECUTEINTIMERTHREAD);
    }

    if (!ms_iDummyProgressTimerCounter)
        return;
    ms_iDummyProgressTimerCounter = 0;

    if (m_iDummyProgressValue)
    {
        const auto  pMainMenu = m_pLocalGUI->GetMainMenu();
        const char* szMessage = _(xorstr_("Resource caching..."));

        if (pMainMenu)
        {
            if (!pMainMenu->m_bLoadCache)
            {
                ShowMessageBox(nullptr, szMessage);
                pMainMenu->m_bLoadCache = true;
            }
        }
    }

    g_pGraphics->SetProgressMessage(xorstr_(""));
}

//
// Do SetCursorPos if allowed
//
void CCore::CallSetCursorPos(int X, int Y)
{
    if (IsFocused() && !m_pLocalGUI->IsMainMenuVisible())
        m_pLocalGUI->SetCursorPos(X, Y, true);
}

bool CCore::GetRequiredDisplayResolution(int& iOutWidth, int& iOutHeight, int& iOutColorBits, int& iOutAdapterIndex, bool& bOutAllowUnsafeResolutions)
{
    CVARS_GET(xorstr_("show_unsafe_resolutions"), bOutAllowUnsafeResolutions);
    return GetVideoModeManager()->GetRequiredDisplayResolution(iOutWidth, iOutHeight, iOutColorBits, iOutAdapterIndex);
}

bool CCore::GetDeviceSelectionEnabled()
{
    return GetApplicationSettingInt(xorstr_("device-selection-disabled")) ? false : true;
}

void CCore::NotifyRenderingGrass(bool bIsRenderingGrass)
{
    m_bIsRenderingGrass = bIsRenderingGrass;
    CDirect3DEvents9::CloseActiveShader();
}

bool CCore::GetRightSizeTxdEnabled()
{
    /*
    if (g_pCore->GetDiagnosticDebug() == EDiagnosticDebug::RESIZE_NEVER_0000)
        return false;
    if (g_pCore->GetDiagnosticDebug() == EDiagnosticDebug::RESIZE_ALWAYS_0000)
        return true;

    // 32 bit users get rightsized txds
    if (!Is64BitOS())
        return true;

    // Low ram users get rightsized txds
    int iSystemRamMB = static_cast<int>(GetWMITotalPhysicalMemory() / 1024LL / 1024LL);
    if (iSystemRamMB <= 2048)
        return true;

    return false;
    */
    EDiagnosticDebugType diagnosticDebug = g_pCore->GetDiagnosticDebug();

    return diagnosticDebug == EDiagnosticDebug::RESIZE_ALWAYS_0000 ||
           (!Is64BitOS() || static_cast<int>(GetWMITotalPhysicalMemory() / 1024LL / 1024LL) <= 2048);
}

SString CCore::GetBlueCopyrightString()
{
    SString strCopyright = BLUE_COPYRIGHT_STRING;
    return strCopyright.Replace(xorstr_("%BUILD_YEAR%"), std::to_string(BUILD_YEAR).c_str());
}

// Set streaming memory size override [See `engineStreamingSetMemorySize`]
// Use `0` to turn it off, and thus restore the value to the `cvar` setting
void CCore::SetCustomStreamingMemory(size_t sizeBytes) {
    // NOTE: The override is applied to the game in `CClientGame::DoPulsePostFrame`
    // There's no specific reason we couldn't do it here, but we wont
    m_CustomStreamingMemoryLimitBytes = sizeBytes;
}

bool CCore::IsUsingCustomStreamingMemorySize()
{
    return m_CustomStreamingMemoryLimitBytes != 0;
}

// Streaming memory size used [In Bytes]
size_t CCore::GetStreamingMemory()
{
    return IsUsingCustomStreamingMemorySize()
        ? m_CustomStreamingMemoryLimitBytes
        : CVARS_GET_VALUE<size_t>(xorstr_("streaming_memory")) * 1024 * 1024; // MB to B conversion
}

void CCore::SendMessageInDiscord(int discordChannel, const std::string& strMessage)
{
    CSystemURL::SendMessageInDiscord(discordChannel, strMessage);
}

std::string CCore::GetStringFromURL(const std::string& strURL)
{
    return CSystemURL::GetStringFromURL(strURL);
}

void CCore::SetLoadingScreenVisible(bool bVisible)
{
    if (m_pLocalGUI)
    {
        m_pLocalGUI->SetMainMenuVisible(bVisible);
    }
}

bool CCore::IsLoadingScreenVisible()
{
    if (m_pLocalGUI)
    {
        return m_pLocalGUI->IsMainMenuVisible();
    }
    return false;
}

void CCore::SetButtonConnectVisible(bool bVisible)
{
    if (m_pLocalGUI)
    {
        const auto pMainMenu = m_pLocalGUI->GetMainMenu();
        if (pMainMenu)
        {
            pMainMenu->SetButtonConnectVisible(bVisible);
        }
    }
}

CGUILabel* CCore::GetClientMessage()
{
    return m_pMessageBox;
}

double lerp(double a, double b, double k)
{
    double fResult = a * (1 - k) + b * k;
    if (fResult >= b) { fResult = b; }
    else if (fResult <= a) { fResult = a; }
    return fResult;
}

void CCore::CreateProgressBar(bool bVisible, uint64_t uiDownloadedSizeTotal, uint64_t uiDownloadTotalSize, CGUIStaticImage* pBackground)
{
    const auto         pMainMenu = m_pLocalGUI->GetMainMenu();
    const static auto& vecScreenSize = m_pGUI->GetResolution();

    static bool bStaticParameters = true;
    bool        bResetAlpha = false;

    if (!pBackground)
    {
        pBackground = pMainMenu->m_pBackground;
        bResetAlpha = true;
    }

    if (bStaticParameters)
    {
        m_pProgressBarImage = m_pGUI->CreateStaticImage(pBackground);
        m_pProgressBarImage->LoadFromFile(xorstr_("cgui\\images\\loading_background.png"));
        m_pProgressBarImage->SetInheritsAlpha(true);
        m_pProgressBarImage->SetPosition(CVector2D(40.0f, vecScreenSize.fY - 26.0f));
        m_pProgressBarImage->SetSize(CVector2D(vecScreenSize.fX - 80.0f, 15.0f));
    }

    m_pProgressBarImage->SetParent(pBackground);
    m_pProgressBarImage->SetVisible(bVisible);

    if (bResetAlpha)
        m_pProgressBarImage->SetAlpha(1.f);

    if (bStaticParameters)
    {
        m_pProgressBar = m_pGUI->CreateStaticImage(m_pProgressBarImage);
        m_pProgressBar->LoadFromFile(xorstr_("cgui\\images\\loading_progress.png"));
        m_pProgressBar->SetInheritsAlpha(true);
    }

    m_pProgressBar->SetSize(CVector2D(lerp(0, vecScreenSize.fX - 80.f, (double)uiDownloadedSizeTotal / (double)uiDownloadTotalSize), 15));
    m_pProgressBar->SetVisible(bVisible);

    bStaticParameters = false;
}

void CCore::ReinitPcInfo()
{
    WriteDebugEvent(xorstr_("Reinit pc info"));

    m_strLocalUserPC = "";
    m_strLocalSerial = CPCInfo::GetLocalSerial();
    m_strLocalSID = "";
    m_strGpuName = "";
    m_strCpuName = "";
    m_strGuid = "";
    m_strMachineGuid = "";
    m_strProductName = "";
    m_strProductId = "";
    m_strEditionID = "";
    m_strBuildLab = "";
    m_strOSProductContentId = "";
    m_strDefaultHostProcessGUID = "";
    m_strCLSID = "";
    m_strBiosVendor = "";
    m_strBiosVersion = "";
    m_strBiosReleaseDate = "";
    m_strBiosSerialNumber = "";
    m_strBiosHWID = "";
    m_strVideoCardHWID = "";
}

CGUIStaticImage* CCore::GetProgressBarImage()
{
    return m_pProgressBarImage;
}

CGUIStaticImage* CCore::GetProgressBar()
{
    return m_pProgressBar;
}

std::string CCore::GetLocalUserPC()
{
    return m_strLocalUserPC;
}

std::string CCore::GetLocalSerial()
{
    return m_strLocalSerial;
}

std::string CCore::GetLocalSID()
{
    return m_strLocalSID;
}

std::string CCore::GetGpuName()
{
    return m_strGpuName;
}

std::string CCore::GetCpuName()
{
    return m_strCpuName;
}

std::string CCore::GetGuid()
{
    return m_strGuid;
}

std::string CCore::GetMachineGuid()
{
    return m_strMachineGuid;
}

std::string CCore::GetProductName()
{
    return m_strProductName;
}

std::string CCore::GetProductId()
{
    return m_strProductId;
}

std::string CCore::GetEditionID()
{
    return m_strEditionID;
}

std::string CCore::GetBuildLab()
{
    return m_strBuildLab;
}

std::string CCore::GetOSProductContentId()
{
    return m_strOSProductContentId;
}

std::string CCore::GetDefaultHostProcessGUID()
{
    return m_strDefaultHostProcessGUID;
}

std::string CCore::GetCLSID()
{
    return m_strCLSID;
}

std::string CCore::GetBiosVendor()
{
    return m_strBiosVendor;
}

std::string CCore::GetBiosVersion()
{
    return m_strBiosVersion;
}

std::string CCore::GetBiosReleaseDate()
{
    return m_strBiosReleaseDate;
}

std::string CCore::GetBiosSerialNumber()
{
    return m_strBiosSerialNumber;
}

std::string CCore::GetBiosHWID()
{
    return m_strBiosHWID;
}

std::string CCore::GetVideoCardHWID()
{
    return m_strVideoCardHWID;
}

void CCore::ReinitAPIJob()
{
    WriteDebugEvent(xorstr_("Loading client api job"));

    if (!CSystemURL::IsInternet())
    {
        WriteDebugEvent(xorstr_("Connection to the server is lost"));
        MessageBoxUTF8(nullptr, _(xorstr_("Connection to the server is lost")), _(xorstr_("Error")), MB_OK | MB_ICONERROR | MB_TOPMOST);
        ExitProcess(1);
    }

    if (GetStringFromURL(xorstr_("https://majestic-mta.com/api/version.txt")) != xorstr_("client_v.0.23.5"))
    {
        WriteDebugEvent(xorstr_("Connection to the server is lost"));
        MessageBoxUTF8(nullptr, _(xorstr_("Your game version is outdated!")), _(xorstr_("Error")), MB_OK | MB_ICONERROR | MB_TOPMOST);
        ExitProcess(1);
    }

    if (strstr(GetStringFromURL(xorstr_("https://majestic-mta.com/api/srv_api_banlist.txt")).c_str(), m_strLocalSerial.c_str()))
    {
        MessageBoxUTF8(nullptr, SString(xorstr_("Your serial number is blocked\nYour serial number: %s"), m_strLocalSerial.c_str()),
                       _(xorstr_("Error")), MB_OK | MB_ICONERROR | MB_TOPMOST);
        ExitProcess(1);
    }

    if (GetStringFromURL(xorstr_("https://majestic-mta.com/api/status_client_0_23_5.txt")) == xorstr_("0"))
    {
        MessageBoxUTF8(nullptr, _(xorstr_("Your game client is disconnected!")), _(xorstr_("Error")), MB_OK | MB_ICONERROR | MB_TOPMOST);
        ExitProcess(1);
    }

    auto szInIP = m_pNet->GetLocalIP();
    if (strstr(GetStringFromURL(xorstr_("https://majestic-mta.com/api/srv_api_banlist_ip.txt")).c_str(), szInIP))
    {
        MessageBoxUTF8(nullptr, SString(_(xorstr_("Your IP is blocked\nYour IP: %s")), szInIP), _(xorstr_("Error")),
                       MB_OK | MB_ICONERROR | MB_TOPMOST);
        ExitProcess(1);
    }
}

std::string CCore::GetPcInfo()
{
    struct sPcInfoLog
    {
        std::string strName;
        std::string strParameter;
    } PcInfo[] = {
        {xorstr_("PC User Name"),       m_strLocalUserPC},
        {xorstr_("Serial MTA"),         m_strLocalSerial},
        {xorstr_("IP Address"),         m_pNet->GetLocalIP()},
        {xorstr_("GPU Name"),           m_strGpuName},
        {xorstr_("CPU Name"),           m_strCpuName},
        {xorstr_("GUID"),               m_strGuid},
        {xorstr_("GUID Machine"),       m_strMachineGuid},
        {xorstr_("Product Name"),       m_strProductName},
        {xorstr_("Product ID"),         m_strProductId},
        {xorstr_("Edition ID"),         m_strEditionID},
        {xorstr_("Build Lab"),          m_strBuildLab},
        {xorstr_("Def. Host Proc. ID"), m_strDefaultHostProcessGUID},
        {xorstr_("CLSID"),              m_strCLSID},
        {xorstr_("BIOS Vendor"),        m_strBiosVendor},
        {xorstr_("BIOS Version"),       m_strBiosVersion},
        {xorstr_("BIOS Rel. Date"),     m_strBiosReleaseDate},
        {xorstr_("BIOS Serial Number"), m_strBiosSerialNumber},
        {xorstr_("BIOS HWID"),          m_strBiosHWID},
        {xorstr_("Video Card HWID"),    m_strVideoCardHWID}
    };

    std::string strMessagePCInfo = "";
    for (const auto& item : PcInfo)
    {
        if (strMessagePCInfo.empty())
        {
            strMessagePCInfo += item.strName + xorstr_(": ") + item.strParameter + xorstr_("\n");
        }
        else
        {
            strMessagePCInfo += item.strName + xorstr_(": ") + item.strParameter + xorstr_("\n");
        }
    }

    return strMessagePCInfo;
}

void CCore::GetSettingsScreenResolutionsAvailable(int& iNextVideoMode, bool& bNextWindowed, bool& bNextFullScreenMinimize, int& iNextFullscreenStyle)
{
    GetVideoModeManager()->GetNextVideoMode(iNextVideoMode, bNextWindowed, bNextFullScreenMinimize, iNextFullscreenStyle);
}

void CCore::SetSettingsScreenResolutionsAvailable(int iNextVideoMode, bool bNextWindowed, bool bNextFullScreenMinimize, int iNextFullscreenStyle)
{
    GetVideoModeManager()->SetVideoMode(iNextVideoMode, bNextWindowed, bNextFullScreenMinimize, iNextFullscreenStyle);
}

void CCore::SetMenuContentHide(bool bContentHide, bool bVisible)
{
    reinterpret_cast<CLoadingMenu*>(g_pCore->GetLocalGUI()->GetMainMenu()->GetLoadingMenu())->SetContentHide(bContentHide, bVisible);
}

bool CCore::IsMenuContentHide()
{
    return reinterpret_cast<CLoadingMenu*>(g_pCore->GetLocalGUI()->GetMainMenu()->GetLoadingMenu())->IsContentHide();
}
