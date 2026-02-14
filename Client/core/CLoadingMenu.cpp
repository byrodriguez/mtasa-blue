/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/CLoadingMenu.cpp
 *  PURPOSE:     Client Loading Menu
 *
 *****************************************************************************/

#include "StdInc.h"
#include "CLoadingMenu.h"
#include "CSFML.h"
#include <ib/ib.h>
#include "ib/ibButton.h"
#include "ib/ibImage.h"
#include "ib/ibLabel.h"

#define CONV_X(x) (_SCREEN_X <= 1920.f ? (x) / 1920.f * _SCREEN_X : (x))
#define CONV_Y(y) (_SCREEN_Y <= 1080.f ? (y) / 1080.f * _SCREEN_Y : (y))

bool         m_bWebsiteLink, m_bDiscordLink, m_bVKLink;
ibLabelTest* m_pWebsiteLinkText, *m_pDiscordLinkText, *m_pVKLinkText;
time_t       m_tWebsiteLink, m_tDiscordLink, m_tVKLink;

std::string m_strVersion;

CLoadingMenu::CLoadingMenu(CMainMenu* pMainMenu)
{
    WriteDebugEvent(xorstr_("Load loading menu"));

    m_pLoadingMenu = this;
    m_pMainMenu = pMainMenu;

    m_pGUI = g_pCore->GetGUI();

    m_vecScreenSize = m_pGUI->GetResolution();

    m_iX = static_cast<int>(m_vecScreenSize.fX);
    m_iY = static_cast<int>(m_vecScreenSize.fY);

    //ibCreateBackground(m_iX, m_iY, xorstr_("background"), m_pBackground, true);
   // m_pMainMenu->m_pBackground = m_pBackground;

    m_pMainMenu->m_pBackground = m_pGUI->CreateStaticImage();
    m_pMainMenu->m_pBackground->LoadFromFile(xorstr_("cgui\\images\\background.png"));
    m_pMainMenu->m_pBackground->SetSize(CVector2D(m_vecScreenSize.fX, m_vecScreenSize.fY));
    m_pMainMenu->m_pBackground->SetZOrderingEnabled(false);
    m_pMainMenu->m_pBackground->SetAlwaysOnTop(true);
   // m_pMainMenu->m_pBackground->MoveToBack();
   // m_pMainMenu->m_pBackground->SetAlpha(0.0f);
    //m_pMainMenu->m_pBackground->SetVisible(false);

    m_pBackground = m_pMainMenu->m_pBackground;

    m_bIsButtonConnect = false;

    // Create message for website button link
    m_bWebsiteLink = false, m_bDiscordLink = false, m_bVKLink = false;
    m_pWebsiteLinkText = ibCreateLabel(25, m_iY - 50, m_iX - 346, 37, "", m_pMainMenu->m_pBackground, xorstr_("regular_17"))->SetVisible(false);
    m_pDiscordLinkText = ibCreateLabel(25, m_iY - 50, m_iX - 346, 37, "", m_pMainMenu->m_pBackground, xorstr_("regular_17"))->SetVisible(false);
    m_pVKLinkText = ibCreateLabel(25, m_iY - 50, m_iX - 346, 37, "", m_pMainMenu->m_pBackground, xorstr_("regular_17"))->SetVisible(false);

    srand(time(nullptr));
    const auto random = rand();

    // Load sound file
    m_pSFML->LoadUsoundFromBuffer(BufferSoundTrack, SString(xorstr_("soundtrack\\%d"), random % 5));
    SoundTrack.setBuffer(BufferSoundTrack);
    
    // Load sound file
    m_pSFML->LoadUsoundFromBuffer(BufferSoundButtonClick, xorstr_("mainmenu_confirm_01"));
    m_ButtonClick.setBuffer(BufferSoundButtonClick);

    // Load sound file
    m_pSFML->LoadUsoundFromBuffer(BufferSoundButtonDown, xorstr_("mainmenu_shift_01"));
    m_ButtonDown.setBuffer(BufferSoundButtonDown);

    /*
    m_bLoadingGame = true;

    if (m_bLoadingGame)
    {
        SString strLoadGame(_(xorstr_("@load_game")) + xorstr_(" 1%..."));
        ibCreateLabel(25, iY - 50, iX - 346, 37, strLoadGame, m_pLoadingGame, m_pMainMenu->m_pBackground, xorstr_("regular_17"));
        m_pLoadingGame->SetPosition(CVector2D(29, iY - 60));
        m_pLoadingGame->SetTextColor(75, 75, 75);
    }
    */

    // Version
    /*m_strVersion = g_pCore->GetStringFromURL(xorstr_("https://majestic-mta.com/api/version_client_from_menu.info"));*/
   // ibCreateLabel(38, 13, 60, 25, m_szVersion, m_pBackground, xorstr_("regular_11"))->ibColor(COLOR_BLACK);

    // Test new ib
    // ibCreateImage(0, 0, 0, 0, "new_content\\discord\\i.png", m_pBackground)->AutoSize()->Center();

    g_pCore->CreateProgressBar(false, 0, 0, m_pBackground);

    // Создаем панель со временем
    CreateTime();

    // Создаем основные кнопки
    CreateButton();

    ExitGame();

    // New Menu settings
    m_pMainMenu->GetSettingsWindow()->CreateNewUI(m_pMainMenu);

    SAVE_ELEMENT(m_pBackground, m_pMainMenu->m_pBackground);

    m_bContentHide = false;
}

