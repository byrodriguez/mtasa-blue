/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/CPCInfo.cpp
 *  PURPOSE:     Local PC information
 *
 *****************************************************************************/

#include "StdInc.h"
#include "CPCInfo.h"
#include <iomanip>
#include <PhysicalMonitorEnumerationAPI.h>
#include <iphlpapi.h>
#include <comdef.h>
#include <Wbemidl.h>
#include <codecvt>
#include "MD5.h"

#pragma comment(lib, "Dxva2.lib")
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "IPHLPAPI.lib")
#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "wbemuuid.lib")

std::string CPCInfo::GetRegistryCount(const std::string& strLocation, const std::string& strPath)
{
    HKEY     hKey;
    wchar_t  szBuffer[256];
    DWORD    dwBufferSize = sizeof(szBuffer);
    WString  wstrSubKey = FromUTF8(strLocation);
    WString  wstrValue = FromUTF8(strPath);

    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, wstrSubKey, 0, KEY_READ | KEY_WOW64_64KEY, &hKey) == ERROR_SUCCESS)
    {
        if (RegQueryValueExW(hKey, wstrValue, nullptr, nullptr, reinterpret_cast<LPBYTE>(szBuffer), &dwBufferSize) != ERROR_SUCCESS)
        {
            szBuffer[0] = L'\0';
        }

        RegCloseKey(hKey);
    }
    else
    {
        szBuffer[0] = L'\0';
    }

    char szConvertedBuffer[256];
    WideCharToMultiByte(CP_UTF8, 0, szBuffer, -1, szConvertedBuffer, sizeof(szConvertedBuffer), nullptr, nullptr);
    return std::string(szConvertedBuffer);
}

std::string CPCInfo::SetQueryWMI(const std::string& strQuery, const std::string& strProperty)
{
    IWbemLocator*         pLoc = nullptr;
    IWbemServices*        pSvc = nullptr;
    IEnumWbemClassObject* pEnumerator = nullptr;
    std::wstring          wmi_hash = xorstr_(L"");

    CoInitialize(nullptr);

    HRESULT hres = CoCreateInstance(CLSID_WbemLocator, 0, CLSCTX_INPROC_SERVER, IID_IWbemLocator, (void**)&pLoc);

    if (FAILED(hres))
    {
        CoUninitialize();
        WriteDebugEvent(xorstr_("PC INFO - FILED #1"));
        return xorstr_("FILED #1");
    }

    hres = pLoc->ConnectServer(_bstr_t(xorstr_(L"root\\CIMV2")), nullptr, nullptr, 0, 0, 0, 0, &pSvc);

    if (FAILED(hres))
    {
        CoUninitialize();
        WriteDebugEvent(xorstr_("PC INFO - FILED #2"));
        return xorstr_("FILED #2");
    }

    hres = CoSetProxyBlanket(pSvc, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE,
                             nullptr, EOAC_NONE);

    if (FAILED(hres))
    {
        CoUninitialize();
        WriteDebugEvent(xorstr_("PC INFO - FILED #3"));
        return xorstr_("FILED #3");
    }

    hres = pSvc->ExecQuery(bstr_t(xorstr_("WQL")), bstr_t(strQuery.c_str()), WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY,
                           nullptr, &pEnumerator);

    if (FAILED(hres))
    {
        CoUninitialize();
        WriteDebugEvent(xorstr_("PC INFO - FILED #4"));
        return xorstr_("FILED #4");
    }

    pLoc->ConnectServer(_bstr_t(xorstr_(L"root\\CIMV2")), nullptr, nullptr, 0, 0, 0, 0, &pSvc);

    // CoInitialize(nullptr);

    IWbemClassObject* pclsObj = nullptr;
    unsigned long ulReturn = 0;
    std::wstring wstrProperty = FromUTF8(strProperty);
    while (pEnumerator)
    {
        HRESULT hr = pEnumerator->Next(WBEM_INFINITE, 1, &pclsObj, &ulReturn);
        if (!ulReturn) break;
        VARIANT vtProp{0};

        hr = pclsObj->Get(wstrProperty.c_str(), 0, &vtProp, 0, 0);

        const wchar_t* szwVal = vtProp.bstrVal;
        wmi_hash = std::wstring(szwVal);

        VariantClear(&vtProp);
    }

    pSvc->Release();
    pLoc->Release();
    pEnumerator->Release();
    pclsObj->Release();
    CoUninitialize();

    return ToUTF8(wmi_hash);
}

