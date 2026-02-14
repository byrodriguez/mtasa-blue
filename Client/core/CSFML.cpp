/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/CSFML.cpp
 *  PURPOSE:     Client SFML
 *
 *****************************************************************************/

#include "StdInc.h"
#include "CSFML.h"

void CSFML::LoadUsoundFromBuffer(sf::SoundBuffer& SoundBuffer, const SString& strFileName)
{
    WriteDebugEvent(xorstr_("Load usound file - ") + strFileName);

    SString strFilePath = PathJoin(GetMTASABaseDir(), xorstr_("mta"), xorstr_("sfml"), strFileName + xorstr_(".usound"));

    const auto hFile = CreateFileW(FromUTF8(strFilePath), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

    if (!hFile)
    {
        MessageBoxUTF8(nullptr, xorstr_("Error open sound file\nFile path:") + strFilePath, _(xorstr_("Error")),
                       MB_OK | MB_ICONERROR | MB_TOPMOST);
        CloseHandle(hFile);
        return ExitProcess(1);
    }

    LARGE_INTEGER fs;

    if (!GetFileSizeEx(hFile, &fs))
    {
        MessageBoxUTF8(nullptr, xorstr_("Error read size sound file\nFile path:") + strFilePath, _(xorstr_("Error")),
                       MB_OK | MB_ICONERROR | MB_TOPMOST);
        CloseHandle(hFile);
        return ExitProcess(1);
    }

    ulong ulSize = fs.QuadPart;

    auto szBuffer = new char[ulSize];
    DWORD dwRead = 0;

    if (!ReadFile(hFile, szBuffer, ulSize, &dwRead, nullptr))
    {
        MessageBoxUTF8(nullptr, xorstr_("Error read sound file\nFile path:") + strFilePath, _(xorstr_("Error")),
                       MB_OK | MB_ICONERROR | MB_TOPMOST);
        CloseHandle(hFile);

        if (szBuffer)
            delete[] szBuffer;

        return ExitProcess(1);
    }

    DECRYPT_BUFFER(szBuffer, ulSize);

    if (!SoundBuffer.loadFromMemory(szBuffer, ulSize))
    {
        MessageBoxUTF8(nullptr, xorstr_("Error loading sound file from memory\nFile path:") + strFilePath,
                       _(xorstr_("Error")), MB_OK | MB_ICONERROR | MB_TOPMOST);

        if (szBuffer)
            delete[] szBuffer;

        return ExitProcess(1);
    }

    // Cleanup
    delete[] szBuffer;
    strFilePath.clear();
}

void CSFML::LoadSoundFromBuffer(sf::SoundBuffer& SoundBuffer, const SString& strFileName)
{
    WriteDebugEvent(xorstr_("Load sound file - ") + strFileName);

    SString strFilePath = PathJoin(GetMTASABaseDir(), xorstr_("mta"), xorstr_("sfml"), strFileName);

    const auto hFile = CreateFileW(FromUTF8(strFilePath), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

    if (!hFile)
    {
        MessageBoxUTF8(nullptr, xorstr_("Error open sound file\nFile path:") + strFilePath, _(xorstr_("Error")),
                       MB_OK | MB_ICONERROR | MB_TOPMOST);
        CloseHandle(hFile);
        return ExitProcess(1);
    }

    LARGE_INTEGER fs;

    if (!GetFileSizeEx(hFile, &fs))
    {
        MessageBoxUTF8(nullptr, xorstr_("Error read size sound file\nFile path:") + strFilePath, _(xorstr_("Error")),
                       MB_OK | MB_ICONERROR | MB_TOPMOST);
        CloseHandle(hFile);
        return ExitProcess(1);
    }

    unsigned long ulSize = fs.QuadPart;

    auto szBuffer = new char[ulSize];
    DWORD dwRead = 0;

    if (!ReadFile(hFile, szBuffer, ulSize, &dwRead, nullptr))
    {
        MessageBoxUTF8(nullptr, xorstr_("Error read sound file\nFile path:") + strFilePath, _(xorstr_("Error")),
                       MB_OK | MB_ICONERROR | MB_TOPMOST);
        CloseHandle(hFile);

        if (szBuffer)
            delete[] szBuffer;

        return ExitProcess(1);
    }

    CloseHandle(hFile);

    if (!SoundBuffer.loadFromMemory(szBuffer, ulSize))
    {
        MessageBoxUTF8(nullptr, xorstr_("Error loading sound file from memory\nFile path:") + strFilePath,
                       _(xorstr_("Error")), MB_OK | MB_ICONERROR | MB_TOPMOST);

        if (szBuffer)
            delete[] szBuffer;

        return ExitProcess(1);
    }

    // Cleanup
    delete[] szBuffer;
    strFilePath.clear();
}