CLoadingMenu::~CLoadingMenu()
{
    WriteDebugEvent(xorstr_("Destroy loading menu"));

    SAFE_DELETE(m_pBackground);

    // Destroy message for VK button link
    SAFE_DELETE(m_pWebsiteLinkText);
    m_bWebsiteLink = false;
    m_tWebsiteLink = 0;

    // Destroy message for VK button link
    SAFE_DELETE(m_pDiscordLinkText);
    m_bDiscordLink = false;
    m_tDiscordLink = 0;

    // Destroy message for VK button link
    SAFE_DELETE(m_pVKLinkText);
    m_bVKLink = false;
    m_tVKLink = 0;

    // Destroy
    m_bIsButtonConnect = false;
    m_pMainMenu = nullptr;

    // Destroy screen size
    m_vecScreenSize = CVector2D(0.0f, 0.0f);
}

bool b_pro = false;
int i_pro = 0;

void CLoadingMenu::Update(bool& bLoadCache)
{
    // Fix exit game for lalt + F4
    if ((GetKeyState(VK_MENU) & 0x8000) && (GetAsyncKeyState(VK_F4) & 0x8000))
    {
        return g_pCore->Quit();
    }

    if (m_bWebsiteLink)
    {
        auto iWebsiteLink = time(nullptr) - m_tWebsiteLink;
        if (iWebsiteLink >= 0)
        {
            m_pWebsiteLinkText->ibSetText(_(xorstr_("@ui_open_website_link")) + xorstr_(" 3..."));
        }
        if (iWebsiteLink >= 1)
        {
            m_pWebsiteLinkText->ibSetText(_(xorstr_("@ui_open_website_link")) + xorstr_(" 2..."));
        }
        if (iWebsiteLink >= 2)
        {
            m_pWebsiteLinkText->ibSetText(_(xorstr_("@ui_open_website_link")) + xorstr_(" 1..."));
        }
        if (iWebsiteLink >= 3)
        {
            // Destroy
            m_pWebsiteLinkText->SetVisible(false);
            m_tWebsiteLink = 0;
            m_bWebsiteLink = false;
            iWebsiteLink = 0;
        }
    }

    if (!g_pCore->IsConnected())
    {
        if (SoundTrack.getStatus() != sf::Sound::Playing)
            SoundTrack.play();

        float fSoundTrackVolume;
        CVARS_GET(xorstr_("soundtrack_volume"), fSoundTrackVolume);
        SoundTrack.setVolume(fSoundTrackVolume * 100);
    }
    else
        if (SoundTrack.getStatus() == sf::Sound::Playing)
            SoundTrack.stop();

    float fButtonsVolume;
    CVARS_GET(xorstr_("buttonsvolume"), fButtonsVolume);
    m_ButtonClick.setVolume(fButtonsVolume * 100);
    m_ButtonDown.setVolume(fButtonsVolume * 100);

    if (m_bDiscordLink)
    {
        auto iDiscordLink = time(nullptr) - m_tDiscordLink;
        if (iDiscordLink >= 0)
        {
            m_pDiscordLinkText->ibSetText(_(xorstr_("@ui_open_discord_link")) + xorstr_(" 3..."));
        }
        if (iDiscordLink >= 1)
        {
            m_pDiscordLinkText->ibSetText(_(xorstr_("@ui_open_discord_link")) + xorstr_(" 2..."));
        }
        if (iDiscordLink >= 2)
        {
            m_pDiscordLinkText->ibSetText(_(xorstr_("@ui_open_discord_link")) + xorstr_(" 1..."));
        }
        if (iDiscordLink >= 3)
        {
            // Destroy
            m_pDiscordLinkText->SetVisible(false);
            m_tDiscordLink = 0;
            m_bDiscordLink = false;
            iDiscordLink = 0;
        }
    }

    if (m_bVKLink)
    {
        int iVKLink = time(nullptr) - m_tVKLink;
        if (iVKLink >= 0)
        {
            m_pVKLinkText->ibSetText(_(xorstr_("@ui_open_vk_link")) + xorstr_(" 3..."));
        }
        if (iVKLink >= 1)
        {
            m_pVKLinkText->ibSetText(_(xorstr_("@ui_open_vk_link")) + xorstr_(" 2..."));
        }
        if (iVKLink >= 2)
        {
            m_pVKLinkText->ibSetText(_(xorstr_("@ui_open_vk_link")) + xorstr_(" 1..."));
        }
        if (iVKLink >= 3)
        {
            // Destroy
            m_pVKLinkText->SetVisible(false);
            m_tVKLink = 0;
            m_bVKLink = false;
            iVKLink = 0;
        }
    }

    if (g_pCore->IsConnected())
    {
        SetVisibleButton(false);
    }
    else
    {
        if (!IsContentHide())
        {
            SetVisibleButton(true);
        }

        // UI Time
        if (m_pMainMenu->m_pTimeLabel && m_pMainMenu->m_pTimeLabel->IsVisible())
        {
            // Обновляем текст
            SString strTime(xorstr_("%02d:%02d:%02d / %02d:%02d:%d"), ibGetTime()->tm_hour,
                            ibGetTime()->tm_min, ibGetTime()->tm_sec, ibGetTime()->tm_mday,
                            ibGetTime()->tm_mon + 1, ibGetTime()->tm_year + 1900);

            m_pMainMenu->m_pTimeLabel->SetText(SString(xorstr_("%s & %s"), m_strVersion.c_str(), strTime.c_str()));
        }
        
        /*
        if (!b_pro)
        {
            i_pro = i_pro + 2.5f;

            if (m_bLoadingGame)
            {
                m_pLoadingGame->SetText(SString(_(xorstr_("@load_game")) + SString(xorstr_(" %.0f%%..."), i_pro / 2.5f / 2.0f)));

                if (i_pro == 500)
                {
                    if (m_pLoadingGame)
                    {
                        SAFE_DELETE(m_pLoadingGame);
                        m_bLoadingGame = false;
                    }
                }
            }

            g_pCore->CreateProgressBar(true, i_pro, 500, m_pMainMenu->m_pBackground);

            if (i_pro == 500)
            {
                g_pCore->GetProgressBar()->SetVisible(false);
                g_pCore->GetProgressBarImage()->SetVisible(false);
                b_pro = true;
            } 
        }
        */

        // Loading cache
        if (bLoadCache)
            bLoadCache = false;
    }
}

