/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto v1.0
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/CMainMenu.cpp
 *  PURPOSE:     2D Main menu graphical user interface
 *
 *  Multi Theft Auto is available from http://www.multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"
#include <game/CGame.h>
#include "CLanguageSelector.h"
#include "CLoadingMenu.h"
#include <ib/ib.h>
#include <ib/ibLabel.h>

#define NATIVE_RES_X    3840.0f
#define NATIVE_RES_Y    2160.0f

#define NATIVE_BG_X     3840.0f
#define NATIVE_BG_Y     2160.0f

#define NATIVE_LOGO_X     1058.0f
#define NATIVE_LOGO_Y     540.0f

#define CORE_MTA_MENUITEMS_START_X  0.168

#define CORE_MTA_BG_MAX_ALPHA       1.00f   //ACHTUNG: Set to 1 for now due to GTA main menu showing through (no delay inserted between Entering game... and loading screen)
#define CORE_MTA_BG_INGAME_ALPHA    0.90f
#define CORE_MTA_FADER              0.05f // 1/20
#define CORE_MTA_FADER_CREDITS      0.01f

#define CORE_MTA_HOVER_SCALE        1.0f
#define CORE_MTA_NORMAL_SCALE       0.6f
#define CORE_MTA_HOVER_ALPHA        1.0f
#define CORE_MTA_NORMAL_ALPHA       0.6f

#define CORE_MTA_HIDDEN_ALPHA       0.0f
#define CORE_MTA_DISABLED_ALPHA     0.4f
#define CORE_MTA_ENABLED_ALPHA      1.0f

#define CORE_MTA_ANIMATION_TIME     200
#define CORE_MTA_MOVE_ANIM_TIME     600

#define CORE_MTA_STATIC_BG          xorstr_("cgui\\images\\background.png")
#define CORE_MTA_LOGO               xorstr_("cgui\\images\\background_logo.png")
#define CORE_MTA_FILLER             xorstr_("cgui\\images\\mta_filler.png")
#define CORE_MTA_VERSION            xorstr_("cgui\\images\\version.png")

static int          WaitForMenu = 0;
static const SColor headlineColors[] = {SColorRGBA(233, 234, 106, 255), SColorRGBA(233 / 6 * 4, 234 / 6 * 4, 106 / 6 * 4, 255),
                                        SColorRGBA(233 / 7 * 3, 234 / 7 * 3, 106 / 7 * 3, 255)};

// Improve alignment with magical mystery values!
static const int       BODGE_FACTOR_1 = -5;
static const int       BODGE_FACTOR_2 = 5;
static const int       BODGE_FACTOR_3 = -5;
static const int       BODGE_FACTOR_4 = 5;
static const CVector2D BODGE_FACTOR_5(0, -50);
static const CVector2D BODGE_FACTOR_6(0, 100);

CGUIStaticImage* m_pLoadingImage = nullptr;
time_t           m_tLoadingImage = 0;
bool             m_bLoadingImage = false;
float            m_fLoadingImage = 1.f;
//CGUILabel*       m_pLoadingLabel = nullptr;

// CGUIStaticImage* m_pLoadinProgress = nullptr;
ibLabelTest* m_pLoadingLabel = nullptr;
float        g_fProgress = 0.f;
bool         g_bStopUpdateProgress = false;

