/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto v1.0
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        gui/CGUI_Impl.h
 *  PURPOSE:     Graphical User Interface module class
 *
 *  Multi Theft Auto is available from http://www.multitheftauto.com/
 *
 *****************************************************************************/

class CGUI_Impl;

#pragma once

#include <gui/CGUI.h>
#include <list>
#include <windows.h>

#define CGUI_CHAR_SIZE 64

class CGUIElement;
class CGUIElement_Impl;
class CGUIButton;
class CGUICheckBox;
class CGUIEdit;
class CGUIEvent;
class CGUIFont;
class CGUIFont_Impl;
class CGUIGridList;
class CGUILabel;
class CGUIMemo;
class CGUIMessageBox;
class CGUIProgressBar;
class CGUIRadioButton;
class CGUIStaticImage;
class CGUIScrollBar;
class CGUIScrollPane;
class CGUIComboBox;
class CGUITexture;
class CGUIWindow;
class CGUITab;
class CGUITabPanel;
struct IDirect3DDevice9;

namespace CEGUI
{
    class FontManager;
    class ImagesetManager;
    class Renderer;
    class System;
    class SchemeManager;
    class WindowManager;
    class Image;
    class EventArgs;
    class GUISheet;
    typedef GUISheet DefaultWindow;
}            // namespace CEGUI

extern class CGUI_Impl* g_pGUI;

class CGUI_Impl : public CGUI, public CGUITabList
{
public:
    CGUI_Impl(IDirect3DDevice9* pDevice);
    ~CGUI_Impl();

    bool SetSkin(const std::string& strName);
    void SetBidiEnabled(bool bEnabled);

    void Draw();
    void Invalidate();
    void Restore();

    void DrawMouseCursor();

    void ProcessMouseInput(CGUIMouseInput eMouseInput, unsigned long ulX = 0, unsigned long ulY = 0, CGUIMouseButton eMouseButton = NoButton);
    void ProcessKeyboardInput(unsigned long ulKey, bool bIsDown);
    void ProcessCharacter(unsigned long ulCharacter);

    //
    bool                 GetGUIInputEnabled();
    void                 SetGUIInputMode(eInputMode a_eMode);
    eInputMode           GetGUIInputMode();
    static CEGUI::String GetUTFString(const char* szInput);
    static CEGUI::String GetUTFString(const std::string& strInput);
    static CEGUI::String GetUTFString(const CEGUI::String& strInput);            // Not defined

    //
    CGUIMessageBox* CreateMessageBox(const char* szTitle, const char* szMessage, unsigned int uiFlags);

    CGUIButton* CreateButton(CGUIElement* pParent = nullptr, const char* szCaption = "");
    CGUIButton* CreateButton(CGUITab* pParent = nullptr, const char* szCaption = "");

    CGUICheckBox* CreateCheckBox(CGUIElement* pParent = nullptr, const char* szCaption = "", bool bChecked = false);
    CGUICheckBox* CreateCheckBox(CGUITab* pParent = nullptr, const char* szCaption = "", bool bChecked = false);

    CGUIRadioButton* CreateRadioButton(CGUIElement* pParent = nullptr, const char* szCaption = "");
    CGUIRadioButton* CreateRadioButton(CGUITab* pParent = nullptr, const char* szCaption = "");

    CGUIEdit* CreateEdit(CGUIElement* pParent = nullptr);
    CGUIEdit* CreateEdit(CGUITab* pParent = nullptr);

    CGUIGridList* CreateGridList(CGUIElement* pParent = nullptr, bool bFrame = true);
    CGUIGridList* CreateGridList(CGUITab* pParent = nullptr, bool bFrame = true);

    CGUILabel* CreateLabel(CGUIElement* pParent, const std::string& strCaption = "");
    CGUILabel* CreateLabel(CGUITab* pParent, const std::string& strCaption = "");
    CGUILabel* CreateLabel(const std::string& strCaption = "");

    CGUIProgressBar* CreateProgressBar(CGUIElement* pParent);
    CGUIProgressBar* CreateProgressBar(CGUITab* pParent);

    CGUIMemo* CreateMemo(CGUIElement* pParent = nullptr);
    CGUIMemo* CreateMemo(CGUITab* pParent = nullptr);

    CGUIStaticImage* CreateStaticImage(CGUIElement* pParent);
    CGUIStaticImage* CreateStaticImage(CGUITab* pParent);
    CGUIStaticImage* CreateStaticImage(CGUIGridList* pParent);
    CGUIStaticImage* CreateStaticImage();