void CLoadingMenu::CreateButton()
{
    return;
    WriteDebugEvent(xorstr_("Create button from menu 1"));

    const char* const szFilePath = xorstr_("new_content\\");

    struct
    {
        int               iID;
        std::string       strName;
        CGUIStaticImage*& pElement;
        GUI_CALLBACK      OnEvent;
    } CREATE_SOCIAL_BUTTON[] = {
        {1, xorstr_("website"), m_pMainMenu->m_pLinkWebsite, GUI_CALLBACK(&CLoadingMenu::OnEventWebsiteLink, this)},
        {2, xorstr_("discord"), m_pMainMenu->m_pLinkDiscord, GUI_CALLBACK(&CLoadingMenu::OnEventDiscordLink, this)},
        {3, xorstr_("vk"),      m_pMainMenu->m_pLinkVk,      GUI_CALLBACK(&CLoadingMenu::OnEventVKLink, this)}
    };

    int iX = _SCREEN_X / 2.f - (300.f / 2.f);
    for (const auto& item : CREATE_SOCIAL_BUTTON)
    {
        if (item.iID == 3)
            iX += 1;

        std::string strFinalPath(std::string(szFilePath) + item.strName.c_str());
        ibCreateButton(iX, /*m_iY - 63 * 5*/ (_SCREEN_Y / 2.f - (65.f / 2.f)) - 68, 65, 65, strFinalPath.c_str(), item.pElement, m_pBackground, item.OnEvent);
        iX += 117;

        m_pListElement.push_back(item.pElement);
    }

    struct
    {
        std::string       strName;
        CGUIStaticImage*& pElement;
        GUI_CALLBACK      OnEvent;
    } CREATE_BUTTON[] = {
        {xorstr_("servers_list"), m_pMainMenu->m_pServersList, GUI_CALLBACK(&CLoadingMenu::OnBrowseServersButtonClick, this)},
        {xorstr_("quit_game"),    m_pMainMenu->m_pQuit,        GUI_CALLBACK(&CLoadingMenu::OnQuitButtonClick, this)},
    };

    for (unsigned char i = 0; i < NUMELMS(CREATE_BUTTON); i++)
    {
        std::string strFinalPath(std::string(szFilePath) + CREATE_BUTTON[i].strName.c_str());

        ibCreateButton(0, m_iY - 60 * i - 60, 300, 50, strFinalPath.c_str(),
                       CREATE_BUTTON[i].pElement, m_pBackground, CREATE_BUTTON[i].OnEvent)->Center_x();

        const auto& vecParentSize = CREATE_BUTTON[i].pElement->GetParent()->GetSize();
        CREATE_BUTTON[i].pElement->SetPosition(CVector2D(CREATE_BUTTON[i].pElement->GetPosition().fX,
                                                         (vecParentSize.fY / 2 - (50 / 2)) + (60 * i)));
        
        m_pListElement.push_back(CREATE_BUTTON[i].pElement);
    }
}

