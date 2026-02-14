/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/CLoadingMenu.h
 *  PURPOSE:     Client Loading Menu
 *
 *****************************************************************************/

#pragma once

#include "CCore.h"
#include "ib/ib.h"
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>

class CLoadingMenu;

static CLoadingMenu* m_pLoadingMenu;

class CLoadingMenu
{
public:
    CLoadingMenu(CMainMenu* pMainMenu);
    ~CLoadingMenu();

    void Update(bool& bLoadCache);

    // Button
    void CreateButton();
    void CreateTime();

    void SetVisibleButton(bool bVisible);
    bool IsVisibleButton();

    void PlaySoundClick();
    void PlaySoundDown();

    void SetContentHide(bool bContentHide, bool bVisible = false);
    bool IsContentHide();
private:
    CMainMenu* m_pMainMenu;
    CGUIStaticImage* m_pBackground;

    CGUI* m_pGUI;
    CVector2D        m_vecScreenSize;
    bool             m_bIsButtonConnect;

    int m_iX;
    int m_iY;


    void ExitGame();

    // Button event
    bool OnBrowseServersButtonClick(CGUIElement* pElement);
    bool OnDisconnectButtonClick(CGUIElement* pElement);
    bool OnSettingsButtonClick(CGUIElement* pElement);
    bool OnQuitButtonClick(CGUIElement* pElement);

    bool OnEventWebsiteLink(CGUIElement* pElement);
    bool OnEventDiscordLink(CGUIElement* pElement);
    bool OnEventVKLink(CGUIElement* pElement);

    bool OnAboutButtonClick(CGUIElement* pElement);

    CGUIStaticImage* m_pWindowAbout;
    CGUIStaticImage* m_pHideAbout;
    CGUIStaticImage* m_pMoreInfo;

    bool EventHideAbout(CGUIElement* pElement);
    bool EnterHideAbout(CGUIElement* pElement);
    bool TestHideAbout(CGUIElement* pElement);
    bool LeaveHideAbout(CGUIElement* pElement);

    bool EventMoreInfo(CGUIElement* pElement);
    bool EnterMoreInfo(CGUIElement* pElement);
    bool TestMoreInfo(CGUIElement* pElement);
    bool LeaveMoreInfo(CGUIElement* pElement);

    // About
    CGUILabel* m_pAboutLabel;
    CGUILabel* m_pAboutLabelInfo;
    CGUILabel* m_pMainLabel;
    CGUILabel* m_pMainInfo1Label;
    CGUILabel* m_pMainInfo2Label;

    CGUILabel* m_pAboutMinLabel1;
    CGUILabel* m_pAboutMinLabel2;
    CGUILabel* m_pAboutMinLabel3;
    CGUILabel* m_pAboutMinLabel4;
    CGUILabel* m_pAboutMinLabel5;

    bool       m_bLoadingGame;
    CGUILabel* m_pLoadingGame;

    sf::SoundBuffer BufferSoundTrack;
    sf::Sound       SoundTrack;

    sf::SoundBuffer BufferSoundButtonClick;
    sf::SoundBuffer BufferSoundButtonDown;

    sf::Sound m_ButtonClick;
    sf::Sound m_ButtonDown;

    CGUIStaticImage* m_pExitGameBG;

    bool OnClickExitYes(CGUIElement* pElement);
    bool OnClickExitNo(CGUIElement* pElement);

    CGUIStaticImage* m_pYes;
    CGUIStaticImage* m_pNo;

    std::list<DXElement*> m_pListElement;

    bool m_bContentHide;
};
