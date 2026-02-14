/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto v1.0
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        launch/Main.cpp
 *  PURPOSE:     Unchanging .exe that doesn't change
 *
 *  Multi Theft Auto is available from http://www.multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"
#include <ShellScalingApi.h>
#include "SharedUtil.Xorstr.hpp"

 /*
     IMPORTANT

     If this project changes, a new release build should be copied into
     the Shared\data\launchers directory.

     The .exe in Shared\data\launchers will be used by the installer and updater.

     (set flag.new_client_exe on the build server to generate new exe)
 */

 ///////////////////////////////////////////////////////////////
 //
 // WinMain
 //
 //
 //
 ///////////////////////////////////////////////////////////////
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    if (!IsWindowsXPSP3OrGreater())
    {
        BrowseToSolution(xorstr_("launch-xpsp3-check"), ASK_GO_ONLINE, xorstr_("This version of MTA requires Windows XP SP3 or later"));
        return 1;
    }

    // Group our processes and windows under a single taskbar button
    SetCurrentProcessExplicitAppUserModelID(xorstr_(L"byrodriguez"));

    // Load the loader.dll and continue the load
#ifdef MTA_DEBUG
    SString strLoaderDllFilename = "loader_d.dll";
#else
    SString strLoaderDllFilename = xorstr_("loader.dll");
#endif

    SString strMTASAPath = PathJoin(GetLaunchPath(), xorstr_("mta"));
    SString strLoaderDllPathFilename = PathJoin(strMTASAPath, strLoaderDllFilename);

    // No Windows error box during first load attempt
    DWORD   dwPrevMode = SetErrorMode(SEM_FAILCRITICALERRORS);
    HMODULE hModule = LoadLibraryW(FromUTF8(strLoaderDllPathFilename));
    DWORD   dwLoadLibraryError = GetLastError();
    SetErrorMode(dwPrevMode);

    if (!hModule)
    {
        // Retry using MTA current directory
        SetCurrentDirectoryW(FromUTF8(strMTASAPath));
        hModule = LoadLibraryW(FromUTF8(strLoaderDllPathFilename));
        dwLoadLibraryError = GetLastError();
        if (hModule)
        {
            AddReportLog(5712, SString(xorstr_("LoadLibrary '%s' succeeded on change to directory '%s'"), *strLoaderDllFilename, *strMTASAPath));
        }
    }

    int iReturnCode = 0;
    if (hModule)
    {
        //SString lpCmdLineNew = SString(std::string(lpCmdLine) + std::string(xorstr_("FJJG98EJG98RJG7KWSSE")));
       // lpCmdLine = (LPSTR)lpCmdLineNew.c_str();

        // Find and call DoWinMain
        typedef int (*PFNDOWINMAIN)(HINSTANCE, HINSTANCE, LPSTR, int);
        PFNDOWINMAIN pfnDoWinMain = static_cast<PFNDOWINMAIN>(static_cast<PVOID>(GetProcAddress(hModule, xorstr_("DoWinMain"))));
        if (pfnDoWinMain)
            iReturnCode = pfnDoWinMain(hInstance, hPrevInstance, lpCmdLine, nCmdShow);

        FreeLibrary(hModule);
    }
    else
    {
        iReturnCode = 1;
        SString strError = GetSystemErrorMessage(dwLoadLibraryError);
        SString strMessage(xorstr_("Failed to load: '%s'\n\n%s"), *strLoaderDllPathFilename, *strError);
        AddReportLog(5711, strMessage);

        // Error could be due to missing VC Redist.
        // Online help page will have VC Redist download link.
        BrowseToSolution(xorstr_("loader-dll-not-loadable"), ASK_GO_ONLINE, strMessage);
    }

    return iReturnCode;
}