CMainMenu::CMainMenu(CGUI* pManager)
{
    WriteDebugEvent(xorstr_("Load main menu"));

    ulPreviousTick = GetTickCount32();
    m_pHoveredItem = NULL;
    m_iMoveStartPos = 0;

    // Initialize
    m_pManager = pManager;
    m_bIsVisible = false;
    m_bIsFullyVisible = false;
    m_bIsIngame = true;
    //    m_bIsInSubWindow = false;
    m_bStarted = false;
    m_fFader = 0;
    m_ucFade = FADE_INVISIBLE;
    m_bCursorAlphaReset = false;

    // Adjust window size to resolution
    const auto& ScreenSize = m_pManager->GetResolution();
    m_ScreenSize = ScreenSize;

    int iBackgroundX = 0;
    int iBackgroundY = 0;
    int iBackgroundSizeX = ScreenSize.fX;
    int iBackgroundSizeY;

    // First let's work out our x and y offsets
    if (ScreenSize.fX > ScreenSize.fY)            // If the monitor is a normal landscape one
    {
        float iRatioSizeY = ScreenSize.fY / NATIVE_RES_Y;
        m_iMenuSizeX = NATIVE_RES_X * iRatioSizeY;
        m_iMenuSizeY = ScreenSize.fY;
        m_iXOff = (ScreenSize.fX - m_iMenuSizeX) * 0.5f;
        m_iYOff = 0;

        const float iRatioSizeX = ScreenSize.fX / NATIVE_RES_X;
        iBackgroundSizeX = ScreenSize.fX;
        iBackgroundSizeY = NATIVE_BG_Y * iRatioSizeX;
    }
    else            // Otherwise our monitor is in a portrait resolution, so we cant fill the background by y
    {
        const float iRatioSizeX = ScreenSize.fX / NATIVE_RES_X;
        m_iMenuSizeY = NATIVE_RES_Y * iRatioSizeX;
        m_iMenuSizeX = ScreenSize.fX;
        m_iXOff = 0;
        m_iYOff = (ScreenSize.fY - m_iMenuSizeY) * 0.5f;

        iBackgroundY = m_iYOff;
        iBackgroundSizeX = m_iMenuSizeX;
        iBackgroundSizeY = NATIVE_BG_Y * iRatioSizeX;
    }
    m_pCanvas = pManager->CreateScrollPane();
    m_pCanvas->SetProperty(xorstr_("ContentPaneAutoSized"), xorstr_("False"));
    m_pCanvas->SetPosition(CVector2D(m_iXOff, m_iYOff), false);
    m_pCanvas->SetSize(CVector2D(m_iMenuSizeX, m_iMenuSizeY), false);
    m_pCanvas->SetZOrderingEnabled(false);
    m_pCanvas->SetAlwaysOnTop(true);
    m_pCanvas->MoveToBack();
    m_pCanvas->SetVisible(false);

    m_pLoadingMenu = new CLoadingMenu(this);

    m_pLoadingImage = pManager->CreateStaticImage();
    m_pLoadingImage->LoadFromFile(xorstr_("cgui\\images\\loading.png"));
    m_pLoadingImage->SetSize(CVector2D(ScreenSize.fX, ScreenSize.fY));
    m_pLoadingImage->SetZOrderingEnabled(false);
    m_pLoadingImage->SetAlwaysOnTop(true);
    m_pLoadingImage->SetAlpha(1.0f);

    m_tLoadingImage = time(nullptr);
    m_bLoadingImage = true;
    m_fLoadingImage = 1.0f;

    if (m_pLoadingImage)
    {
        //const std::string& strVersion = g_pCore->GetStringFromURL(xorstr_("https://majestic-mta.com/api/version_client_from_menu.info"));
        //ibCreateLabel(20, 20, 150, 37, strVersion, m_pLoadingImage, xorstr_("regular_14"));

        if (m_bLoadingImage)
        {
            SString strLoadGame(std::string(xorstr_("Loading game:")) + xorstr_(" 1%..."));
            m_pLoadingLabel = ibCreateLabel(39, ScreenSize.fY - 60, ScreenSize.fX - 346, 37, strLoadGame, m_pLoadingImage,
                                            xorstr_("regular_17"))->ibColor(75, 75, 75);
        }

        // ibCreateLabel(25, ScreenSize.fY - 50, ScreenSize.fX - 346, 37, xorstr_("Loading game..."), m_pLoadingImage, xorstr_("regular_17"));
    }

    /* // Test 'Scroll Pane'
    auto scrollpane = m_pManager->CreateScrollPane(m_pBackground);
    scrollpane->SetPosition(CVector2D(90, 90));
    scrollpane->SetSize(CVector2D(ScreenSize.fX - 346 + 30, 150));
    // scrollpane->SetHorizontalScrollBar(false);
    scrollpane->SetVerticalScrollBar(true);

    ibCreateLabel(25, ScreenSize.fY - 50, ScreenSize.fX - 346, 37, xorstr_("Loading game..."), scrollpane, xorstr_("regular_35"));
    ibCreateLabel(25, ScreenSize.fY - 50 + 50, ScreenSize.fX - 346, 37, xorstr_("Loading game..."), scrollpane, xorstr_("regular_35"));
    ibCreateLabel(25, ScreenSize.fY - 50 + 150, ScreenSize.fX - 346, 37, xorstr_("Loading game..."), scrollpane, xorstr_("regular_35"));
    */

    // Submenus
    m_ServerBrowser.SetVisible(false);
    m_ServerInfo.Hide();
    m_Settings.SetVisible(false);
    // m_pLanguageSelector = new CLanguageSelector(m_pCanvas);

    // We're not ingame
    SetIsIngame(false);

    // Store the pointer to the graphics subsystem
    /*m_pGraphics = CGraphics::GetSingletonPtr();*/

    //// Load the server lists
    //const auto pConfig = CCore::GetSingletonPtr()->GetConfig();
    //m_ServerBrowser.LoadServerList(pConfig->FindSubNode(xorstr_(CONFIG_NODE_SERVER_FAV)),
    //                               xorstr_(CONFIG_FAVOURITE_LIST_TAG), m_ServerBrowser.GetFavouritesList());
    //m_ServerBrowser.LoadServerList(pConfig->FindSubNode(xorstr_(CONFIG_NODE_SERVER_REC)),
    //                               xorstr_(CONFIG_RECENT_LIST_TAG), m_ServerBrowser.GetRecentList());
    //m_ServerBrowser.LoadServerList(pConfig->FindSubNode(xorstr_(CONFIG_NODE_SERVER_HISTORY)),
    //                               xorstr_(CONFIG_HISTORY_LIST_TAG), m_ServerBrowser.GetHistoryList());

    //// Remove unused node
    //if (const auto pOldNode = pConfig->FindSubNode(xorstr_(CONFIG_NODE_SERVER_INT)))
    //    pConfig->DeleteSubNode(pOldNode);

    // Loader - done
    WatchDogCompletedSection(xorstr_("L3"));
}

