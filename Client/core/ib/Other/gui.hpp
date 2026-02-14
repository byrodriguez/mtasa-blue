/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/ib/Other/gui.hpp
 *  PURPOSE:     gui library
 *
 *****************************************************************************/

#include <CCore.h>

class StaticGUI;

class StaticGUI
{
public:
	static CGUIWindow* GUICreateWindow(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strCaption,
		                               CGUIElement* pParent = nullptr, bool bRelative = false)
	{
		auto pWindow = g_pCore->GetGUI()->CreateWnd(nullptr, strCaption.empty() ? "" : strCaption.c_str());

		pWindow->SetPosition(CVector2D(fPosX, fPosY), bRelative);
		pWindow->SetSize(CVector2D(fSizeX, fSizeY), bRelative);

		pWindow->SetSizingEnabled(false);
		pWindow->SetCloseButtonEnabled(true);
		pWindow->SetAlwaysOnTop(true);

		pWindow->SetParent(pParent ? pParent : nullptr);

		return pWindow;
	}

	static CGUIWindow* GUICreateWindow(const CVector2D& vecPosition, const CVector2D& vecSize, const std::string& strCaption,
		                               CGUIElement* pParent = nullptr, bool bRelative = false)
	{
		return GUICreateWindow(vecPosition.fX, vecPosition.fY, vecSize.fX, vecSize.fY, strCaption, pParent, bRelative);
	}
};

CGUIWindow* guiCreateWindow(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strCaption, CGUIElement* pParent = nullptr,
	                        bool bRelative = false)
{
	return StaticGUI::GUICreateWindow(fPosX, fPosY, fSizeX, fSizeY, strCaption, pParent, bRelative);
}

CGUIWindow* guiCreateWindow(const CVector2D& vecPosition, const CVector2D& vecSize, const std::string& strCaption, CGUIElement* pParent = nullptr,
	                        bool bRelative = false)
{
	return StaticGUI::GUICreateWindow(vecPosition, vecSize, strCaption, pParent, bRelative);
}