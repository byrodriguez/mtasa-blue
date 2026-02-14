/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/ib/ibLabelTest.cpp
 *  PURPOSE:     ib label test library
 *
 *****************************************************************************/

#include "StdInc.h"
#include "ibLabel.h"

ibLabelTest::ibLabelTest(int iPosX, int iPosY, int iSizeX, int iSizeY, const SString& strText, CGUIElement* pParent, const SString& strFont)
{
	m_pGUI = g_pCore->GetGUI();
	m_pParent = pParent;

	if (m_pParent)
		m_pElement = m_pGUI->CreateLabel(m_pParent);
	else
		m_pElement = m_pGUI->CreateLabel();

	if (m_pElement)
	{
		m_pElement->SetPosition(CVector2D(static_cast<float>(iPosX), static_cast<float>(iPosY)));
		m_pElement->SetSize(CVector2D(static_cast<float>(iSizeX), static_cast<float>(iSizeY)));

		m_pElement->SetText(strText);
		m_pElement->SetFont(strFont);

		m_pElement->SetHorizontalAlign(CGUI_ALIGN_LEFT);
	}
}

ibLabelTest::~ibLabelTest()
{
	m_pGUI = nullptr;
	m_pElement = nullptr;
	m_pParent = nullptr;
}

SString ibLabelTest::ibGetText()
{
	if (!m_pElement)
		return SString();

	return m_pElement->GetText();
}

ibLabelTest* ibLabelTest::ibSetText(const SString& strText)
{
	if (!m_pElement)
		return this;

	m_pElement->SetText(strText);

	return this;
}

ibLabelTest* ibLabelTest::ibColor(uchar ucR, uchar ucG, uchar ucB)
{
	if (!m_pElement)
		return this;

	m_pElement->SetTextColor(CGUIColor(ucR, ucG, ucB));
	return this;
}

void ibLabelTest::ibGetColor(uchar& ucR, uchar& ucG, uchar& ucB)
{
	if (!m_pElement)
		return;
	
	const auto& Color = m_pElement->GetTextColor();

	ucR = Color.R;
	ucG = Color.G;
	ucB = Color.B;
}

ibLabelTest* ibLabelTest::ibAlpha(float fAlpha)
{
	if (!m_pElement)
		return this;

	m_pElement->SetAlpha(fAlpha);
	return this;
}

float ibLabelTest::ibGetAlpha()
{
	if (!m_pElement)
		return 0.0f;

	return m_pElement->GetAlpha();
}

ibLabelTest* ibLabelTest::ibApplyAlpha(uchar ucR, uchar ucG, uchar ucB, float fAlpha)
{
	if (!m_pElement)
		return this;

	ibColor(ucR, ucG, ucB);
	ibAlpha(fAlpha);
	return this;
}

ibLabelTest* ibLabelTest::ibFont(const SString& strFont)
{
	if (!m_pElement)
		return this;

	m_pElement->SetFont(strFont.c_str());
	return this;
}

SString ibLabelTest::ibGetFont()
{
	if (!m_pElement)
		return SString();

	return m_pElement->GetFont();
}

CGUILabel* ibLabelTest::ibGetElement()
{
	return m_pElement;
}

CGUIElement* ibLabelTest::ibGetParent()
{
	return m_pParent;
}

bool ibLabelTest::IsVisible()
{
	if (!m_pElement)
		return false;

	return m_pElement->IsVisible();
}

ibLabelTest* ibLabelTest::SetVisible(bool bVisible)
{
	if (!m_pElement)
		return this;

	m_pElement->SetVisible(bVisible);
	return this;
}

ibLabelTest* ibCreateLabel(int iPosX, int iPosY, int iSizeX, int iSizeY, const SString& strText, CGUIElement* pParent, const SString& strFont)
{
	return new ibLabelTest(iPosX, iPosY, iSizeX, iSizeY, strText, pParent, strFont);
}