CMainMenu::~CMainMenu()
{
    // Destroy GUI items
    delete m_pBackground;
    delete m_pCanvas;

    delete m_pLoadingMenu;
}

void CMainMenu::SetMenuVerticalPosition(int iPosY)
{
}

void CMainMenu::SetMenuUnhovered()
{
}

constexpr auto MAX_LOADING_PROGRESS = 500;

void CMainMenu::Update()
{
    if (g_pCore->GetDiagnosticDebug() == EDiagnosticDebug::JOYSTICK_0000)
    {
        m_pBackground->SetVisible(false);
        m_bHideGame = false;
    }

    // Костыль
    //if (m_pLongBoxTime)
    //    m_pLongBoxTime->SetInheritsAlpha(m_bIsIngame);

    if (m_bFrameDelay)
    {
        m_bFrameDelay = false;
        return;
    }

    m_pLoadingMenu->Update(m_bLoadCache);

    if (m_bLoadingImage)
    {
        if (!g_bStopUpdateProgress)
        {
            g_fProgress += 2.5f;

            m_pLoadingLabel->ibSetText(SString(xorstr_("Loading game:") + SString(xorstr_(" %.0f%%..."), g_fProgress / 2.5f / 2.0f)));

            g_pCore->CreateProgressBar(true, g_fProgress, MAX_LOADING_PROGRESS, m_pLoadingImage);
        }

        if (g_fProgress >= MAX_LOADING_PROGRESS)
        {
            g_bStopUpdateProgress = true;

            m_fLoadingImage -= 0.05f;
            m_pLoadingImage->SetAlpha(Clamp(0.f, m_fLoadingImage, 1.f));

            if (m_fLoadingImage < 0.05f)
            {
                m_bLoadingImage = false;
                m_pLoadingImage->SetVisible(false);
            }
        }
    }

        /*
        int iTimeLoadingImage = time(nullptr) - m_tLoadingImage;
        if (iTimeLoadingImage > 6)
        {
            m_fLoadingImage -= 0.05f;
            m_pLoadingImage->SetAlpha(Clamp(0.f, m_fLoadingImage, 1.f));

            if (m_fLoadingImage < 0.05f)
            {
                m_bLoadingImage = false;
                delete m_pLoadingImage;
            }
        }
        */
    //}

    // Get the game interface and the system state
    const auto   pGame = g_pCore->GetGame();
    eSystemState SystemState = pGame->GetSystemState();

    m_Settings.Update();

    //unsigned long ulCurrentTick = GetTickCount32();
    //unsigned long ulTimePassed = ulCurrentTick - ulPreviousTick;

    if (m_bHideGame)
        m_pGraphics->DrawRectangle(0, 0, m_ScreenSize.fX, m_ScreenSize.fY, 0xFF000000);

    // Fade in
    if (m_ucFade == FADE_IN)
    {
        // Increment the fader (use the other define if we're fading to the credits)
        m_fFader += CORE_MTA_FADER;

        m_pBackground->SetAlpha(Clamp(0.f, m_fFader, 1.0f));

        if (m_fFader > 0.0f)
        {
            m_bIsVisible = true;            // Make cursor appear faster

            if (!m_bCursorAlphaReset)
            {
                const auto pGUI = g_pCore->GetGUI();

                if (pGUI)
                {
                    pGUI->SetCursorAlpha(1.0f);
                    m_bCursorAlphaReset = true;
                }
            }
        }

        // If the fade is complete
        if (m_fFader >= 1.0f)
        {
            m_ucFade = FADE_VISIBLE;
            m_bIsVisible = true;
            m_bIsFullyVisible = true;
        }
    }
    // Fade out
    else if (m_ucFade == FADE_OUT)
    {
        m_fFader -= CORE_MTA_FADER;

        if (m_pBackground)
        {
            m_pBackground->SetAlpha(Clamp(0.f, m_fFader, 1.0f));
        }

        if (m_fFader < 1.0f)
        {
            m_bIsVisible = false;            // Make cursor disappear faster
            m_bCursorAlphaReset = false;
        }  

        // If the fade is complete
        if (m_fFader <= 0)
        {
            m_bIsFullyVisible = false;
            m_ucFade = FADE_INVISIBLE;
            m_bIsVisible = false;

            // Turn the widgets invisible
            m_pBackground->SetVisible(false);
        }
    }

    // Force the mainmenu on if we're at GTA's mainmenu or not ingame
    if ((SystemState == 7 || SystemState == 9) && !m_bIsIngame)
    {
        // Cope with early finish
        if (pGame->HasCreditScreenFadedOut())
            WaitForMenu = std::max(WaitForMenu, 250);

        // Fade up
        if (WaitForMenu >= 250)
        {
            m_bIsVisible = true;
            m_bStarted = true;
        }

        // Start updater after fade up is complete
        if (WaitForMenu == 275)
            GetVersionUpdater()->EnableChecking(true);

        if (WaitForMenu < 300)
            WaitForMenu++;
    }

    // If we're visible
    if (m_bIsVisible && SystemState != 8)
    {
        // If we're at the game's mainmenu, or ingame when m_bIsIngame is true show the background
        if (SystemState == 7 ||                          // GS_FRONTEND
            SystemState == 9 && !m_bIsIngame)            // GS_PLAYING_GAME
        {
            if (m_ucFade == FADE_INVISIBLE)
                Show(false);
        }
        else
        {
            if (m_ucFade == FADE_INVISIBLE)
                Show(true);
        }
    }
    else
    {
        if (m_ucFade == FADE_VISIBLE)
            Hide();
    }

    ulPreviousTick = GetTickCount32();

    // Call subdialog pulses
    m_ServerBrowser.Update();
    m_ServerInfo.DoPulse();
}

