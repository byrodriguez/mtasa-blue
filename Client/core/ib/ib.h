/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/ib/ib.h
 *  PURPOSE:     ib core library
 *
 *****************************************************************************/

#pragma once

class ib;

// client files include
#include <CCore.h>

// ib files include
#include "ibLabel.h"
#include "ibImage.h"
#include <ShlObj.h>

//
#define ibGetVersionIb             m_pIb->IbGetVersionIb
#define ibGetScreenResolution      m_pIb->IbGetScreenResolution
#define ibGetVersionClient         m_pIb->IbGetVersionClient
#define ibDelete(p)                { if(p) { delete (p); (p)=NULL; } }
#define ibIsVisible                m_pIb->IsVisible
#define ibGetScreenSize            m_pIb->IbGetScreenSize
#define ibEncryptMD5               m_pIb->IbEncryptMD5
#define ibCreateMessageBox         m_pIb->IbCreateMessageBox
#define ibGetTime                  m_pIb->IbGetTime
#define ibWriteRegistryStringValue m_pIb->IbWriteRegistryStringValue
#define ibSetRegistryValue         m_pIb->IbSetRegistryValue
#define ibSetGlobalRegistryValue   m_pIb->IbSetGlobalRegistryValue
#define ibMakeVersionRegistryPath  m_pIb->IbMakeVersionRegistryPath
#define ibEncryptText              xorstr_ // secret

#if !CLIENT_RELEASE
#define ibWriteDebugEvent m_pIb->IbWriteDebugEvent
#else
#define ibWriteDebugEvent
#endif

// export
#define ibLocalGUI         g_pCore->GetLocalGUI
#define ibMainMenu         g_pCore->GetLocalGUI()->GetMainMenu()
#define ibVariables        CClientVariables::GetSingleton
#define ibLocalUserPC      g_pCore->GetLocalUserPC
#define ibLocalSerial      g_pCore->GetLocalSerial
#define ibLocalSID         g_pCore->GetLocalSID
#define ibLocalMouseSerial g_pCore->GetLocalMouseSerial
#define ibGpuName          g_pCore->GetGpuName
#define ibCpuName          g_pCore->GetCpuName
#define ibLocalMacAddress  g_pCore->GetLocalMacAddress
#define ibLocalMouseSerial g_pCore->GetLocalMouseSerial
#define ibShowInformation  g_pCore->ShowInformation
#define ibShowMessage      g_pCore->ShowMessage
#define ibSetGameReg       SetGameRegistryValue
#define ibGetGUI           g_pCore->GetGUI

// rename gui class
#define tocolor CGUIColor

class ib
{
	// client classes
	friend class CCore;

	// ib classes
	friend class ibLabel;
	friend class ibImage;
	friend class ibDX;

	// Version ib
    #define IB_VERSION_MAJOR       0
    #define IB_VERSION_MINOR       0
    #define IB_VERSION_MAINTENANCE 4
    #define IB_VERSION_BUILD       215

public:
	// ib core constructor
	ib();
	~ib();

	// ib function
	void IbSetRegistry();

	SString        IbGetVersionIb();
	bool           IbGetScreenResolution(int SizeX, int SizeY);
	CGUILabel*     IbGetVersionClient(int px, int py, int sx, int sy, int iBuildVersion, CGUILabel*& pElement, CGUIElement* pParent,
		                              const char* szFont = "regular_13", float fAlpha = 1.0f);
	bool           IbGetVisible(CGUIElement* pElement, bool bVisible);
	CVector2D      IbGetScreenSize();
	SString        IbEncryptMD5(SString strInput);
	void           IbCreateMessageBox(SString strReason);
	struct tm*     IbGetTime();
	static void    IbWriteRegistryStringValue(HKEY hkRoot, const char* szSubKey, const char* szValue,
		                                      const SString& strBuffer, bool bFlush = false);
	void           IbSetRegistryValue(const SString& strPath, const SString& strName, const SString& strValue);
	void           IbSetGlobalRegistryValue(const SString& strPath, const SString& strName, const SString& strValue);
	static SString IbMakeVersionRegistryPath(const SString& strVersion, const SString& strPath);
	void           IbWriteLogEvent(int iMode, const SString& strText);
	void           IbWriteDebugEvent(int iMode, const SString& strText) {}
};

static ib* m_pIb;