void CLoadingMenu::CreateTime()
{
    WriteDebugEvent(xorstr_("Create menu time from main menu"));

    SString strTime(xorstr_("%02d:%02d:%02d / %02d:%02d:%d"), ibGetTime()->tm_hour,
                    ibGetTime()->tm_min, ibGetTime()->tm_sec, ibGetTime()->tm_mday,
                    ibGetTime()->tm_mon + 1, ibGetTime()->tm_year + 1900);


    m_pMainMenu->m_pTimeLabel = ibCreateLabel(CONV_X(811.f), CONV_Y(420.f), 350, 50, SString("%s & %s", m_strVersion.c_str(), strTime.c_str()),
                                              m_pBackground, xorstr_("oxaniumbold_12"))->ibApplyAlpha(255, 255, 255, 0.75f)->ibGetElement();
    m_pListElement.push_back(m_pMainMenu->m_pTimeLabel);
}

void CLoadingMenu::SetVisibleButton(bool bVisible)
{
    for (const auto& pElement : m_pListElement)
    {
        pElement->SetVisible(bVisible);
    }
}

bool CLoadingMenu::IsVisibleButton()
{
    bool bVisible = true;
    for (const auto& pElement : m_pListElement)
        if (!pElement->IsVisible() && bVisible)
            bVisible = false;

    return bVisible;
}