std::string CPCInfo::GetLocalUserPC()
{
    char szUserBuffer[256];
    DWORD dwUserSize = sizeof(szUserBuffer);
    GetUserName(szUserBuffer, &dwUserSize);
    return std::string(szUserBuffer);
}

std::string CPCInfo::GetLocalSerial()
{
    char szSerial[64];
    g_pCore->GetNetwork()->GetSerial(szSerial, sizeof(szSerial));
    return std::string(szSerial);
}

std::string CPCInfo::GetLocalSID()
{
    return std::to_string(GetCurrentProcessId());
}

std::string CPCInfo::GetGpuName()
{
    return SetQueryWMI(xorstr_("SELECT * FROM Win32_VideoController"), xorstr_("Name"));
}

std::string CPCInfo::GetCpuName()
{
    return SetQueryWMI(xorstr_("SELECT * FROM Win32_Processor"), xorstr_("Name"));
}

std::string CPCInfo::GetGuid()
{
    HW_PROFILE_INFO hwProfileInfo;
    if (GetCurrentHwProfile(&hwProfileInfo))
    {
        return std::string(hwProfileInfo.szHwProfileGuid);
    }
    return xorstr_("Unknown");
}

std::string CPCInfo::GetMachineGuid()
{
    return GetRegistryCount(xorstr_("SOFTWARE\\Microsoft\\Cryptography"), xorstr_("MachineGuid"));
}

std::string CPCInfo::GetProductName()
{
    return GetRegistryCount(xorstr_("SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion"), xorstr_("ProductName"));
}

std::string CPCInfo::GetProductId()
{
    return GetRegistryCount(xorstr_("SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion"), xorstr_("ProductId"));
}

std::string CPCInfo::GetEditionID()
{
    return GetRegistryCount(xorstr_("SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion"), xorstr_("EditionID"));
}

std::string CPCInfo::GetBuildLab()
{
    return GetRegistryCount(xorstr_("SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion"), xorstr_("BuildLab"));
}

std::string CPCInfo::GetOSProductContentId()
{
    return GetRegistryCount(xorstr_("SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\DefaultProductKey2"), xorstr_("OSProductContentId"));
}

std::string CPCInfo::GetDefaultHostProcessGUID()
{
    return GetRegistryCount(xorstr_("SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\WUDF"), xorstr_("DefaultHostProcessGUID"));
}

std::string CPCInfo::GetCLSID()
{
    return GetRegistryCount(xorstr_("SOFTWARE\\Microsoft\\F12"), xorstr_("clsid"));
}

CBiosInfo CPCInfo::GetBiosInfo()
{
    const DWORD    dwSignature = 'RSMB';
    DWORD          dwBufferSize = GetSystemFirmwareTable(dwSignature, 0, NULL, 0);
    unsigned char* ucBuffer = (unsigned char*)malloc(dwBufferSize);
    GetSystemFirmwareTable(dwSignature, 0, ucBuffer, dwBufferSize);

    const CRawSMBIOSData* pDMIData = (CRawSMBIOSData*)ucBuffer;
    SMBIOSHEADER* pHeader = (SMBIOSHEADER*)&(pDMIData->ucSMBIOSTableData);
    CBiosInfo             pBiosInfo = { nullptr, nullptr, nullptr };

    if (pHeader->ucType == 0)
    {
        CBIOSInfo* pBIOS = (CBIOSInfo*)pHeader;
        const char* szStr = (const char*)pHeader + pHeader->ucLength;
        // Функция для поиска строки по номеру
        auto getStringByNumber = [](const char* szStr, unsigned char ucNumber)
        {
            const char* szCurrent = szStr;
            while (ucNumber > 1 && *szCurrent != '\0')
            {
                szCurrent += strlen(szCurrent) + 1;
                ucNumber--;
            }
            return szCurrent;
        };

        pBiosInfo.szVendor = _strdup(getStringByNumber(szStr, pBIOS->ucVendor));
        pBiosInfo.szVersion = _strdup(getStringByNumber(szStr, pBIOS->ucVersion));
        pBiosInfo.szReleaseDate = _strdup(getStringByNumber(szStr, pBIOS->ucReleaseDate));
    }

    free(ucBuffer);

    return pBiosInfo;
}