void CMainMenu::Show(bool bOverlay)
{
    SetVisible(true, bOverlay);
}

void CMainMenu::Hide()
{
    // SetVisible(false);
}

// When escape key pressed and not connected, hide these windows
void CMainMenu::OnEscapePressedOffLine()
{
    m_ServerBrowser.SetVisible(false);
}

void CMainMenu::SetVisible(bool bVisible, bool bOverlay, bool bFrameDelay)
{
    const auto pMultiplayer = g_pCore->GetMultiplayer();
    const auto pQuestionBox = g_pCore->GetLocalGUI()->GetMainMenu()->GetQuestionWindow();
    pMultiplayer->DisablePadHandler(bVisible);

    if ((m_ucFade == FADE_VISIBLE || m_ucFade == FADE_IN) && bVisible == false)
    {
        m_ucFade = FADE_OUT;
    }
    else if ((m_ucFade == FADE_INVISIBLE || m_ucFade == FADE_OUT) && bVisible == true)
    {
        m_ucFade = FADE_IN;
    }

    // If we're hiding, hide any subwindows we might've had (prevent escaping hiding mousecursor issue)
    if (!bVisible)
    {
        m_bFrameDelay = bFrameDelay;
        m_ServerBrowser.SetVisible(false);
        m_Settings.SetVisible(false);

        if (GetIsIngame() && pQuestionBox->IsVisible())
        {
            pQuestionBox->Reset();
            pQuestionBox->Hide();
        }
    }
    else
    {
        m_bFrameDelay = bFrameDelay;
        m_pBackground->SetVisible(true);
    }

    m_bHideGame = !bOverlay;
}

