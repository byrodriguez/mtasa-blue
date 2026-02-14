/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/ib/ib.cpp
 *  PURPOSE:     ib core library (ядро ib)
 *
 *****************************************************************************/

#include "StdInc.h"
#include "SharedUtil.Xorstr.hpp"

// ib files include
#include "ib.h"
#include "ibLabel.h"

ib::ib()
{
	IbSetRegistry();
}

ib::~ib()
{
}

void ib::IbSetRegistry()
{
	// Initialization of version ib in the registry
	IbSetRegistryValue(xorstr_("ib"),          xorstr_("ib_version"),      IbGetVersionIb());
	IbSetRegistryValue(xorstr_("ib\\ibImage"), xorstr_("ibImage_version"), xorstr_("0"));
	IbSetRegistryValue(xorstr_("ib\\ibLabel"), xorstr_("ibLabel_version"), xorstr_("0"));
	IbSetRegistryValue(xorstr_("ib\\ibGUI"),   xorstr_("ibGUI_version"),   xorstr_("0"));
	IbSetRegistryValue(xorstr_("ib\\ibDX"),    xorstr_("ibDX_version"),    xorstr_("0"));
}

SString ib::IbGetVersionIb()
{
	return SString(xorstr_("%d.%d.%d-%d"), IB_VERSION_MAJOR, IB_VERSION_MINOR, IB_VERSION_MAINTENANCE, IB_VERSION_BUILD);
}

bool ib::IbGetScreenResolution(int SizeX, int SizeY)
{
	CVector2D pScreenSize = g_pCore->GetGUI()->GetResolution();
	return pScreenSize.fX == SizeX && pScreenSize.fY == SizeY;
}

CGUILabel* ib::IbGetVersionClient(int px, int py, int sx, int sy, int iBuildVersion, CGUILabel*& pElement, 
	CGUIElement* pParent, const char* szFont, float fAlpha)
{
	SString variant;

	switch (iBuildVersion)
	{
	    case 0:
		    variant = SString(xorstr_("%d.%d.%d"), MTASA_VERSION_MAJOR, MTASA_VERSION_MINOR, MTASA_VERSION_MAINTENANCE);
		    break;
	    case 1:
		    variant = SString(xorstr_("%d.%d.%d-%s"), MTASA_VERSION_MAJOR, MTASA_VERSION_MINOR, MTASA_VERSION_MAINTENANCE,
				MTA_DM_BUILDTYPE);
		    break;
	    case 2:
		    variant = SString(xorstr_("%d.%d.%d-%d"), MTASA_VERSION_MAJOR, MTASA_VERSION_MINOR, MTASA_VERSION_MAINTENANCE,
				MTASA_VERSION_BUILD);
		    break;
	    case 3:
		    variant = SString(xorstr_("%d.%d.%d-%s-%d"), MTASA_VERSION_MAJOR, MTASA_VERSION_MINOR, MTASA_VERSION_MAINTENANCE,
				MTA_DM_BUILDTYPE, MTASA_VERSION_BUILD);
		    break;
	    default:
		    return nullptr;
	}

	auto pLabel = ibCreateLabel(px, py, sx, sy, variant, pParent, szFont);
	return pLabel->ibGetElement();
}

bool ib::IbGetVisible(CGUIElement* pElement, bool bVisible)
{
	if (!pElement)
		return false;

	return pElement->IsVisible();
}

CVector2D ib::IbGetScreenSize()
{
	return g_pCore->GetGUI()->GetResolution();
}

SString ib::IbEncryptMD5(SString strInput)
{
	return strInput;
}

void ib::IbCreateMessageBox(SString strReason)
{
	CGUI* pGUI = g_pCore->GetGUI();

	CVector2D vecScreenSize = pGUI->GetResolution();

	int fX = vecScreenSize.fX;
	int fY = vecScreenSize.fY;

	// Create local element
	//CGUIStaticImage* pPopupWindow;
	//CGUIStaticImage* pWindow;
	//CGUILabel* pText;

	//int size_text = strlen(strReason) + 3;
	//int px = size_text * 20 / 2;
	//int sx = size_text * 20;

	//ibCreatePopupWindow(pPopupWindow, nullptr, 0.3f);
	//ibCreateAutoImage(0, fY / 2 - (290 / 2), fX, 290, xorstr_("orange"), pWindow, pPopupWindow);
	//ibCreateLabel(fX / 2 - px, 60, sx, 48, strReason, pText, pWindow, tocolor(0, 0, 0), xorstr_("oxaniumregular_36"));
}

struct tm* ib::IbGetTime()
{
	time_t rawTime;
	time(&rawTime);
	return localtime(&rawTime);
}

void ib::IbWriteRegistryStringValue(HKEY hkRoot, const char* szSubKey, const char* szValue, const SString& strBuffer, bool bFlush)
{
	HKEY    hkTemp;
	WString wstrSubKey = FromUTF8(szSubKey);
	WString wstrValue = FromUTF8(szValue);
	WString wstrBuffer = FromUTF8(strBuffer);

	RegCreateKeyExW(hkRoot, wstrSubKey, 0, nullptr, REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, nullptr, &hkTemp, nullptr);
	if (hkTemp)
	{
		RegSetValueExW(hkTemp, wstrValue, 0, REG_SZ, (LPBYTE)wstrBuffer.c_str(), (wstrBuffer.length() + 1) * sizeof(wchar_t));
		if (bFlush)
		{
			// Very slow. Only needed if there is a risk of BSOD soon afterwards.
			RegFlushKey(hkTemp);
		}
		RegCloseKey(hkTemp);
	}
}

void ib::IbSetRegistryValue(const SString& strPath, const SString& strName, const SString& strValue)
{
	ibWriteRegistryStringValue(HKEY_LOCAL_MACHINE, IbMakeVersionRegistryPath(xorstr_(""), strPath), strName, strValue);
}

void ib::IbSetGlobalRegistryValue(const SString& strPath, const SString& strName, const SString& strValue)
{
	ibWriteRegistryStringValue(HKEY_LOCAL_MACHINE, strPath, strName, strValue);
}

SString ib::IbMakeVersionRegistryPath(const SString& strVersion, const SString& strPath)
{
	SString strResult = PathJoin(GetProductRegistryPath(), strVersion, strPath);
	return strResult.TrimEnd(xorstr_("\\"));
}

void ib::IbWriteLogEvent(int iMode, const SString& strText)
{
}