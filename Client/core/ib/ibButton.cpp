/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/ib/ibButton.cpp
 *  PURPOSE:     ib button library
 *
 *****************************************************************************/

#include "StdInc.h"
#include "ibButton.h"

ibButton::ibButton(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strFilePath, const std::string& strFilePathLeave,
	               const std::string& strFilePathEnter, const std::string& strFilePathDown, DXImage*& pButton, DXElement* pParent,
	               GUI_CALLBACK OnClick, GUI_CALLBACK OnLeave, GUI_CALLBACK OnEnter, GUI_CALLBACK OnDown)
{
    m_strFilePath = strFilePath;

    if (strFilePathLeave.empty())
        m_strFilePathLeave = m_strFilePath + "\\i.png";
    else
        m_strFilePathLeave = strFilePathLeave;

    if (strFilePathEnter.empty())
        m_strFilePathEnter = m_strFilePath + "\\h.png";
    else
        m_strFilePathEnter = strFilePathEnter;

    if (strFilePathDown.empty())
        m_strFilePathDown = m_strFilePath + "\\c.png";
    else
        m_strFilePathDown = strFilePathDown;


	m_pElement = g_pCore->GetGUI()->CreateStaticImage(pParent);
	dxLoadImage(m_pElement, m_strFilePathLeave);
	m_pElement->SetPosition(CVector2D(fPosX, fPosY));
	m_pElement->SetSize(CVector2D(fSizeX, fSizeY));

	m_pElement->SetZOrderingEnabled(false);
	m_pElement->SetAlwaysOnTop(true);
	m_pElement->SetInheritsAlpha(true);

	SAVE_ELEMENT(m_pElement, pButton);

	AddEvent(OnClick, OnLeave, OnEnter, OnDown);
}

ibButton::~ibButton()
{
	SAFE_DELETE(m_pElement);

	CLEAR_STRING(m_strFilePath);
	CLEAR_STRING(m_strFilePathLeave);
	CLEAR_STRING(m_strFilePathEnter);
	CLEAR_STRING(m_strFilePathDown);
}

ibButton* ibButton::AddEvent(GUI_CALLBACK OnClick, GUI_CALLBACK OnLeave, GUI_CALLBACK OnEnter, GUI_CALLBACK OnDown)
{
	if (!m_pElement)
		return this;

	if (OnClick)
	{
		m_pElement->SetClickHandler(OnClick);
	}

	m_pElement->SetMouseLeaveHandler(OnLeave ? OnLeave : GUI_CALLBACK(&ibButton::OnLeaveButton, this));
	m_pElement->SetMouseEnterHandler(OnEnter ? OnEnter : GUI_CALLBACK(&ibButton::OnEnterButton, this));
	m_pElement->SetMouseButtonDownHandler(OnDown ? OnDown : GUI_CALLBACK(&ibButton::OnDownButton, this));

	return this;
}

bool ibButton::OnLeaveButton(CGUIElement* pElement)
{
	return dxLoadImage(m_pElement, m_strFilePathLeave);
}

bool ibButton::OnEnterButton(CGUIElement* pElement)
{
	const auto pLoadingMenu = reinterpret_cast<CLoadingMenu*>(g_pCore->GetLocalGUI()->GetMainMenu()->GetLoadingMenu());
	pLoadingMenu->PlaySoundDown();

	return dxLoadImage(m_pElement, m_strFilePathEnter);
}

bool ibButton::OnDownButton(CGUIElement* pElement)
{
	const auto pLoadingMenu = reinterpret_cast<CLoadingMenu*>(g_pCore->GetLocalGUI()->GetMainMenu()->GetLoadingMenu());
	pLoadingMenu->PlaySoundClick();

	return dxLoadImage(m_pElement, m_strFilePathDown);
}

ibButton* ibButton::Center()
{
	if (!m_pElement)
		return this;

	if (m_pElement->GetParent())
	{
		const auto& vecParentSize = m_pElement->GetParent()->GetSize();
		const auto& vecSize = m_pElement->GetSize();
		m_pElement->SetPosition(CVector2D(vecParentSize.fX / 2 - (vecSize.fX / 2), vecParentSize.fY / 2 - (vecSize.fY / 2)));
	}
	else
	{
		const auto& vecSize = m_pElement->GetSize();
		m_pElement->SetPosition(CVector2D(_SCREEN_X / 2 - (vecSize.fX / 2), _SCREEN_Y / 2 - (vecSize.fY / 2)));
	}

	return this;
}