bool CMainMenu::IsVisible()
{
    return m_bIsVisible;
}

void CMainMenu::SetIsIngame(bool bIsIngame)
{
    // Save some performance by making sure we don't do all this if the new state == old
    if (m_bIsIngame != bIsIngame)
    {
        m_bIsIngame = bIsIngame;
        m_Settings.SetIsModLoaded(bIsIngame);

        m_ulMoveStartTick = GetTickCount32();
        if (bIsIngame)
        {
            m_iMoveTargetPos = m_iSecondItemCentre;
        }
        else
        {
            m_iMoveTargetPos = m_iFirstItemCentre;
        }
        m_iMoveStartPos = m_menuAY;
    }
}

bool CMainMenu::GetIsIngame()
{
    return m_bIsIngame;
}

bool CMainMenu::OnMenuEnter(CGUIElement* pElement)
{
    m_bMouseOverMenu = true;
    return true;
}

bool CMainMenu::OnMenuExit(CGUIElement* pElement)
{
    m_bMouseOverMenu = false;
    return true;
}

bool CMainMenu::OnMenuClick(CGUIMouseEventArgs Args)
{
    const auto pElement = Args.pWindow;

    // Only handle all our clicks to the menu from here
    if (!m_pHoveredItem)
        return true;

    if (Args.button != LeftButton && m_pHoveredItem->menuType != MENU_ITEM_QUICK_CONNECT)
        return true;

    // For detecting startup problems
    WatchDogUserDidInteractWithMenu();

    // Possible disconnect question for user
    if (g_pCore->IsConnected())
    {
        switch (m_pHoveredItem->menuType)
        {
            case MENU_ITEM_HOST_GAME:
            case MENU_ITEM_MAP_EDITOR:
                AskUserIfHeWantsToDisconnect(m_pHoveredItem->menuType);
                return true;
            default:
                break;
        }
    }

    switch (m_pHoveredItem->menuType)
    {
        case MENU_ITEM_DISCONNECT:
            OnDisconnectButtonClick(pElement);
            break;
        case MENU_ITEM_QUICK_CONNECT:
            OnQuickConnectButtonClick(pElement, Args.button == LeftButton);
            break;
        case MENU_ITEM_BROWSE_SERVERS:
            OnBrowseServersButtonClick(pElement);
            break;
        case MENU_ITEM_HOST_GAME:
            OnHostGameButtonClick();
            break;
        case MENU_ITEM_MAP_EDITOR:
            OnEditorButtonClick();
            break;
        case MENU_ITEM_SETTINGS:
            OnSettingsButtonClick(pElement);
            break;
        case MENU_ITEM_ABOUT:
            OnAboutButtonClick(pElement);
            break;
        case MENU_ITEM_QUIT:
            OnQuitButtonClick(pElement);
            break;
        default:
            break;
    }

    return true;
}