    CGUITabPanel* CreateTabPanel(CGUIElement* pParent);
    CGUITabPanel* CreateTabPanel(CGUITab* pParent);
    CGUITabPanel* CreateTabPanel();

    CGUIScrollPane* CreateScrollPane(CGUIElement* pParent);
    CGUIScrollPane* CreateScrollPane(CGUITab* pParent);
    CGUIScrollPane* CreateScrollPane();

    CGUIScrollBar* CreateScrollBar(bool bHorizontal, CGUIElement* pParent = nullptr);
    CGUIScrollBar* CreateScrollBar(bool bHorizontal, CGUITab* pParent = nullptr);

    CGUIComboBox* CreateComboBox(CGUIElement* pParent = nullptr, const char* szCaption = "");
    CGUIComboBox* CreateComboBox(CGUIComboBox* pParent = nullptr, const char* szCaption = "");

    CGUIWebBrowser* CreateWebBrowser(CGUIElement* pParent = nullptr);
    CGUIWebBrowser* CreateWebBrowser(CGUITab* pParent = nullptr);

    CGUIWindow* CreateWnd(CGUIElement* pParent = nullptr, const char* szCaption = "");
    //

    CGUITexture* CreateTexture();
    CGUIFont*    CreateFnt(const std::string& strFontName, const std::string& strFontFile,
                           unsigned int uSize = 8, unsigned int uFlags = 0, bool bAutoScale = false);

    void        SetCursorEnabled(bool bEnabled);
    bool        IsCursorEnabled();
    void        SetCursorAlpha(float fAlpha, bool bOnlyCurrentServer = false);
    void        SetCurrentServerCursorAlpha(float fAlpha);
    float       GetCurrentServerCursorAlpha();
    eCursorType GetCursorType();

    void                    AddChild(CGUIElement_Impl* pChild);
    CEGUI::FontManager*     GetFontManager() const { return m_pFontManager; }
    CEGUI::ImagesetManager* GetImageSetManager() const { return m_pImageSetManager; }
    CEGUI::Renderer*        GetRenderer() const { return m_pRenderer; }
    CEGUI::System*          GetGUISystem() const { return m_pSystem; }
    CEGUI::SchemeManager*   GetSchemeManager() const { return m_pSchemeManager; }
    CEGUI::WindowManager*   GetWindowManager() const { return m_pWindowManager; }
    void                    GetUniqueName(char* pBuf);
    CEGUI::Window*          GetMasterWindow(CEGUI::Window* Window);

    CVector2D GetResolution();
    void      SetResolution(float fWidth, float fHeight);

    CGUIFont* GetDefaultFont() const { return m_pDefaultFont; }
    CGUIFont* GetSmallFont() const { return m_pSmallFont; }
    CGUIFont* GetBoldFont() const { return m_pBoldFont; }
    CGUIFont* GetClearFont() const { return m_pClearFont; }
    CGUIFont* GetSAHeaderFont() const { return m_pSAHeaderFont; }
    CGUIFont* GetSAGothicFont() const { return m_pSAGothicFont; }
    CGUIFont* GetSansFont() const { return m_pSansFont; }
    bool      IsFontPresent(const char* szFont) { return m_pFontManager->isFontPresent(szFont); }

    float GetTextExtent(const char* szText, const char* szFont = "default-normal");
    float GetMaxTextExtent(SString strFont, SString arg, ...);

    const SString& GetGuiWorkingDirectory() const;
    void           SetDefaultGuiWorkingDirectory(const SString& strDir);
    void           PushGuiWorkingDirectory(const SString& strDir);
    void           PopGuiWorkingDirectory(const SString& strDirCheck = "");

