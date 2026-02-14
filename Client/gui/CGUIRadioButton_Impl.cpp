/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto v1.0
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        gui/CGUIRadioButton_Impl.cpp
 *  PURPOSE:     Radio button widget class
 *
 *  Multi Theft Auto is available from http://www.multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"

#define CGUIRADIOBUTTON_NAME "CGUI/RadioButton"

CGUIRadioButton_Impl::CGUIRadioButton_Impl(CGUIElement* pParent, const char* szCaption)
{
    // Get an unique identifier for CEGUI (gah, there's gotta be an another way)
    char szUnique[CGUI_CHAR_SIZE];
    g_pGUI->GetUniqueName(szUnique);

    // Create the window and set default settings
    m_pWindow = g_pGUI->GetWindowManager()->createWindow(CGUIRADIOBUTTON_NAME, szUnique);
    m_pWindow->setDestroyedByParent(false);

    m_pWindow->setText(CGUI_Impl::GetUTFString(szCaption));

    m_pWindow->setSize(CEGUI::Absolute, CEGUI::Size(128.0f, 16.0f));
    m_pWindow->setVisible(true);

    // Store the pointer to this CGUI element in the CEGUI element
    m_pWindow->setUserData(reinterpret_cast<void*>(this));

    // Register our events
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

CGUIRadioButton_Impl::~CGUIRadioButton_Impl()
{
    DestroyElement();
}

void CGUIRadioButton_Impl::SetSelected(bool bChecked)
{
    reinterpret_cast<CEGUI::RadioButton*>(m_pWindow)->setSelected(bChecked);
}

bool CGUIRadioButton_Impl::GetSelected()
{
    return reinterpret_cast<CEGUI::RadioButton*>(m_pWindow)->isSelected();
}