bool CMainMenu::OnQuickConnectButtonClick(CGUIElement* pElement, bool left)
{
    // Return if we haven't faded in yet
    if (m_ucFade != FADE_VISIBLE)
        return false;

    // If we're right clicking, execute special command
    if (!left)
    {
        std::string command;
        CVARS_GET(xorstr_("_beta_qc_rightclick_command"), command);
        g_pCore->GetCommands()->Execute(command.data());
        return true;
    }

    m_ServerBrowser.SetVisible(true);
    m_ServerBrowser.OnQuickConnectButtonClick();
    return true;
}

bool CMainMenu::OnResumeButtonClick(CGUIElement* pElement)
{
    // Return if we haven't faded in yet
    if (m_ucFade != FADE_VISIBLE)
        return false;

    SetVisible(false);
    return true;
}

bool CMainMenu::OnBrowseServersButtonClick(CGUIElement* pElement)
{
    // Return if we haven't faded in yet
    if (m_ucFade != FADE_VISIBLE)
        return false;

    //    if ( !m_bIsInSubWindow )
    {
        m_ServerBrowser.SetVisible(true);
        //        m_bIsInSubWindow = true;
    }

    return true;
}

void CMainMenu::HideServerInfo()
{
    m_ServerInfo.Hide();
}

bool CMainMenu::OnDisconnectButtonClick(CGUIElement* pElement)
{
    // Return if we haven't faded in yet
    if (m_ucFade != FADE_VISIBLE)
        return false;

    // Send "disconnect" command to the command handler
    CCommands::GetSingleton().Execute(xorstr_("disconnect"), xorstr_(""));

    return true;
}

bool CMainMenu::OnHostGameButtonClick()
{
    // Return if we haven't faded in yet
    if (m_ucFade != FADE_VISIBLE)
        return false;

    // Load deathmatch, but with local play
    CModManager::GetSingleton().RequestLoad(xorstr_("deathmatch"), xorstr_("local"));

    return true;
}

bool CMainMenu::OnEditorButtonClick()
{
    // Return if we haven't faded in yet
    if (m_ucFade != FADE_VISIBLE)
        return false;

    // Load deathmatch, but with local play
    CModManager::GetSingleton().RequestLoad(xorstr_("deathmatch"), xorstr_("editor"));

    return true;
}

bool CMainMenu::OnSettingsButtonClick(CGUIElement* pElement)
{
    // Return if we haven't faded in yet
    if (m_ucFade != FADE_VISIBLE)
        return false;

    //    if ( !m_bIsInSubWindow )
    {
        m_Settings.SetVisible(true);

        // Jax: not sure why this was commented, need it here if our main-menu is set to AlwaysOnTop
        //        m_bIsInSubWindow = true;
    }

    return true;
}

bool CMainMenu::OnAboutButtonClick(CGUIElement* pElement)
{
    return true;
}

bool CMainMenu::OnQuitButtonClick(CGUIElement* pElement)
{
    // Return if we haven't faded in yet
    if (m_ucFade != FADE_VISIBLE)
        return false;

    // Send "exit" command to the command handler
    CCommands::GetSingleton().Execute(xorstr_("exit"), xorstr_(""));

    return true;
}

bool CMainMenu::OnNewsButtonClick(CGUIElement* pElement)
{
    return true;
}