    void SetCharacterKeyHandler(eInputChannel channel, const GUI_CALLBACK_KEY& Callback)
    {
        CHECK_CHANNEL(channel);
        m_CharacterKeyHandlers[channel] = Callback;
    }
    void SetKeyDownHandler(eInputChannel channel, const GUI_CALLBACK_KEY& Callback)
    {
        CHECK_CHANNEL(channel);
        m_KeyDownHandlers[channel] = Callback;
    }
    void SetMouseClickHandler(eInputChannel channel, const GUI_CALLBACK_MOUSE& Callback)
    {
        CHECK_CHANNEL(channel);
        m_MouseClickHandlers[channel] = Callback;
    }
    void SetMouseDoubleClickHandler(eInputChannel channel, const GUI_CALLBACK_MOUSE& Callback)
    {
        CHECK_CHANNEL(channel);
        m_MouseDoubleClickHandlers[channel] = Callback;
    }
    void SetMouseButtonDownHandler(eInputChannel channel, const GUI_CALLBACK_MOUSE& Callback)
    {
        CHECK_CHANNEL(channel);
        m_MouseButtonDownHandlers[channel] = Callback;
    }
    void SetMouseButtonUpHandler(eInputChannel channel, const GUI_CALLBACK_MOUSE& Callback)
    {
        CHECK_CHANNEL(channel);
        m_MouseButtonUpHandlers[channel] = Callback;
    }
    void SetMouseMoveHandler(eInputChannel channel, const GUI_CALLBACK_MOUSE& Callback)
    {
        CHECK_CHANNEL(channel);
        m_MouseMoveHandlers[channel] = Callback;
    }
    void SetMouseEnterHandler(eInputChannel channel, const GUI_CALLBACK_MOUSE& Callback)
    {
        CHECK_CHANNEL(channel);
        m_MouseEnterHandlers[channel] = Callback;
    }
    void SetMouseLeaveHandler(eInputChannel channel, const GUI_CALLBACK_MOUSE& Callback)
    {
        CHECK_CHANNEL(channel);
        m_MouseLeaveHandlers[channel] = Callback;
    }
    void SetMouseWheelHandler(eInputChannel channel, const GUI_CALLBACK_MOUSE& Callback)
    {
        CHECK_CHANNEL(channel);
        m_MouseWheelHandlers[channel] = Callback;
    }
    void SetMovedHandler(eInputChannel channel, const GUI_CALLBACK& Callback)
    {
        CHECK_CHANNEL(channel);
        m_MovedHandlers[channel] = Callback;
    }
    void SetSizedHandler(eInputChannel channel, const GUI_CALLBACK& Callback)
    {
        CHECK_CHANNEL(channel);
        m_SizedHandlers[channel] = Callback;
    }
    void SetFocusGainedHandler(eInputChannel channel, const GUI_CALLBACK_FOCUS& Callback)
    {
        CHECK_CHANNEL(channel);
        m_FocusGainedHandlers[channel] = Callback;
    }
    void SetFocusLostHandler(eInputChannel channel, const GUI_CALLBACK_FOCUS& Callback)
    {
        CHECK_CHANNEL(channel);
        m_FocusLostHandlers[channel] = Callback;
    }

    void SelectInputHandlers(eInputChannel channel)
    {
        CHECK_CHANNEL(channel);
        m_Channel = channel;
    }
    void ClearInputHandlers(eInputChannel channel);
    void ClearSystemKeys();

    bool Event_CharacterKey(const CEGUI::EventArgs& e);
    bool Event_KeyDown(const CEGUI::EventArgs& e);
    bool Event_MouseClick(const CEGUI::EventArgs& e);
    bool Event_MouseDoubleClick(const CEGUI::EventArgs& e);
    bool Event_MouseButtonDown(const CEGUI::EventArgs& e);
    bool Event_MouseButtonUp(const CEGUI::EventArgs& e);
    bool Event_MouseWheel(const CEGUI::EventArgs& e);
    bool Event_MouseMove(const CEGUI::EventArgs& e);
    bool Event_MouseEnter(const CEGUI::EventArgs& e);
    bool Event_MouseLeave(const CEGUI::EventArgs& e);
    bool Event_Moved(const CEGUI::EventArgs& e);
    bool Event_Sized(const CEGUI::EventArgs& e);
    bool Event_RedrawRequested(const CEGUI::EventArgs& e);
    bool Event_FocusGained(const CEGUI::EventArgs& e);
    bool Event_FocusLost(const CEGUI::EventArgs& e);

    void AddToRedrawQueue(CGUIElement* pWindow);
    void RemoveFromRedrawQueue(CGUIElement* pWindow);