bool CLoadingMenu::OnEventWebsiteLink(CGUIElement* pElement)
{
    g_pCore->RemoveMessageBox();

    m_bWebsiteLink = true;
    m_tWebsiteLink = time(nullptr);
    m_pWebsiteLinkText->SetVisible(true);

    // Open link
    ShellExecuteNonBlocking(xorstr_("open"), xorstr_("https://majestic-mta.com"));
    return true;
}

bool CLoadingMenu::OnEventDiscordLink(CGUIElement* pElement)
{
    g_pCore->RemoveMessageBox();

    m_bDiscordLink = true;
    m_tDiscordLink = time(nullptr);
    m_pDiscordLinkText->SetVisible(true);

    // Open link
    ShellExecuteNonBlocking(xorstr_("open"), xorstr_("https://discord.gg/majestic-rpg"));
    return true;
}

bool CLoadingMenu::OnEventVKLink(CGUIElement* pElement)
{
    g_pCore->RemoveMessageBox();

    m_bVKLink = true;
    m_tVKLink = time(nullptr);
    m_pVKLinkText->SetVisible(true);

    // Open link
    ShellExecuteNonBlocking(xorstr_("open"), xorstr_("https://vk.com/majesticmta"));
    return true;
}

bool CLoadingMenu::OnBrowseServersButtonClick(CGUIElement* pElement)
{
    // Open window settings
    g_pCore->GetLocalGUI()->GetMainMenu()->GetServerBrowser()->SetVisible(true);
    return true;
}

bool CLoadingMenu::OnDisconnectButtonClick(CGUIElement* pElement)
{
    CCommands::GetSingleton().Execute(xorstr_("disconnect"), xorstr_(""));
    return true;
}

bool CLoadingMenu::OnSettingsButtonClick(CGUIElement* pElement)
{
    g_pCore->GetLocalGUI()->GetMainMenu()->GetSettingsWindow()->SetVisible(true);
    //g_pCore->GetLocalGUI()->GetMainMenu()->GetSettingsWindow()->SetNewVisible(true);
    return true;
}