sMenuItem* CMainMenu::CreateItem(unsigned char menuType, const char* szFilename, CVector2D vecRelPosition)
{
    CGUIStaticImage* pImage = reinterpret_cast<CGUIStaticImage*>(m_pManager->CreateStaticImage());

    if (!pImage->LoadFromFile(PathJoin(g_pCore->GetLocalization()->GetLanguageDirectory(), szFilename)))
    {
        // Load en_US if no localization is available
        auto pLanguage = g_pLocalization->GetLanguage(xorstr_("ru_RU"));
        pImage->LoadFromFile(PathJoin(g_pCore->GetLocalization()->GetLanguageDirectory(pLanguage), szFilename));
    }

    // Make our positions absolute
    int iPosX = vecRelPosition.fX * m_iMenuSizeX;
    int iPosY = vecRelPosition.fY * m_iMenuSizeY;

    // Make our sizes relative to the size of menu, but in absolute coordinates
    CVector2D vecNativeSize;
    pImage->GetNativeSize(vecNativeSize);
    int iSizeX = (vecNativeSize.fX / NATIVE_RES_X) * m_iMenuSizeX;
    int iSizeY = (vecNativeSize.fY / NATIVE_RES_Y) * m_iMenuSizeY;

    // Mark our bounding box's bottom value.
    m_menuBY = (iPosY + (iSizeY * CORE_MTA_HOVER_SCALE) / 2) + m_iYOff;
    m_menuBY += BODGE_FACTOR_2;

    // Reduced their size down to unhovered size.
    iSizeX = iSizeX * CORE_MTA_NORMAL_SCALE;
    iSizeY = iSizeY * CORE_MTA_NORMAL_SCALE;
    // Grab our draw position from which we enlarge from
    iPosY = iPosY - (iSizeY / 2);

    pImage->SetParent(m_pCanvas);
    pImage->SetPosition(CVector2D(iPosX, iPosY), false);
    pImage->SetSize(CVector2D(iSizeX, iSizeY), false);
    pImage->SetProperty(xorstr_("InheritsAlpha"), xorstr_("False"));
    pImage->SetAlpha(CORE_MTA_NORMAL_ALPHA);

    sMenuItem* s = new sMenuItem();
    s->menuType = menuType;
    s->drawPositionX = vecRelPosition.fX * m_iMenuSizeX;
    s->drawPositionY = vecRelPosition.fY * m_iMenuSizeY;
    s->nativeSizeX = vecNativeSize.fX;
    s->nativeSizeY = vecNativeSize.fY;
    s->image = pImage;
    return s;
}

bool CMainMenu::SetItemHoverProgress(sMenuItem* pItem, float fProgress, bool bHovering)
{
    fProgress = Clamp<float>(0, fProgress, 1);

    // Use OutQuad equation for easing, or OutQuad for unhovering
    fProgress = bHovering ? -fProgress * (fProgress - 2) : fProgress * fProgress;

    // Work out the target scale
    float fTargetScale = (CORE_MTA_HOVER_SCALE - CORE_MTA_NORMAL_SCALE) * (fProgress) + CORE_MTA_NORMAL_SCALE;

    // Work out our current progress based upon the alpha value now
    pItem->image->SetAlpha((CORE_MTA_HOVER_ALPHA - CORE_MTA_NORMAL_ALPHA) * (fProgress) + CORE_MTA_NORMAL_ALPHA);

    int iSizeX = (pItem->nativeSizeX / NATIVE_RES_X) * m_iMenuSizeX * fTargetScale;
    int iSizeY = (pItem->nativeSizeY / NATIVE_RES_Y) * m_iMenuSizeY * fTargetScale;

    // Aligned to the left horizontally, aligned to the centre vertically
    int iPosX = pItem->drawPositionX;
    int iPosY = (pItem->drawPositionY) - (iSizeY * 0.5);

    pItem->image->SetPosition(CVector2D(iPosX, iPosY), false);
    pItem->image->SetSize(CVector2D(iSizeX, iSizeY), false);

    // Return whether the hovering has maxed out
    return bHovering ? (fProgress == 1) : (fProgress == 0);
}

