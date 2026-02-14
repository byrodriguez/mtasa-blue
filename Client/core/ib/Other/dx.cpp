/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/ib/ibImageTest.cpp
 *  PURPOSE:     dx draw library
 *
 *****************************************************************************/

#include "StdInc.h"
#include "dx.h"

bool ibDrawDX9::DXLoadImage(DXImage* pElement, const std::string& strFilePath)
{
	if (!pElement || strFilePath.empty())
		return false;

	return pElement->LoadFromFile(std::string("cgui\\images\\" + strFilePath).c_str());
}

bool dxLoadImage(DXImage* pElement, const std::string& strFilePath)
{
	return ibDrawDX9::DXLoadImage(pElement ? pElement : nullptr, strFilePath);
}

DXImage* dxCreateImage()
{
	return g_pCore->GetGUI()->CreateStaticImage();
}