bool CLoadingMenu::OnAboutButtonClick(CGUIElement* pElement)
{
    WriteDebugEvent(xorstr_("Event About Click"));

#define CLIENT_RELEASE TRUE

#if CLIENT_RELEASE
    g_pCore->ShowMessageBox(nullptr, _(xorstr_("@ui_soon_1")));
    g_pCore->SendMessageInDiscord(3, xorstr_("**Yakush gay!**\n**Happy New Year 2024!!!:tada:**"));
#endif

#if !CLIENT_RELEASE 

    int WindowAboutX = 514;
    int WindowAboutY = 614;

    int fX = m_ScreenSize.fX;
    int fY = m_ScreenSize.fY;

    ibCreateCustomImage(fX / 2 - (WindowAboutX / 2), fY / 2 - (WindowAboutY / 2), WindowAboutX, WindowAboutY, xorstr_("bg_credits"),
        m_pWindowAbout, 1.0f, false, true);

    ibCreateLabel(140, 7, 360, 37, _(xorstr_("ui_developers_game")), m_pAboutLabel, m_pWindowAbout, xorstr_("regular_18"));

    ibCreateLabel(45, 30, 430, 37, _(xorstr_("ui_developers_description")), m_pAboutLabelInfo,
        m_pWindowAbout, xorstr_("regular_11"), 0.7f);

    ibCreateLabel(18, 65, 360, 37, _(xorstr_("ui_basic")), m_pMainLabel, m_pWindowAbout, xorstr_("regular_18"));

    m_pMoreInfo = m_pManager->CreateStaticImage(m_pWindowAbout);
    ibLoadFileImage(m_pMoreInfo, xorstr_("shared\\btn\\more_info\\i"));
    m_pMoreInfo->SetProperty(xorstr_("InheritsAlpha"), xorstr_("False"));
    m_pMoreInfo->SetSize(CVector2D(104, 17), false);
    m_pMoreInfo->SetPosition(CVector2D(200, 120), false);
    m_pMoreInfo->SetZOrderingEnabled(false);
    m_pMoreInfo->SetClickHandler(GUI_CALLBACK(&CMainMenu::EventMoreInfo, this));
    m_pMoreInfo->SetMouseEnterHandler(GUI_CALLBACK(&CMainMenu::EnterMoreInfo, this));
    m_pMoreInfo->SetMouseButtonDownHandler(GUI_CALLBACK(&CMainMenu::TestMoreInfo, this));
    m_pMoreInfo->SetMouseLeaveHandler(GUI_CALLBACK(&CMainMenu::LeaveMoreInfo, this));

    ibCreateLabel(143, 68, 430, 37, _(xorstr_("ui_developers_description_2")), m_pMainInfo1Label, m_pWindowAbout,
        xorstr_("regular_11"), 0.6f);
    ibCreateLabel(58, 87, 430, 37, _(xorstr_("ui_developers_description_3")), m_pMainInfo2Label,
        m_pWindowAbout, xorstr_("regular_11"), 0.6f);

    // Основатели
    ibCreateLabel(190, 140, 360, 37, _(xorstr_("ui_founders")), m_pAboutMinLabel1, m_pWindowAbout, xorstr_("regular_16"));
    ibCreateLabel(150, 165, 360, 37, _(xorstr_("ui_dev_founders_name1")), m_pAboutMinLabel2, m_pWindowAbout);
    ibCreateLabel(165, 185, 360, 37, _(xorstr_("ui_dev_founders_name2")), m_pAboutMinLabel3, m_pWindowAbout);
    ibCreateLabel(164, 205, 360, 37, _(xorstr_("ui_dev_founders_name3")), m_pAboutMinLabel4, m_pWindowAbout);

    // Разработчики клиента
    ibCreateLabel(164, 230, 360, 37, _(xorstr_("ui_developers_client")), m_pAboutMinLabel5, m_pWindowAbout, xorstr_("regular_16"));

    m_pHideAbout = m_pManager->CreateStaticImage(m_pWindowAbout);
    ibLoadFileImage(m_pHideAbout, xorstr_("shared\\btn\\hide\\i"));
    m_pHideAbout->SetProperty(xorstr_("InheritsAlpha"), xorstr_("False"));
    m_pHideAbout->SetSize(CVector2D(154, 60), false);
    m_pHideAbout->SetPosition(CVector2D(WindowAboutX / 2 - (154 / 2), WindowAboutY - 85), false);
    m_pHideAbout->SetZOrderingEnabled(false);
    m_pHideAbout->SetClickHandler(GUI_CALLBACK(&CMainMenu::EventHideAbout, this));
    m_pHideAbout->SetMouseEnterHandler(GUI_CALLBACK(&CMainMenu::EnterHideAbout, this));
    m_pHideAbout->SetMouseButtonDownHandler(GUI_CALLBACK(&CMainMenu::TestHideAbout, this));
    m_pHideAbout->SetMouseLeaveHandler(GUI_CALLBACK(&CMainMenu::LeaveHideAbout, this));

#endif

    return true;
}

bool CLoadingMenu::EventHideAbout(CGUIElement* pElement)
{
#if !CLIENT_RELEASE 
    // Delete element window 'About'
    SAFE_DELETE(m_pWindowAbout);
    SAFE_DELETE(m_pAboutLabel);
    SAFE_DELETE(m_pAboutLabelInfo);
    SAFE_DELETE(m_pMainLabel);
    SAFE_DELETE(m_pMoreInfo);
    SAFE_DELETE(m_pMainInfo1Label);
    SAFE_DELETE(m_pMainInfo2Label);
    SAFE_DELETE(m_pAboutMinLabel1);
    SAFE_DELETE(m_pAboutMinLabel2);
    SAFE_DELETE(m_pAboutMinLabel3);
    SAFE_DELETE(m_pAboutMinLabel4);
    SAFE_DELETE(m_pAboutMinLabel5);
    SAFE_DELETE(m_pHideAbout);
#endif

    return true;
}

