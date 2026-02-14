/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/GameHook/CEcryptFiles.cpp
 *  PURPOSE:     Read ecrypt game files
 *
 *****************************************************************************/

#include "StdInc.h"
#include "CEcryptFiles.h"
#include "SharedUtil.Detours.h"

CEcryptFiles::CEcryptFiles()
{
    WriteDebugEvent(xorstr_("Loading map hooks"));

    Install();
}

CEcryptFiles::~CEcryptFiles()
{
}

bool IsStrStr(const char* szBuffer, const char* szText)
{
    return strstr(szBuffer, szText);
}

bool IsFileList(HANDLE hFile)
{
    char szFilePath[MAX_PATH];
    GetFinalPathNameByHandleA(hFile, szFilePath, MAX_PATH, VOLUME_NAME_NONE);

    return !IsStrStr(szFilePath, xorstr_("mods\\deathmatch\\resources")) && (IsStrStr(szFilePath, xorstr_("data")) ||
            IsStrStr(szFilePath, xorstr_("models")));
}

bool IsMemAddress(DWORD dwAddress)
{
    return dwAddress == 0x4065DB || dwAddress == 0x4DC1F0 || dwAddress == 0x4E09CB || dwAddress == 0x4E0A46 ||
           dwAddress == 0x82B4C5 || dwAddress == 0x82B58F || dwAddress == 0x8341DB || dwAddress == 0x156C408;
}

// #define DEBUG_DECRYPT

#ifdef DEBUG_DECRYPT
void AddDebugEvent(const std::string& strFilePath, const std::string& strDebug)
{
    std::ofstream log(CalcMTASAPath(strFilePath), std::ofstream::app);

    if (log.is_open())
    {
        log << strDebug << std::endl;
        log.close();
    }
}
#endif

static auto Win32ReadFile = static_cast<decltype(&ReadFile)>(nullptr);

BOOL WINAPI MyReadFile(HANDLE hFile, LPVOID lpBuffer, DWORD nNumberOfBytesToRead, LPDWORD lpNumberOfBytesRead, LPOVERLAPPED lpOverlapped)
{
    char szFilePath[MAX_PATH];
    GetFinalPathNameByHandleA(hFile, szFilePath, MAX_PATH, VOLUME_NAME_NONE);

    const DWORD dwAddress = (DWORD)_ReturnAddress();

    #ifdef DEBUG_DECRYPT
    AddDebugEvent("ReadFile.log", szFilePath + std::string(" 0x") + std::to_string(dwAddress));
    #endif

    if (!IsFileList(hFile))
    {
        return Win32ReadFile(hFile, lpBuffer, nNumberOfBytesToRead, lpNumberOfBytesRead, lpOverlapped);
    }

    #ifdef DEBUG_DECRYPT
    AddDebugEvent("ReadFileDecrypt.log", szFilePath + std::string(" 0x") + std::to_string(dwAddress));
    #endif

    if (IsMemAddress(dwAddress))
    {
        auto dwOffset = lpOverlapped ? lpOverlapped->Offset : SetFilePointer(hFile, 0, 0, 1);
        const BOOL bRead = Win32ReadFile(hFile, lpBuffer, nNumberOfBytesToRead, lpNumberOfBytesRead, lpOverlapped);

        size_t uiSize = 0;
        if (bRead)
        {
            uiSize = lpOverlapped ? lpOverlapped->InternalHigh : *lpNumberOfBytesRead;
        }
        else
        {
            if (GetLastError() != 997)
                return FALSE;

            DWORD dwCount = 0;
            if (!GetOverlappedResult(hFile, lpOverlapped, &dwCount, 1))
                SetLastError(997);
            uiSize = dwCount;
        }

        DECRYPT_BUFFER_OFFSET(static_cast<char*>(lpBuffer), uiSize, dwOffset);
    }
    else
    {
        return Win32ReadFile(hFile, lpBuffer, nNumberOfBytesToRead, lpNumberOfBytesRead, lpOverlapped);
    }

    return TRUE;
}

void CEcryptFiles::Install()
{
    DetourLibraryFunction(xorstr_("kernel32.dll"), xorstr_("ReadFile"), Win32ReadFile, MyReadFile);
}