CBaseBoardInfo CPCInfo::GetBaseBoardInfo()
{
    const DWORD    dwSignature = 'RSMB';
    DWORD          dwBufferSize = GetSystemFirmwareTable(dwSignature, 0, NULL, 0);
    unsigned char* ucBuffer = static_cast<unsigned char*>(malloc(dwBufferSize));
    GetSystemFirmwareTable(dwSignature, 0, ucBuffer, dwBufferSize);

    const auto* pDMIData = (CRawSMBIOSData*)ucBuffer;
    SMBIOSHEADER* pHeader = (SMBIOSHEADER*)&(pDMIData->ucSMBIOSTableData);
    CBaseBoardInfo BaseBoardInfo = { nullptr, nullptr };

    while ((char*)pHeader < (char*)ucBuffer + dwBufferSize)
    {
        if (pHeader->ucType == 2)
        {
            CBoardInfo* pBaseBoard = (CBoardInfo*)pHeader;
            const char* szStr = (const char*)pHeader + pHeader->ucLength;

            // Функция для поиска строки по номеру
            auto getStringByNumber = [](const char* szStr, unsigned char ucNumber)
            {
                const char* szCurrent = szStr;
                while (ucNumber > 1 && *szCurrent != '\0') {
                    szCurrent += strlen(szCurrent) + 1;
                    ucNumber--;
                }
                return szCurrent;
            };

            BaseBoardInfo.Manufacturer = _strdup(getStringByNumber(szStr, pBaseBoard->ucManufacturer));
            BaseBoardInfo.Product = _strdup(getStringByNumber(szStr, pBaseBoard->ucProduct));
            break;
        }

        // Обход записей SMBIOS
        pHeader = (SMBIOSHEADER*)((char*)pHeader + pHeader->ucLength);
        while (*(USHORT*)pHeader != 0)
        {
            (char*)pHeader++;
        }

        char* szTempPointer = (char*)pHeader;
        szTempPointer += 2;
        pHeader = (SMBIOSHEADER*)szTempPointer;
    }

    free(ucBuffer);

    return BaseBoardInfo;
}

std::string CPCInfo::GetBiosVendor()
{
    return std::string(GetBiosInfo().szVendor);
}

std::string CPCInfo::GetBiosVersion()
{
    return std::string(GetBiosInfo().szVersion);
}

std::string CPCInfo::GetBiosReleaseDate()
{
    return std::string(GetBiosInfo().szReleaseDate);
}

std::string CPCInfo::GetBiosSerialNumber()
{
    return md5(SetQueryWMI(xorstr_("SELECT * FROM Win32_BIOS"), xorstr_("SerialNumber")) +
               SetQueryWMI(xorstr_("SELECT * FROM Win32_BaseBoard"), xorstr_("Product")));
}

std::string CPCInfo::GetBiosHWID()
{
    auto strQueryWMI = SetQueryWMI(xorstr_("SELECT * FROM Win32_BIOS"), xorstr_("Version"));
    strQueryWMI = strQueryWMI + SetQueryWMI(xorstr_("SELECT * FROM Win32_BIOS"), xorstr_("ReleaseDate"));
    strQueryWMI = strQueryWMI + SetQueryWMI(xorstr_("SELECT * FROM Win32_BIOS"), xorstr_("SMBIOSBIOSVersion"));
    strQueryWMI = strQueryWMI + SetQueryWMI(xorstr_("SELECT * FROM Win32_BIOS"), xorstr_("SerialNumber"));
    strQueryWMI = strQueryWMI + SetQueryWMI(xorstr_("SELECT * FROM Win32_BIOS"), xorstr_("Manufacturer"));
    strQueryWMI = strQueryWMI + SetQueryWMI(xorstr_("SELECT * FROM Win32_BaseBoard"), xorstr_("Product"));
    strQueryWMI = strQueryWMI + SetQueryWMI(xorstr_("SELECT * FROM Win32_BaseBoard"), xorstr_("Manufacturer"));
    return md5(strQueryWMI);
}

