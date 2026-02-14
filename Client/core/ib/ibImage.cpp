/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/ib/ibImageTest.cpp
 *  PURPOSE:     ib test images library
 *
 *****************************************************************************/

#include "StdInc.h"
#include "ibImage.h"

ibImageTest::ibImageTest(float fPosX, float fPosY, float fSizeX, float fSizeY, const char* szFilePath, CGUIElement* pParent,
	                     bool bAlwaysOnTop)
{
	m_pElement = g_pCore->GetGUI()->CreateStaticImage();
	
	LoadFile(szFilePath);
	SetPosition(CVector2D(fPosX, fPosY));
	SetSize(CVector2D(fSizeX, fSizeY));
	SetInheritsAlpha(true);
	SetZOrderingEnabled(false);
	SetAlwaysOnTop(bAlwaysOnTop);

	m_pParent = pParent;
	if (m_pParent)
	{
		m_pElement->SetParent(m_pParent);
	}
	//if (pParent)
	///{
	//	SetParent(pParent);
	//}
}

ibImageTest::~ibImageTest()
{
	delete m_pElement;
	m_pParent = nullptr;
	m_strFilePath.clear();
}

DXImage* ibImageTest::GetElement()
{
	return m_pElement;
}

CGUIElement* ibImageTest::GetParent()
{
	return m_pParent;
}

ibImageTest* ibImageTest::SetParent(CGUIElement* pParent)
{
	if (!pParent || !m_pElement)
		return this;

	m_pParent = pParent;
	m_pElement->SetParent(m_pParent);
	return this;
}

ibImageTest* ibImageTest::SetParent(ibImageTest* pParent)
{
	if (!pParent)
		return this;

	return SetParent(pParent->GetElement());
}

ibImageTest* ibImageTest::SetPosition(CVector2D vecPosition, bool bRelative)
{
	if (!m_pElement)
		return this;

	m_pElement->SetPosition(vecPosition, bRelative);
	return this;
}

CVector2D ibImageTest::GetPosition(bool bRelative)
{
	if (!m_pElement)
		return CVector2D();

	return m_pElement->GetPosition(bRelative);
}

ibImageTest* ibImageTest::SetSize(CVector2D vecSize, bool bRelative)
{
	if (!m_pElement)
		return this;

	m_pElement->SetSize(vecSize, bRelative);
	return this;
}

CVector2D ibImageTest::GetSize(bool bRelative)
{
	if (!m_pElement)
		return CVector2D();

	return m_pElement->GetSize(bRelative);
}

bool ibImageTest::IsVisible()
{
	if (!m_pElement)
		return false;

	return m_pElement->IsVisible();
}

ibImageTest* ibImageTest::SetVisible(bool bVisible)
{
	if (!m_pElement)
		return this;

	m_pElement->SetVisible(bVisible);
	return this;
}

bool ibImageTest::IsAlwaysOnTop()
{
	if (!m_pElement)
		return false;

	return m_pElement->IsAlwaysOnTop();
}

ibImageTest* ibImageTest::SetAlwaysOnTop(bool bAlwaysOnTop)
{
	if (!m_pElement)
		return this;

	m_pElement->SetAlwaysOnTop(bAlwaysOnTop);
	return this;
}

bool ibImageTest::IsZOrderingEnabled()
{
	if (!m_pElement)
		return false;

	return m_pElement->IsZOrderingEnabled();
}

ibImageTest* ibImageTest::SetZOrderingEnabled(bool bZOrderingEnabled)
{
	if (!m_pElement)
		return this;

	m_pElement->SetZOrderingEnabled(bZOrderingEnabled);
	return this;
}

bool ibImageTest::IsInheritsAlpha()
{
	if (!m_pElement)
		return false;

	return m_pElement->GetInheritsAlpha();
}

ibImageTest* ibImageTest::SetInheritsAlpha(bool bInheritsAlpha)
{
	if (!m_pElement)
		return this;

	m_pElement->SetInheritsAlpha(bInheritsAlpha);
	return this;
}

ibImageTest* ibImageTest::Center()
{
	if (!m_pElement)
		return this;

	if (m_pParent)
	{
		const auto& vecParentSize = m_pParent->GetSize();
		const auto& vecSize = GetSize();
		SetPosition(CVector2D(vecParentSize.fX / 2 - (vecSize.fX / 2), vecParentSize.fY / 2 - (vecSize.fY / 2)));
	}
	else
	{
		const auto& vecSize = GetSize();
		SetPosition(CVector2D(_SCREEN_X / 2 - (vecSize.fX / 2), _SCREEN_Y / 2 - (vecSize.fY / 2)));
	}

	return this;
}

ibImageTest* ibImageTest::AutoSize()
{
	if (!m_pElement)
		return this;

	return SetSize(m_pElement->GetTextureSize());
}

ibImageTest* ibImageTest::SetAlpha(float fAlpha)
{
	if (!m_pElement)
		return this;

	m_pElement->SetAlpha(fAlpha);
	return this;
}

ibImageTest* ibImageTest::ibAlpha(float fAlpha)
{
	return SetAlpha(fAlpha);
}

float ibImageTest::GetAlpha()
{
	if (!m_pElement)
		return 0;

	return m_pElement->GetAlpha();
}

bool ibImageTest::LoadFile(const std::string& strFilePath)
{
	if (!m_pElement)
		return false;

	m_strFilePath = strFilePath;
	return dxLoadImage(m_pElement, m_strFilePath);
}

