/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/ib/ibImageTest.h
 *  PURPOSE:     ib test images library
 *
 *****************************************************************************/

#pragma once

#include <CCore.h>
#include <SharedUtil.Defines.h>
#include "Other/dx.h"

class ibImageTest;

class ibImageTest
{
public:
	ibImageTest(float fPosX, float fPosY, float fSizeX, float fSizeY, const char* szFilePath, CGUIElement* pParent = nullptr,
		        bool bAlwaysOnTop = true);
	~ibImageTest();

	DXImage* GetElement();

	CGUIElement* GetParent();
	ibImageTest* SetParent(CGUIElement* pParent);
	ibImageTest* SetParent(ibImageTest* pParent);

	ibImageTest* SetPosition(CVector2D vecPosition, bool bRelative = false);
	CVector2D    GetPosition(bool bRelative = false);

	ibImageTest* SetSize(CVector2D vecSize, bool bRelative = false);
	CVector2D    GetSize(bool bRelative = false);

	bool         IsVisible();
	ibImageTest* SetVisible(bool bVisible);

	bool         IsAlwaysOnTop();
	ibImageTest* SetAlwaysOnTop(bool bAlwaysOnTop);

	bool         IsZOrderingEnabled();
	ibImageTest* SetZOrderingEnabled(bool bZOrderingEnabled);

	bool         IsInheritsAlpha();
	ibImageTest* SetInheritsAlpha(bool bInheritsAlpha);

	ibImageTest* SetAlpha(float fAlpha);
	ibImageTest* ibAlpha(float fAlpha);
	float        GetAlpha();

	bool        LoadFile(const std::string& strFilePath);
	std::string GetFilePath();

	ibImageTest* Center();
	ibImageTest* AutoSize();

	ibImageTest* Reset();

private:
	DXImage*     m_pElement;
	CGUIElement* m_pParent;
	std::string  m_strFilePath;
};

ibImageTest* ibCreateImage(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strFilePath, CGUIElement* pParent = nullptr, 
	                       bool bAlwaysOnTop = true);
DXImage*     ibCreateImage(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strFilePath, bool bOutElement,
	                       CGUIElement* pParent = nullptr, bool bAlwaysOnTop = true);

// Popup Window
void     RemovePopupWindow(DXImage*& pElement);
bool     DestroyPopupWindow(bool bDeleteElement = false);
DXImage* CreatePopupWindow(bool bVisibleDefault = false);

class ibArea;

class ibArea
{
public:
	ibArea(float fPosX, float fPosY, float fSizeX, float fSizeY, DXElement* pParent = nullptr);
	~ibArea();

	ibArea*    SetParent(DXElement* pParent);
	DXElement* GetParent();

	ibArea* Center();

	DXImage* GetElement();
private:
	DXImage*   m_pElement;
	DXElement* m_pParent;
};

ibArea* ibCreateArea(float fPosX, float fPosY, float fSizeX, float fSizeY, DXElement* pParent = nullptr);