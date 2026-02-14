/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/ib/ibLabelTest.h
 *  PURPOSE:     ib label test library
 *
 *****************************************************************************/

#pragma once

#include <CCore.h>
#include <SharedUtil.Defines.h>

#define COLOR_WHITE 255, 255, 255
#define COLOR_BLACK 0, 0, 0

class ibLabelTest;

class ibLabelTest
{
public:
	ibLabelTest(int iPosX, int iPosY, int iSizeX, int iSizeY, const SString& strText, CGUIElement* pParent, const SString& strFont);
	~ibLabelTest();

	SString      ibGetText();
	ibLabelTest* ibSetText(const SString& strText);

	ibLabelTest* ibColor(uchar ucR = 255, uchar ucG = 255, uchar ucB = 255);
	void         ibGetColor(uchar& ucR, uchar& ucG, uchar& ucB);

	ibLabelTest* ibAlpha(float fAlpha);
	float        ibGetAlpha();

	ibLabelTest* ibFont(const SString& strFont);
	SString      ibGetFont();

	CGUILabel*   ibGetElement();
	CGUIElement* ibGetParent();

	bool         IsVisible();
	ibLabelTest* SetVisible(bool bVisible);

	// Other
	ibLabelTest* ibApplyAlpha(uchar ucR, uchar ucG, uchar ucB, float fAlpha);

private:
	CGUI*        m_pGUI;
	CGUILabel*   m_pElement;
	CGUIElement* m_pParent;
};

ibLabelTest* ibCreateLabel(int iPosX, int iPosY, int iSizeX, int iSizeY, const SString& strText, CGUIElement* pParent, const SString& strFont);