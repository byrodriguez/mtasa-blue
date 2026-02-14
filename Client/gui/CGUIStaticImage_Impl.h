/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto v1.0
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        gui/CGUIStaticImage_Impl.h
 *  PURPOSE:     Static image widget class
 *
 *  Multi Theft Auto is available from http://www.multitheftauto.com/
 *
 *****************************************************************************/

#pragma once

#include <gui/CGUIStaticImage.h>
#include "CGUITexture_Impl.h"

class CGUITexture;
class CGUITexture_Impl;

class CGUIStaticImage_Impl : public CGUIStaticImage, public CGUIElement_Impl, public CGUITabList
{
public:
    CGUIStaticImage_Impl(CGUIElement* pParent = nullptr);
    ~CGUIStaticImage_Impl();

    bool LoadFromFile(const char* szFilename);
    bool LoadFromTexture(CGUITexture* pTexture);
    bool GetNativeSize(CVector2D& vecSize);
    void Clear();

    void SetFrameEnabled(bool bFrameEnabled);
    bool IsFrameEnabled();

    void SetImageColor(unsigned char ucR, unsigned char ucG, unsigned char ucB, unsigned char ucAlpha = 255);
    void SetImageColor(float fR, float fG, float fB, float fAlpha = 1);

    CVector2D GetTextureSize();

    CEGUI::Image* GetDirectImage();

    void Render();

    eCGUIType GetType() { return CGUI_STATICIMAGE; }

private:
    bool                    m_bCreatedTexture;
    CGUITexture_Impl*       m_pTexture;
    CEGUI::ImagesetManager* m_pImagesetManager;
    CEGUI::Imageset*        m_pImageset;
    const CEGUI::Image*     m_pImage;

    #include "CGUIElement_Inc.h"
};