std::string ibImageTest::GetFilePath()
{
	return !m_strFilePath.empty() ? m_strFilePath : "FAILED";
}

ibImageTest* ibImageTest::Reset()
{
	const auto& vecPosition = GetPosition();
	const auto& vecSize = GetSize();
	const bool  bInheritsAlpha = IsInheritsAlpha();
	const bool  bZOrderingEnabled = IsZOrderingEnabled();
	const bool  bAlwaysOnTop = IsAlwaysOnTop();
	const auto  pParent = GetParent();

	SAFE_DELETE(m_pElement);

	m_pElement = dxCreateImage();
	LoadFile(GetFilePath());
	SetPosition(vecPosition);
	SetSize(vecSize);
	SetInheritsAlpha(bInheritsAlpha);
	SetZOrderingEnabled(bZOrderingEnabled);
	SetAlwaysOnTop(bAlwaysOnTop);
	SetParent(pParent);
	
	return this;
}

ibImageTest* ibCreateImage(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strFilePath, CGUIElement* pParent,
	                       bool bAlwaysOnTop)
{
	return new ibImageTest(fPosX, fPosY, fSizeX, fSizeY, strFilePath.c_str(), pParent, bAlwaysOnTop);
}

DXImage* ibCreateImage(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strFilePath, bool bOutElement,
	                   CGUIElement* pParent, bool bAlwaysOnTop)
{
	auto pImage = ibCreateImage(fPosX, fPosY, fSizeX, fSizeY, strFilePath.c_str(), pParent, bAlwaysOnTop);
	return pImage->GetElement();
}

void RemovePopupWindow(DXImage*& pElement)
{
	SAFE_DELETE(pElement);
}

DXImage* m_pPopupWindow[1];

bool DestroyPopupWindow(bool bDeleteElement)
{
	DXImage* pPopupWindow = nullptr;
	for (auto& item : m_pPopupWindow)
	{
		if (item)
		{
			if (item->IsVisible())
			{
				pPopupWindow = item;
				break;
			}
		}
	}

	if (!pPopupWindow)
		return false;

	bDeleteElement ? RemovePopupWindow(pPopupWindow) : pPopupWindow->SetVisible(false);

	return !pPopupWindow || (pPopupWindow ? !pPopupWindow->IsVisible() : !pPopupWindow);
}

DXImage* CreatePopupWindow(bool bVisibleDefault)
{
	DestroyPopupWindow();

	/*
	const auto pGUI = g_pCore->GetGUI();
	if (!pGUI)
		return nullptr;

	auto pPopupWindow = pGUI->CreateStaticImage();
	m_pPopupWindow[NUMELMS(m_pPopupWindow) + 1] = pPopupWindow;

	if (!pPopupWindow)
		return nullptr;

	dxLoadImage(pPopupWindow, "colors\\popup_window.png");
	pPopupWindow->SetSize(CVector2D(_SCREEN_X, _SCREEN_Y));

	pPopupWindow->SetZOrderingEnabled(false);
	pPopupWindow->SetAlwaysOnTop(true);

	pPopupWindow->SetVisible(bVisibleDefault);

	pPopupWindow->SetAlpha(0.784f);
	*/

	auto pImage = ibCreateImage(0, 0, _SCREEN_X, _SCREEN_Y, xorstr_("colors\\popup_window.png"))->ibAlpha(0)->SetVisible(bVisibleDefault);
	auto pPopupWindow = pImage->GetElement();
	m_pPopupWindow[NUMELMS(m_pPopupWindow) + 1] = pPopupWindow;
	return ibCreateArea(0, 0, 1024, 720, pPopupWindow)->Center()->GetElement();
}

ibArea::ibArea(float fPosX, float fPosY, float fSizeX, float fSizeY, DXElement* pParent)
{
	m_pElement = dxCreateImage();

	m_pElement->SetPosition(CVector2D(fPosX, fPosY));
	m_pElement->SetSize(CVector2D(fSizeX, fSizeX));
	m_pElement->SetZOrderingEnabled(false);
	SetParent(pParent);
}

ibArea::~ibArea()
{
	delete m_pElement;
}

ibArea* ibArea::SetParent(DXElement* pParent)
{
	if (!m_pElement)
		return this;

	m_pParent = pParent ? pParent : nullptr;
	m_pElement->SetParent(m_pParent);

	return this;
}

DXElement* ibArea::GetParent()
{
	if (!m_pElement)
		return nullptr;

	return m_pElement->GetParent();
}

ibArea* ibArea::Center()
{
	if (!m_pElement)
		return this;

	if (m_pParent)
	{
		const auto& vecParentSize = m_pParent->GetSize();
		const auto& vecSize = m_pElement->GetSize();
		m_pElement->SetPosition(CVector2D(vecParentSize.fX / 2.0f - (vecSize.fX / 2.0f), vecParentSize.fY / 2.0f - (vecSize.fY / 2.0f)));
	}
	else
	{
		const auto& vecSize = m_pElement->GetSize();
		m_pElement->SetPosition(CVector2D(_SCREEN_X / 2.0f - (vecSize.fX / 2.0f), _SCREEN_Y / 2.0f - (vecSize.fY / 2.0f)));
	}

	return this;
}

DXImage* ibArea::GetElement()
{
	return m_pElement;
}

ibArea* ibCreateArea(float fPosX, float fPosY, float fSizeX, float fSizeY, DXElement* pParent)
{
	return new ibArea(fPosX, fPosY, fSizeX, fSizeY, pParent);
}