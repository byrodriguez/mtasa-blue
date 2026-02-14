/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/CPCInfo.h
 *  PURPOSE:     Local PC information
 *
 *****************************************************************************/

#include <CCore.h>
#include <iomanip>

#pragma once

class CPCInfo;

#define WAKEUP_TYPE_COUNT 9
#define BOARD_TYPE_COUNT 13
#define DMI_STRUCT_COUNT 12

struct CBiosInfo
{
    const char* szVendor;
    const char* szVersion;
    const char* szReleaseDate;
};

struct CRawSMBIOSData
{
    unsigned char  ucUsed20CallingMethod;
    unsigned char  ucSMBIOSMajorVersion;
    unsigned char  ucSMBIOSMinorVersion;
    unsigned char  ucDmiRevision;
    unsigned long  ulLength;
    unsigned char* ucSMBIOSTableData;
};

struct SMBIOSHEADER
{
    unsigned char  ucType;
    unsigned char  ucLength;
    unsigned short usHandle;
};

struct CBIOSInfo
{
    SMBIOSHEADER       Header;
    unsigned char      ucVendor;
    unsigned char      ucVersion;
    unsigned short     usStartingAddrSeg;
    unsigned char      ucReleaseDate;
    unsigned char      ucROMSize;
    unsigned long long ullCharacteristics;
    unsigned char      ucExtension[2]; // spec. 2.3
    unsigned char      ucMajorRelease;
    unsigned char      ucMinorRelease;
    unsigned char      ucECFirmwareMajor;
    unsigned char      ucECFirmwareMinor;
};

struct CBoardInfo
{
    SMBIOSHEADER    Header;
    unsigned char   ucManufacturer;
    unsigned char   ucProduct;
    unsigned char   ucVersion;
    unsigned char   ucSN;
    unsigned char   ucAssetTag;
    unsigned char   ucFeatureFlags;
    unsigned char   ucLocationInChassis;
    unsigned short  usChassisHandle;
    unsigned char   ucType;
    unsigned char   ucNumObjHandle;
    unsigned short* usObjHandle;
};

struct CBaseBoardInfo
{
    const char* Manufacturer;
    const char* Product;
};

class CPCInfo
{
public:
    static std::string GetRegistryCount(const std::string& strLocation, const std::string& strPath);
    static std::string SetQueryWMI(const std::string& query, const std::string& property);

    static std::string GetLocalUserPC();
    static std::string GetLocalSerial();
    static std::string GetLocalSID();
    static std::string GetGpuName();
    static std::string GetCpuName();
    static std::string GetGuid();
    static std::string GetMachineGuid();
    static std::string GetProductName();
    static std::string GetProductId();
    static std::string GetEditionID();
    static std::string GetBuildLab();
    static std::string GetOSProductContentId();
    static std::string GetDefaultHostProcessGUID();
    static std::string GetCLSID();

    // BIOS
    static CBiosInfo      GetBiosInfo();
    static CBaseBoardInfo GetBaseBoardInfo();
    static std::string    GetBiosVendor();
    static std::string    GetBiosVersion();
    static std::string    GetBiosReleaseDate();
    static std::string    GetBiosSerialNumber();

    static std::string GetBiosHWID();
    static std::string GetVideoCardHWID();

    static void CommandPcInfo(const char* szParameters);
};