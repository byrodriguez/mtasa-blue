/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/ib/Other/dx.h
 *  PURPOSE:     dx draw library
 *
 *****************************************************************************/

#include "CCore.h"

#define _SCREEN_X g_pCore->GetGUI()->GetResolution().fX
#define _SCREEN_Y g_pCore->GetGUI()->GetResolution().fY

typedef CGUIStaticImage DXImage;
typedef CGUIElement     DXElement;

class ibDrawDX9;

class ibDrawDX9
{
public:
	static bool DXLoadImage(DXImage* pElement, const std::string& strFilePath);
};

bool dxLoadImage(DXImage* pElement, const std::string& strFilePath);

DXImage* dxCreateImage();