ibButton* ibButton::Center_x()
{
	if (!m_pElement)
		return this;

	if (m_pElement->GetParent())
	{
		const auto& vecParentSize = m_pElement->GetParent()->GetSize();
		const auto& vecSize = m_pElement->GetSize();
		m_pElement->SetPosition(CVector2D(vecParentSize.fX / 2 - (vecSize.fX / 2), m_pElement->GetPosition().fY));
	}
	else
	{
		const auto& vecSize = m_pElement->GetSize();
		m_pElement->SetPosition(CVector2D(_SCREEN_X / 2 - (vecSize.fX / 2), m_pElement->GetPosition().fY));
	}

	return this;
}

ibButton* ibCreateButton(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strFilePath, const std::string& strFilePathLeave,
	                     const std::string& strFilePathEnter, const std::string& strFilePathDown, DXImage*& pButton, DXElement* pParent,
	                     GUI_CALLBACK OnClick, GUI_CALLBACK OnLeave, GUI_CALLBACK OnEnter, GUI_CALLBACK OnDown)
{
	return new ibButton(fPosX, fPosY, fSizeX, fSizeY, strFilePath.c_str(), strFilePathLeave.c_str(), strFilePathEnter.c_str(),
		                strFilePathDown.c_str(), pButton, pParent, OnClick, OnLeave, OnEnter, OnDown);
}

ibButton* ibCreateButton(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strFilePath, DXImage*& pButton,
	                      DXElement* pParent, GUI_CALLBACK OnClick, GUI_CALLBACK OnLeave, GUI_CALLBACK OnEnter, GUI_CALLBACK OnDown)
{
	return ibCreateButton(fPosX, fPosY, fSizeX, fSizeY, strFilePath.c_str(), "", "", "", pButton, pParent, OnClick, OnLeave, OnEnter, OnDown);
}

ibButton* ibCreateButton(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strFilePath, const std::string& strFilePathLeave,
	                     const std::string& strFilePathEnter, const std::string& strFilePathDown, DXElement* pParent, GUI_CALLBACK OnClick,
	                     GUI_CALLBACK OnLeave, GUI_CALLBACK OnEnter, GUI_CALLBACK OnDown)
{
	DXImage* pElement = nullptr;
	return ibCreateButton(fPosX, fPosY, fSizeX, fSizeY, strFilePath.c_str(), strFilePathLeave.c_str(), strFilePathEnter.c_str(),
		                  strFilePathDown.c_str(), pElement, pParent, OnClick, OnLeave, OnEnter, OnDown);
}

ibButton* ibCreateButton(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strFilePath, DXElement* pParent,
	                     GUI_CALLBACK OnClick, GUI_CALLBACK OnLeave, GUI_CALLBACK OnEnter, GUI_CALLBACK OnDown)
{
	return ibCreateButton(fPosX, fPosY, fSizeX, fSizeY, strFilePath.c_str(), "", "", "", pParent, OnClick, OnLeave, OnEnter, OnDown);
}

struct sCustomButton
{
	unsigned int uiID;
	std::string  strName;
	std::string  strFilePath;
	float        fSizeX;
	float        fSizeY;
};

sCustomButton TableCustomButton[] = {
	{1, xorstr_("no"), xorstr_("shared\\btn\\no"), 48, 36},
	{2, xorstr_("yes"), xorstr_("shared\\btn\\yes"), 48, 36}
};

ibCustomButton::ibCustomButton(float fPosX, float fPosY, const std::string& strName, DXElement* pParent, GUI_CALLBACK OnClick)
{
	m_pButton = nullptr;

	for (const auto& item : TableCustomButton)
	{
		if (strName == item.strName)
		{
			m_pButton = ibCreateButton(fPosX, fPosY, item.fSizeX, item.fSizeY, item.strFilePath.c_str(), pParent, OnClick);
		}
	}
}

ibCustomButton::~ibCustomButton()
{
	SAFE_DELETE(m_pButton);
}

ibCustomButton* ibCreateCustomButton(float fPosX, float fPosY, const std::string& strName, DXElement* pParent, GUI_CALLBACK OnClick)
{
	return new ibCustomButton(fPosX, fPosY, strName.c_str(), pParent, OnClick);
}
