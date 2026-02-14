/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto v1.0
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        gui/CGUIButton_Impl.cpp
 *  PURPOSE:     Button widget class
 *
 *  Multi Theft Auto is available from http://www.multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"

#define CGUIBUTTON_NAME "CGUI/Button"

CGUIButton_Impl::CGUIButton_Impl(CGUIElement* pParent, const char* szCaption)
{
    // Get an unique identifier for CEGUI (gah, there's gotta be an another way)
    char szUnique[CGUI_CHAR_SIZE];
    g_pGUI->GetUniqueName(szUnique);

    // Create the window and set default settings
    m_pWindow = g_pGUI->GetWindowManager()->createWindow(CGUIBUTTON_NAME, szUnique);
    m_pWindow->setDestroyedByParent(false);

    m_pWindow->setText(CGUI_Impl::GetUTFString(szCaption));

    m_pWindow->setSize(CEGUI::Absolute, CEGUI::Size(128.0f, 24.0f));
    m_pWindow->setVisible(true);

    // Store the pointer to this CGUI element in the CEGUI element
    m_pWindow->setUserData(reinterpret_cast<void*>(this));

    AddEvents();

    // If a parent is specified, add it to it's children list, if not, add it as a child to the pManager
    if (pParent)
    {
        SetParent(pParent);
    }
    else
    {
        g_pGUI->AddChild(this);
        SetParent(nullptr);
    }
}

CGUIButton_Impl::~CGUIButton_Impl()
{
    DestroyElement();
}
