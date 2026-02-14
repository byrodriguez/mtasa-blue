/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto v1.0
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        gui/CGUIStaticImage_Impl.cpp
 *  PURPOSE:     Static image widget class
 *
 *  Multi Theft Auto is available from http://www.multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"

#define CGUISTATICIMAGE_NAME "CGUI/StaticImage"

CGUIStaticImage_Impl::CGUIStaticImage_Impl(CGUIElement* pParent)
{
    m_pWindow = nullptr;

    // Initialize
    m_pImagesetManager = g_pGUI->GetImageSetManager();
    m_pImageset = nullptr;
    m_pImage = nullptr;
    m_pTexture = nullptr;
    m_bCreatedTexture = false;

    // Get an unique identifier for CEGUI
    char szUnique[CGUI_CHAR_SIZE];
    g_pGUI->GetUniqueName(szUnique);

    // Create the control and set default properties
    m_pWindow = g_pGUI->GetWindowManager()->createWindow(CGUISTATICIMAGE_NAME, szUnique);
    m_pWindow->setDestroyedByParent(false);
    m_pWindow->setRect(CEGUI::Relative, CEGUI::Rect(0.0f, 0.0f, 1.0f, 1.0f));
    reinterpret_cast<CEGUI::StaticImage*>(m_pWindow)->setBackgroundEnabled(false);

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

CGUIStaticImage_Impl::~CGUIStaticImage_Impl()
{
    // Clear the image
    Clear();

    DestroyElement();
}

bool CGUIStaticImage_Impl::LoadFromFile(const char* szFilename)
{
    // Load texture
    if (!m_pTexture)
    {
        m_pTexture = new CGUITexture_Impl();
        m_bCreatedTexture = true;
    }

    if (!m_pTexture->LoadFromFile(szFilename))
        return false;

    // Load image
    return LoadFromTexture(m_pTexture);
}

bool CGUIStaticImage_Impl::LoadFromTexture(CGUITexture* pTexture)
{
    if (m_pImageset && m_pImage)
    {
        m_pImageset->undefineAllImages();
    }

    if (m_pTexture && pTexture != m_pTexture)
    {
        if (m_bCreatedTexture)
        {
            delete m_pTexture;
            m_pTexture = nullptr;
            m_bCreatedTexture = false;
        }
    }

    m_pTexture = (CGUITexture_Impl*)pTexture;

    // Get CEGUI texture
    CEGUI::Texture* pCEGUITexture = m_pTexture->GetTexture();

    // Get an unique identifier for CEGUI for the imageset
    char szUnique[CGUI_CHAR_SIZE];
    g_pGUI->GetUniqueName(szUnique);

    // Create an imageset
    if (!m_pImageset)
    {
        while (m_pImagesetManager->isImagesetPresent(szUnique))
            g_pGUI->GetUniqueName(szUnique);
        m_pImageset = m_pImagesetManager->createImageset(szUnique, pCEGUITexture, true);
    }

    // Get an unique identifier for CEGUI for the image
    g_pGUI->GetUniqueName(szUnique);

    if (!pCEGUITexture || pCEGUITexture->getWidth() == 0 || pCEGUITexture->getHeight() == 0)
        return false;


    // Define an image and get its pointer
    m_pImageset->defineImage(szUnique, CEGUI::Point(0, 0), CEGUI::Size(pCEGUITexture->getWidth(), pCEGUITexture->getHeight()), CEGUI::Point(0, 0));
    m_pImage = &m_pImageset->getImage(szUnique);

    // Set the image just loaded as the image to be drawn for the widget
    reinterpret_cast<CEGUI::StaticImage*>(m_pWindow)->setImage(m_pImage);

    // Success
    return true;
}

void CGUIStaticImage_Impl::Clear()
{
    // Stop the control from using it
    reinterpret_cast<CEGUI::StaticImage*>(m_pWindow)->setImage(nullptr);

    // Kill the images
    if (m_pImageset)
    {
        m_pImageset->undefineAllImages();
        m_pImagesetManager->destroyImageset(m_pImageset);
        if (m_bCreatedTexture)
        {
            delete m_pTexture;
            m_pTexture = nullptr;
            m_bCreatedTexture = false;
        }
        m_pImage = nullptr;
        m_pImageset = nullptr;
    }
}

bool CGUIStaticImage_Impl::GetNativeSize(CVector2D& vecSize)
{
    if (m_pTexture)
    {
        if (m_pTexture->GetTexture())
        {
            vecSize.fX = m_pTexture->GetTexture()->getWidth();
            vecSize.fY = m_pTexture->GetTexture()->getHeight();
            return true;
        }
    }
    return false;
}

void CGUIStaticImage_Impl::SetFrameEnabled(bool bFrameEnabled)
{
    reinterpret_cast<CEGUI::StaticImage*>(m_pWindow)->setFrameEnabled(bFrameEnabled);
}

bool CGUIStaticImage_Impl::IsFrameEnabled()
{
    return reinterpret_cast<CEGUI::StaticImage*>(m_pWindow)->isFrameEnabled();
}

CEGUI::Image* CGUIStaticImage_Impl::GetDirectImage()
{
    return const_cast<CEGUI::Image*>(reinterpret_cast<CEGUI::StaticImage*>(m_pWindow)->getImage());
}

void CGUIStaticImage_Impl::Render()
{
    return reinterpret_cast<CEGUI::StaticImage*>(m_pWindow)->render();
}

void CGUIStaticImage_Impl::SetImageColor(unsigned char ucR, unsigned char ucG, unsigned char ucB, unsigned char ucAlpha)
{
    float fR = static_cast<float>(ucR);
    float fG = static_cast<float>(ucG);
    float fB = static_cast<float>(ucB);
    float fAlpha = static_cast<float>(ucAlpha / 255);

    reinterpret_cast<CEGUI::StaticImage*>(m_pWindow)->setImageColours(CEGUI::colour(fR, fG, fB, fAlpha));
}

void CGUIStaticImage_Impl::SetImageColor(float fR, float fG, float fB, float fAlpha)
{
    reinterpret_cast<CEGUI::StaticImage*>(m_pWindow)->setImageColours(CEGUI::colour(fR, fG, fB, fAlpha));
}

CVector2D CGUIStaticImage_Impl::GetTextureSize()
{
    if (m_pTexture)
    {
        if (m_pTexture->GetTexture())
        {
            const auto pTexture = m_pTexture->GetTexture();
            return CVector2D(pTexture->getWidth(), pTexture->getHeight());
        }
    }
    return CVector2D();
}
