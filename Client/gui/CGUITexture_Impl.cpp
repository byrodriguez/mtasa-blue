/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto v1.0
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        gui/CGUITexture_Impl.cpp
 *  PURPOSE:     Texture handling class
 *
 *  Multi Theft Auto is available from http://www.multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"

CGUITexture_Impl::CGUITexture_Impl()
{
    // Save the renderer
    m_pRenderer = g_pGUI->GetRenderer();

    // Create the texture
    m_pTexture = m_pRenderer->createTexture();
}

CGUITexture_Impl::~CGUITexture_Impl()
{
    if (m_pTexture)
        m_pRenderer->destroyTexture(m_pTexture);
}

bool CGUITexture_Impl::LoadFromFile(const char* szFilename)
{
    OutputDebugStringA(szFilename);
    OutputDebugStringA("\n");
    try
    {
        m_pTexture->loadFromFile(szFilename, "");
    }
    catch (...)
    {
        return false;
    }

    // ВАЖНО: если текстура пустая - считать что ошибка
    if (!m_pTexture || m_pTexture->getWidth() == 0 || m_pTexture->getHeight() == 0)
        return false;

    return true;
}


void CGUITexture_Impl::LoadFromMemory(const void* pBuffer, unsigned int uiWidth, unsigned int uiHeight)
{
    m_pTexture->loadFromMemory(pBuffer, uiWidth, uiHeight);
}

void CGUITexture_Impl::Clear()
{
    // Destroy the previous texture and recreate it (empty)
    m_pRenderer->destroyTexture(m_pTexture);
    m_pTexture = m_pRenderer->createTexture();
}

CEGUI::Texture* CGUITexture_Impl::GetTexture()
{
    return m_pTexture;
}

void CGUITexture_Impl::SetTexture(CEGUI::Texture* pTexture)
{
    m_pTexture = pTexture;
}

LPDIRECT3DTEXTURE9 CGUITexture_Impl::GetD3DTexture()
{
    return reinterpret_cast<CEGUI::DirectX9Texture*>(m_pTexture)->getD3DTexture();
}

void CGUITexture_Impl::CreateTexture(unsigned int width, unsigned int height)
{
    return reinterpret_cast<CEGUI::DirectX9Texture*>(m_pTexture)->createRenderTarget(width, height);
}