std::string CPCInfo::GetVideoCardHWID()
{
    auto strQueryWMI = SetQueryWMI(xorstr_("SELECT * FROM Win32_VideoController"), xorstr_("VideoProcessor"));
    strQueryWMI = strQueryWMI + SetQueryWMI(xorstr_("SELECT * FROM Win32_VideoController"), xorstr_("Description"));
    strQueryWMI = strQueryWMI + SetQueryWMI(xorstr_("SELECT * FROM Win32_VideoController"), xorstr_("Caption"));
    strQueryWMI = strQueryWMI + SetQueryWMI(xorstr_("SELECT * FROM Win32_VideoController"), xorstr_("AdapterCompatibility"));
    strQueryWMI = strQueryWMI + SetQueryWMI(xorstr_("SELECT * FROM Win32_VideoController"), xorstr_("AdapterDACType"));
    return md5(strQueryWMI);
}

void CPCInfo::CommandPcInfo(const char* szParameters)
{
    WriteDebugEvent(xorstr_("Commands pc info done"));

    #define CLIENT_RELEASE

    // Get console
    const auto pConsole = g_pCore->GetConsole();

    //
    // Print information
    //
    pConsole->Print(_(xorstr_("Information about your PC:\n\n")));

    // Комплектующие (видеокарта, процессор)
    pConsole->Print(_(xorstr_("Your components:\n")));

    pConsole->Printf(_(xorstr_("Your graphics card's name: %s\n")), g_pCore->GetGpuName().c_str());
    pConsole->Printf(_(xorstr_("Your processor's name: %s\n\n")), g_pCore->GetCpuName().c_str());

    pConsole->Print(_(xorstr_("Serial numbers and more:\n")));

    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" MTA serial number: %s\n"), g_pCore->GetLocalSerial().c_str()));
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" GUID: %s\n"), g_pCore->GetGuid().c_str()));
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" Machine GUID: %s\n"), g_pCore->GetMachineGuid().c_str()));
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" Product Name: %s\n"), g_pCore->GetProductName().c_str()));
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" Product Id: %s\n"), g_pCore->GetProductId().c_str()));
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" Edition ID: %s\n"), g_pCore->GetEditionID().c_str()));
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" OS Product Content Id: %s\n"), g_pCore->GetOSProductContentId().c_str()));
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" Default Host Process GUID: %s\n"), g_pCore->GetDefaultHostProcessGUID().c_str()));
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" CLSID: %s\n"), g_pCore->GetCLSID().c_str()));
#ifdef CLIENT_RELEASE
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" Build Lab: %s\n"), g_pCore->GetBuildLab().c_str()));
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" BIOS Serial Number: %s\n"), g_pCore->GetBiosSerialNumber().c_str()));
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" BIOS Vendor: %s\n"), g_pCore->GetBiosVendor().c_str()));
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" BIOS Version: %s\n"), g_pCore->GetBiosVersion().c_str()));
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" BIOS Release Date: %s\n"), g_pCore->GetBiosReleaseDate().c_str()));
#endif
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" User Name: %s\n"), g_pCore->GetLocalUserPC().c_str()));
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" PID: %s"), g_pCore->GetLocalSID().c_str()));
#ifdef CLIENT_RELEASE
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" Bios HWID: %s"), g_pCore->GetBiosHWID().c_str()));
    pConsole->Print(SString(_(xorstr_("Your")) + xorstr_(" Video Card HWID: %s"), g_pCore->GetVideoCardHWID().c_str()));
#endif
}