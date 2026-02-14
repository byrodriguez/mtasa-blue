/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/Core.cpp
 *  PURPOSE:     Core library entry point
 *
 *  Multi Theft Auto is available from https://multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"
#include <filesystem>
#define DECLARE_PROFILER_SECTION_Core
#include "profiler/SharedUtil.Profiler.h"
#define UTF8_FILE_HOOKS_PERSONALITY_Core
#include "SharedUtil.Win32Utf8FileHooks.hpp"

#define CORE_API extern "C" __declspec(dllexport)

namespace fs = std::filesystem;

CCore*           g_pCore = nullptr;
CGraphics*       g_pGraphics = nullptr;
CConnectManager* g_pConnectManager = nullptr;
CLocalization*   g_pLocalization = nullptr;

HINSTANCE g_hModule = nullptr;

fs::path g_gtaDirectory;
fs::path g_mtaDirectory;

BOOL WINAPI DllMain(HINSTANCE dll, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        g_hModule = dll;
        DisableThreadLibraryCalls(dll);
        AddUtf8FileHooks();
    }
    else if (reason == DLL_PROCESS_DETACH)
    {
        RemoveUtf8FileHooks();

        if (IsGTAProcess())
        {
            // For now, ExitProcess if any destruction is attempted (or we'll crash)
            ExitProcess(0);

            if (g_pCore)
            {
                AddReportLog(7102, xorstr_("Core - PROCESS_DETACH"));

                delete g_pCore;
                g_pCore = nullptr;
            }
        }
    }

    return TRUE;
}

CORE_API void SetMTADirectory(const wchar_t* path, size_t length)
{
    if (!g_mtaDirectory.empty() || !path || !path[0] || !length)
        return;

    g_mtaDirectory.assign(std::wstring_view{path, length});
}

CORE_API void SetGTADirectory(const wchar_t* path, size_t length)
{
    if (!g_gtaDirectory.empty() || !path || !path[0] || !length)
        return;

    g_gtaDirectory.assign(std::wstring_view{path, length});
}

CORE_API int InitializeCore()
{
    if (g_pCore)
        return 1;

    if (!IsGTAProcess())
        return 2;

    if (g_mtaDirectory.empty())
        return 3;

    if (g_gtaDirectory.empty())
        return 4;

    // Group our processes and windows under a single taskbar button
    SetCurrentProcessExplicitAppUserModelID(xorstr_(L"byrodriguez"));

    WriteDebugEvent(SString(xorstr_("ModuleFileName: %s"), *GetLaunchPathFilename()));

    /*
    const auto& strLoaderPath = PathJoin(GetMTASABaseDir(), xorstr_("mta"), xorstr_("loader.dll"));
    if (!CMD5Hasher::CalculateHexString(strLoaderPath).CompareI(xorstr_("AF51E883299B419183DC7782C137B244")))
    {
        // MessageBox(nullptr, xorstr_("loader.dll Hack!"), _(xorstr_("Error")), MB_OK | MB_ICONERROR | MB_TOPMOST);
      //  TerminateProcess(GetCurrentProcess(), 9);
    }

    const auto& strGTASAPath = PathJoin(GetCommonRegistryValue(xorstr_(""), xorstr_("GTA:SA Path")), xorstr_("gta_sa.exe"));
    if (!CMD5Hasher::CalculateHexString(strGTASAPath).CompareI(xorstr_("E9AD8313D5E3E5A6889907B76C500FC8")))
    {
        MessageBox(nullptr, xorstr_("gta_sa.exe Hack!"), _(xorstr_("Error")), MB_OK | MB_ICONERROR | MB_TOPMOST);
        TerminateProcess(GetCurrentProcess(), 9);
    }*/

    g_pCore = new CCore;

    return 0;
}
