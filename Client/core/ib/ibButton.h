/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/ib/ibButton.h
 *  PURPOSE:     ib button library
 *
 *****************************************************************************/

#include "ib.h"
#include <CCore.h>
#include <CSFML.h>
#include "ibImage.h"
#include <CLoadingMenu.h>
#include <SharedUtil.Defines.h>
#include <SharedUtil.Xorstr.hpp>

#pragma once

#define SAVE_ELEMENT(original, new_element) if (original) {new_element=original; original=new_element;}
#define CLEAR_STRING(string) if (!string.empty()) string.clear();

class ibButton;

class ibButton 
{
public:
	ibButton(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strFilePath, const std::string& strFilePathLeave,
		     const std::string& strFilePathEnter, const std::string& strFilePathDown, DXImage*& pButton, DXElement* pParent,
		     GUI_CALLBACK OnClick, GUI_CALLBACK OnLeave = nullptr, GUI_CALLBACK OnEnter = nullptr, GUI_CALLBACK OnDown = nullptr);
	~ibButton();

	CGUIStaticImage* GetElement() { return m_pElement; }

	void SetVisible(bool bVisible) { if (m_pElement) { m_pElement->SetVisible(bVisible); } }
	void SetAlpha(float fAlpha) { if (m_pElement) { m_pElement->SetAlpha(fAlpha); } }

	void SetFilePath(const std::string& strFilePath) { m_strFilePath = strFilePath; }
	void SetFilePathLeave(const std::string& strFilePathLeave) { m_strFilePathLeave = strFilePathLeave; }
	void SetFilePathEnter(const std::string& strFilePathEnter) { m_strFilePathEnter = strFilePathEnter; }
	void SetFilePathDown(const std::string& strFilePathDown) { m_strFilePathDown = strFilePathDown; }

	std::string GetFilePath()      { return m_strFilePath; }
	std::string GetFilePathLeave() { return m_strFilePathLeave; }
	std::string GetFilePathEnter() { return m_strFilePathEnter; }
	std::string GetFilePathDown()  { return m_strFilePathDown; }

	ibButton* AddEvent(GUI_CALLBACK OnClick, GUI_CALLBACK OnLeave = nullptr, GUI_CALLBACK OnEnter = nullptr, GUI_CALLBACK OnDown = nullptr);

	ibButton* Center();
	ibButton* Center_x();
private:
	DXImage* m_pElement;

	std::string m_strFilePath;
	std::string m_strFilePathLeave;
	std::string m_strFilePathEnter;
	std::string m_strFilePathDown;

	bool OnLeaveButton(CGUIElement* pElement);
	bool OnEnterButton(CGUIElement* pElement);
	bool OnDownButton(CGUIElement* pElement);
};

ibButton* ibCreateButton(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strFilePath, const std::string& strFilePathLeave,
	                     const std::string& strFilePathEnter, const std::string& strFilePathDown, DXImage*& pButton, DXElement* pParent,
	                     GUI_CALLBACK OnClick, GUI_CALLBACK OnLeave = nullptr, GUI_CALLBACK OnEnter = nullptr, GUI_CALLBACK OnDown = nullptr);

ibButton* ibCreateButton(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strFilePath, DXImage*& pButton,
	                     DXElement* pParent, GUI_CALLBACK OnClick, GUI_CALLBACK OnLeave = nullptr, GUI_CALLBACK OnEnter = nullptr,
	                     GUI_CALLBACK OnDown = nullptr);

ibButton* ibCreateButton(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strFilePath, const std::string& strFilePathLeave,
	                     const std::string& strFilePathEnter, const std::string& strFilePathDown, DXElement* pParent, GUI_CALLBACK OnClick,
	                     GUI_CALLBACK OnLeave = nullptr, GUI_CALLBACK OnEnter = nullptr, GUI_CALLBACK OnDown = nullptr);

ibButton* ibCreateButton(float fPosX, float fPosY, float fSizeX, float fSizeY, const std::string& strFilePath, DXElement* pParent,
	                     GUI_CALLBACK OnClick, GUI_CALLBACK OnLeave = nullptr, GUI_CALLBACK OnEnter = nullptr, GUI_CALLBACK OnDown = nullptr);

class ibCustomButton;

class ibCustomButton
{
public:
	ibCustomButton(float fPosX, float fPosY, const std::string& strName, DXElement* pParent, GUI_CALLBACK OnClick);
	~ibCustomButton();

	ibButton* GetButton()  { return m_pButton; }
	DXImage*  GetElement() { return m_pButton->GetElement(); }
private:
	ibButton* m_pButton;
};

ibCustomButton* ibCreateCustomButton(float fPosX, float fPosY, const std::string& strName, DXElement* pParent, GUI_CALLBACK OnClick);