    void        CleanDeadPool();
    CGUIWindow* LoadLayout(CGUIElement* pParent, const SString& strFilename);
    bool        LoadImageset(const SString& strFilename);

private:
    CGUIButton*      _CreateButton(CGUIElement_Impl* pParent = nullptr, const char* szCaption = "");
    CGUICheckBox*    _CreateCheckBox(CGUIElement_Impl* pParent = nullptr, const char* szCaption = "", bool bChecked = false);
    CGUIRadioButton* _CreateRadioButton(CGUIElement_Impl* pParent = nullptr, const char* szCaption = "");
    CGUIEdit*        _CreateEdit(CGUIElement_Impl* pParent = nullptr);
    CGUIGridList*    _CreateGridList(CGUIElement_Impl* pParent = nullptr, bool bFrame = true);
    CGUILabel*       _CreateLabel(CGUIElement_Impl* pParent = nullptr, const std::string& strCaption = "");
    CGUIProgressBar* _CreateProgressBar(CGUIElement_Impl* pParent = nullptr);
    CGUIMemo*        _CreateMemo(CGUIElement_Impl* pParent = nullptr);
    CGUIStaticImage* _CreateStaticImage(CGUIElement_Impl* pParent = nullptr);
    CGUITabPanel*    _CreateTabPanel(CGUIElement_Impl* pParent = nullptr);
    CGUIScrollPane*  _CreateScrollPane(CGUIElement_Impl* pParent = nullptr);
    CGUIScrollBar*   _CreateScrollBar(bool bHorizontal, CGUIElement_Impl* pParent = nullptr);
    CGUIComboBox*    _CreateComboBox(CGUIElement_Impl* pParent = nullptr, const char* szCaption = "");
    CGUIWebBrowser*  _CreateWebBrowser(CGUIElement_Impl* pParent = nullptr);

    void      SubscribeToMouseEvents();
    CGUIFont* CreateFntFromWinFont(const std::string& strFontName, const std::string& strFontWinReg, const std::string& strFontWinFile,
                                   unsigned int uSize = 8, unsigned int uFlags = 0, bool bAutoScale = false);
    void      ApplyGuiWorkingDirectory();

    CEGUI::Renderer*        m_pRenderer;
    CEGUI::System*          m_pSystem;
    CEGUI::FontManager*     m_pFontManager;
    CEGUI::ImagesetManager* m_pImageSetManager;
    CEGUI::SchemeManager*   m_pSchemeManager;
    CEGUI::WindowManager*   m_pWindowManager;

    CEGUI::DefaultWindow* m_pTop;
    const CEGUI::Image*   m_pCursor;
    float                 m_fCurrentServerCursorAlpha;

    CGUIFont* m_pDefaultFont;
    CGUIFont* m_pSmallFont;
    CGUIFont* m_pBoldFont;
    CGUIFont* m_pClearFont;
    CGUIFont* m_pSAHeaderFont;
    CGUIFont* m_pSAGothicFont;
    CGUIFont* m_pSansFont;
    CGUIFont* m_pUniFont;

    std::list<CGUIElement*> m_RedrawQueue;

    unsigned long m_ulPreviousUnique;

    eInputMode m_eInputMode;

    GUI_CALLBACK_KEY   m_CharacterKeyHandlers[INPUT_CHANNEL_COUNT];
    GUI_CALLBACK_KEY   m_KeyDownHandlers[INPUT_CHANNEL_COUNT];
    GUI_CALLBACK_MOUSE m_MouseClickHandlers[INPUT_CHANNEL_COUNT];
    GUI_CALLBACK_MOUSE m_MouseDoubleClickHandlers[INPUT_CHANNEL_COUNT];
    GUI_CALLBACK_MOUSE m_MouseButtonDownHandlers[INPUT_CHANNEL_COUNT];
    GUI_CALLBACK_MOUSE m_MouseButtonUpHandlers[INPUT_CHANNEL_COUNT];
    GUI_CALLBACK_MOUSE m_MouseMoveHandlers[INPUT_CHANNEL_COUNT];
    GUI_CALLBACK_MOUSE m_MouseEnterHandlers[INPUT_CHANNEL_COUNT];
    GUI_CALLBACK_MOUSE m_MouseLeaveHandlers[INPUT_CHANNEL_COUNT];
    GUI_CALLBACK_MOUSE m_MouseWheelHandlers[INPUT_CHANNEL_COUNT];
    GUI_CALLBACK       m_MovedHandlers[INPUT_CHANNEL_COUNT];
    GUI_CALLBACK       m_SizedHandlers[INPUT_CHANNEL_COUNT];
    GUI_CALLBACK_FOCUS m_FocusGainedHandlers[INPUT_CHANNEL_COUNT];
    GUI_CALLBACK_FOCUS m_FocusLostHandlers[INPUT_CHANNEL_COUNT];

    eInputChannel m_Channel;

    std::list<SString> m_GuiWorkingDirectoryStack;

    bool          m_HasSchemeLoaded;
    CEGUI::String m_strCurrentSchemeName;
    CElapsedTime  m_RenderOkTimer;
};