bool CLoadingMenu::EnterHideAbout(CGUIElement* pElement)
{
    return m_pHideAbout->LoadFromFile(xorstr_("cgui\\images\\shared\\btn\\hide\\h"));
}

bool CLoadingMenu::TestHideAbout(CGUIElement* pElement)
{
    return m_pHideAbout->LoadFromFile(xorstr_("cgui\\images\\shared\\btn\\hide\\c"));
}

bool CLoadingMenu::LeaveHideAbout(CGUIElement* pElement)
{
    return m_pHideAbout->LoadFromFile(xorstr_("cgui\\images\\shared\\btn\\hide\\i"));
}

bool CLoadingMenu::EventMoreInfo(CGUIElement* pElement)
{
    // ibCreateMessageBox("Выйти из игры?");
    return true;
}

bool CLoadingMenu::EnterMoreInfo(CGUIElement* pElement)
{
    return m_pMoreInfo->LoadFromFile(xorstr_("cgui\\images\\shared\\btn\\more_info\\h"));
}

bool CLoadingMenu::TestMoreInfo(CGUIElement* pElement)
{
    return m_pMoreInfo->LoadFromFile(xorstr_("cgui\\images\\shared\\btn\\more_info\\c"));
}

bool CLoadingMenu::LeaveMoreInfo(CGUIElement* pElement)
{
    return m_pMoreInfo->LoadFromFile(xorstr_("cgui\\images\\shared\\btn\\more_info\\i"));
}

bool CLoadingMenu::OnClickExitYes(CGUIElement* pElement)
{
    return CCommands::GetSingleton().Execute(xorstr_("exit"), xorstr_(""));
}

bool CLoadingMenu::OnClickExitNo(CGUIElement* pElement)
{
    m_pExitGameBG->SetVisible(false);
    return true;
}

void CLoadingMenu::ExitGame()
{
    WriteDebugEvent(xorstr_("Create quit menu"));

    //ibCreateAutoImage(m_iX / 2 - (514 / 2), m_iY / 2 - (319 / 2), 514, 319, xorstr_("popup_info_box"), m_pExitGameBG, 1.0f, false, true);
    //m_pExitGameBG->SetVisible(false);
    m_pExitGameBG = ibCreateImage(0, 0, 514, 319, xorstr_("shared\\popup_info_box\\bg.png"))->Center()->SetVisible(false)->GetElement();

    ibCreateLabel(170, 17, 360, 37, _(xorstr_("Exiting the game")), m_pExitGameBG, xorstr_("regular_18"));
    ibCreateLabel(44, 100, 600, 60, _(xorstr_("Do you really want to quit the game?")), m_pExitGameBG, xorstr_("regular_16"));
    ibCreateCustomButton(514 / 2 - (48 / 2) - 30, 319 / 2 + 60, xorstr_("yes"), m_pExitGameBG, GUI_CALLBACK(&CLoadingMenu::OnClickExitYes, this));
    ibCreateCustomButton(514 / 2 - (48 / 2) + 30, 319 / 2 + 60, xorstr_("no"), m_pExitGameBG, GUI_CALLBACK(&CLoadingMenu::OnClickExitNo, this));
}

bool CLoadingMenu::OnQuitButtonClick(CGUIElement* pElement)
{
    m_pExitGameBG->SetVisible(true);
    return true;
}

void CLoadingMenu::PlaySoundClick()
{
    m_ButtonClick.play();
}

void CLoadingMenu::PlaySoundDown()
{
    m_ButtonDown.play();
}

void CLoadingMenu::SetContentHide(bool bContentHide, bool bVisible)
{
    SetVisibleButton(bVisible);
    m_bContentHide = bContentHide;
}

bool CLoadingMenu::IsContentHide()
{
    return m_bContentHide;
}