void CMainMenu::SetNewsHeadline(int iIndex, const SString& strHeadline, const SString& strDate, bool bIsNew)
{
    if (iIndex < 0 || iIndex > 2)
        return;

    m_pLatestNews->SetVisible(true);

    // Headline
    CGUILabel* pItem = m_pNewsItemLabels[iIndex];
    CGUILabel* pItemShadow = m_pNewsItemShadowLabels[iIndex];
    SColor     color = headlineColors[iIndex];
    pItem->SetTextColor(color.R, color.G, color.B);
    pItem->SetText(strHeadline);
    pItemShadow->SetText(strHeadline);

    // Switch font if it's too big
    if (pItem->GetSize(false).fX < pItem->GetTextExtent())
    {
        const char* szFontName = xorstr_("default-bold-small");
        for (char i = 0; i < CORE_MTA_NEWS_ITEMS; i++)
        {
            // Try default-bold-small first, if that's too big use default-small
            m_pNewsItemLabels[i]->SetFont(szFontName);
            m_pNewsItemShadowLabels[i]->SetFont(szFontName);
            if (strcmp(szFontName, xorstr_("default-small")) && (m_pNewsItemLabels[i]->GetSize(false).fX < m_pNewsItemLabels[i]->GetTextExtent()))
            {
                szFontName = xorstr_("default-small");
                i = -1;
            }
        }
    }

    // Set our Date labels
    CGUILabel* pItemDate = m_pNewsItemDateLabels[iIndex];
    pItemDate->SetText(strDate);

    // 'NEW' sticker
    CGUILabel* pNewLabel = m_pNewsItemNEWLabels[iIndex];
    pNewLabel->SetVisible(bIsNew);
    pNewLabel->SetPosition(CVector2D(pItem->GetPosition().fX + 4, pItem->GetPosition().fY - 4));
}

void CMainMenu::ReloadNews()
{
}

/////////////////////////////////////////////////////////////
//
// CMainMenu::AskUserIfHeWantsToDisconnect
//
// Ask user if he wants to disconnect
//
/////////////////////////////////////////////////////////////
void CMainMenu::AskUserIfHeWantsToDisconnect(uchar menuType)
{
    SStringX strMessage(
        _(xorstr_("This will disconnect you from the current server."
          "\n\nAre you sure you want to disconnect?")));
    CQuestionBox* pQuestionBox = g_pCore->GetLocalGUI()->GetMainMenu()->GetQuestionWindow();
    pQuestionBox->Reset();
    pQuestionBox->SetTitle(_(xorstr_("DISCONNECT WARNING")));
    pQuestionBox->SetMessage(strMessage);
    pQuestionBox->SetButton(0, _(xorstr_("No")));
    pQuestionBox->SetButton(1, _(xorstr_("Yes")));
    pQuestionBox->SetCallback(StaticWantsToDisconnectCallBack, (void*)menuType);
    pQuestionBox->Show();
}

/////////////////////////////////////////////////////////////
//
// CMainMenu::StaticWantsToDisconnectCallBack
//
// Callback from disconnect question
//
/////////////////////////////////////////////////////////////
void CMainMenu::StaticWantsToDisconnectCallBack(void* pData, uint uiButton)
{
    CLocalGUI::GetSingleton().GetMainMenu()->WantsToDisconnectCallBack(pData, uiButton);
}

/////////////////////////////////////////////////////////////
//
// CMainMenu::WantsToDisconnectCallBack
//
// Callback from disconnect question.
// If user says it's ok, continue with menu item selection
//
/////////////////////////////////////////////////////////////
void CMainMenu::WantsToDisconnectCallBack(void* pData, uint uiButton)
{
    g_pCore->GetLocalGUI()->GetMainMenu()->GetQuestionWindow()->Reset();

    if (uiButton == 1)
    {
        int menuType = (int)pData;
        switch (menuType)
        {
            case MENU_ITEM_HOST_GAME:
                OnHostGameButtonClick();
                break;
            case MENU_ITEM_MAP_EDITOR:
                OnEditorButtonClick();
                break;
            default:
                break;
        }
    }
}

void CMainMenu::SetButtonConnectVisible(bool bVisible)
{
    //if (m_pLoadingMenu)
    //    m_pLoadingMenu->SetButtonConnectVisible(bVisible);
}

void CMainMenu::PlaySoundClick()
{
    if (m_pLoadingMenu)
        m_pLoadingMenu->PlaySoundClick();
}

void* CMainMenu::GetLoadingMenu()
{
    return static_cast<void*>(m_pLoadingMenu);
}
