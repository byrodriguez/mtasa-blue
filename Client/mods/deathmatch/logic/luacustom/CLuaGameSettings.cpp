/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/mods/deathmatch/luacustom/CLuaGameSettings.cpp
 *  PURPOSE:     Lua functions for game settings
 *
 *****************************************************************************/

#include "StdInc.h"
#include "CLuaGameSettings.h"
#include <lua/CLuaCFunctions.h>
#include <lua/CLuaFunctionParser.h>
#include "game/CSettings.h"

void CLuaGameSettings::LoadFunctions()
{
    struct struct_func
    {
        std::string   strFunctionName;
        lua_CFunction iFunction;
    } functions[] = {
        {xorstr_("getSettingsScreenResolutionsAvailable"), GetSettingsScreenResolutionsAvailable},
        {xorstr_("getSettingsScreenResolution"),           GetSettingsScreenResolution},
        {xorstr_("setSettingsScreenResolution"),           SetSettingsScreenResolution},
        {xorstr_("getSettingsScreenWindowed"),             GetSettingsScreenWindowed},
        {xorstr_("setSettingsScreenWindowed"),             SetSettingsScreenWindowed},
        {xorstr_("getSettingsFieldOfView"),                GetSettingsFieldOfView},
        {xorstr_("setSettingsFieldOfView"),                SetSettingsFieldOfView},
        {xorstr_("getSettingsDrawDistance"),               GetSettingsDrawDistance},
        {xorstr_("setSettingsDrawDistance"),               SetSettingsDrawDistance},
        {xorstr_("getSettingsBrightness"),                 GetSettingsBrightness},
        {xorstr_("setSettingsBrightness"),                 SetSettingsBrightness},
        {xorstr_("getSettingsFXQuality"),                  GetSettingsFXQuality},
        {xorstr_("setSettingsFXQuality"),                  SetSettingsFXQuality},
        {xorstr_("getSettingsAnisotropic"),                GetSettingsAnisotropic},
        {xorstr_("setSettingsAnisotropic"),                SetSettingsAnisotropic},
        {xorstr_("getSettingsAntiAliasing"),               GetSettingsAntiAliasing},
        {xorstr_("setSettingsAntiAliasing"),               SetSettingsAntiAliasing},
        {xorstr_("getSettingsVolumetricShadows"),          GetSettingsVolumetricShadows},
        {xorstr_("setSettingsVolumetricShadows"),          SetSettingsVolumetricShadows},
        {xorstr_("getSettingsGrassEffect"),                GetSettingsGrassEffect},
        {xorstr_("setSettingsGrassEffect"),                SetSettingsGrassEffect},
        {xorstr_("getSettingsHeatHazeEffect"),             GetSettingsHeatHazeEffect},
        {xorstr_("setSettingsHeatHazeEffect"),             SetSettingsHeatHazeEffect},
        {xorstr_("getSettingsTyreSmokeParticles"),         GetSettingsTyreSmokeParticles},
        {xorstr_("setSettingsTyreSmokeParticles"),         SetSettingsTyreSmokeParticles},
        {xorstr_("getSettingsHighDetailVehicles"),         GetSettingsHighDetailVehicles},
        {xorstr_("setSettingsHighDetailVehicles"),         SetSettingsHighDetailVehicles},
        {xorstr_("getSettingsHighDetailPeds"),             GetSettingsHighDetailPeds},
        {xorstr_("setSettingsHighDetailPeds"),             SetSettingsHighDetailPeds},
        {xorstr_("getSettingsMasterVolume"),               GetSettingsMasterVolume},
        {xorstr_("setSettingsMasterVolume"),               SetSettingsMasterVolume},
        {xorstr_("getSettingsRadioVolume"),                GetSettingsRadioVolume},
        {xorstr_("setSettingsRadioVolume"),                SetSettingsRadioVolume},
        {xorstr_("getSettingsSFXVolume"),                  GetSettingsSFXVolume},
        {xorstr_("setSettingsSFXVolume"),                  SetSettingsSFXVolume},
        {xorstr_("getSettingsMTAVolume"),                  GetSettingsMTAVolume},
        {xorstr_("setSettingsMTAVolume"),                  SetSettingsMTAVolume},
        {xorstr_("getSettingsVoiceVolume"),                GetSettingsVoiceVolume},
        {xorstr_("setSettingsVoiceVolume"),                SetSettingsVoiceVolume},
        {xorstr_("getSettingsMouseSensitivity"),           GetSettingsMouseSensitivity},
        {xorstr_("setSettingsMouseSensitivity"),           SetSettingsMouseSensitivity},
        {xorstr_("getSettingsVerticalAimSensitivity"),     GetSettingsVerticalAimSensitivity},
        {xorstr_("setSettingsVerticalAimSensitivity"),     SetSettingsVerticalAimSensitivity},
        {xorstr_("getSettingsMouseInverted"),              GetSettingsMouseInverted},
        {xorstr_("setSettingsMouseInverted"),              SetSettingsMouseInverted},
        {xorstr_("getSettingsDynamicPedShadows"),          GetSettingsDynamicPedShadows},
        {xorstr_("getSettingsMotionBlur"),                 GetSettingsMotionBlur},
        {xorstr_("getSettingsCoronaReflections"),          GetSettingsCoronaReflections},
        {xorstr_("getSettingsWin8Color16"),                GetSettingsWin8Color16},
        {xorstr_("getSettingsWin8MouseFix"),               GetSettingsWin8MouseFix},
        {xorstr_("setSettingsDynamicPedShadows"),          SetSettingsDynamicPedShadows},
        {xorstr_("setSettingsMotionBlur"),                 SetSettingsMotionBlur},
        {xorstr_("setSettingsCoronaReflections"),          SetSettingsCoronaReflections},
        {xorstr_("setSettingsWin8Color16"),                SetSettingsWin8Color16},
        {xorstr_("setSettingsWin8MouseFix"),               SetSettingsWin8MouseFix},
        {xorstr_("getSettingsAspectRatio"),                GetSettingsAspectRatio},
        {xorstr_("setSettingsAspectRatio"),                SetSettingsAspectRatio},
        {xorstr_("getSettingsBindKey"),                    GetSettingsBindKey},
        {xorstr_("setSettingsBindKey"),                    SetSettingsBindKey}
    };

    // Add functions
    for (const auto& item : functions)
        CLuaCFunctions::AddFunction(item.strFunctionName.c_str(), item.iFunction);
}

int CLuaGameSettings::GetSettingsScreenResolutionsAvailable(lua_State* luaVM)
{
    const auto pSettings = g_pGame->GetSettings();

    VideoMode vidModemInfo;
    int       vidMode = 0, numVidModes = 0;

    numVidModes = pSettings->GetNumVideoModes();

    lua_createtable(luaVM, 0, numVidModes);
    for (vidMode = 1; vidMode < numVidModes; vidMode++)
    {
        pSettings->GetVideoModeInfo(&vidModemInfo, vidMode);

        // Remove resolutions that will make the gui unusable
        if (vidModemInfo.width <= 1024 || vidModemInfo.height <= 720)
            continue;

        // Check resolution hasn't already been added
        bool bDuplicate = false;
        for (int i = 1; i < vidMode; i++)
        {
            VideoMode info;
            pSettings->GetVideoModeInfo(&info, i);
            if (info.width == vidModemInfo.width && info.height == vidModemInfo.height && info.depth == vidModemInfo.depth)
                bDuplicate = true;
        }
        if (bDuplicate)
            continue;

        // Check resolution is below desktop res unless that is allowed
        if (pSettings->IsUnsafeResolution(vidModemInfo.width, vidModemInfo.height))
            continue;

        lua_pushnumber(luaVM, vidMode);
        lua_pushstring(luaVM, SString(xorstr_("%lu x %lu x %lu"), vidModemInfo.width, vidModemInfo.height, vidModemInfo.depth));
        lua_settable(luaVM, -3);
    }
    return 1;
}

int CLuaGameSettings::GetSettingsScreenResolution(lua_State* luaVM)
{
    int  iNextVideoMode = 0;
    bool bNextWindowed = false;
    bool bNextFullScreenMinimize = false;
    int  iNextFullscreenStyle = 0;

    const auto pSettings = g_pGame->GetSettings();

    g_pCore->GetSettingsScreenResolutionsAvailable(iNextVideoMode, bNextWindowed, bNextFullScreenMinimize, iNextFullscreenStyle);

    VideoMode vidModemInfo;
    int       vidMode = 0, numVidModes = 0;

    numVidModes = pSettings->GetNumVideoModes();

    for (vidMode = 1; vidMode < numVidModes; vidMode++)
    {
        pSettings->GetVideoModeInfo(&vidModemInfo, vidMode);

        if (iNextVideoMode)
            lua_pushnumber(luaVM, iNextVideoMode);

        // Remove resolutions that will make the gui unusable
        if (vidModemInfo.width < 1024 || vidModemInfo.height < 720)
            continue;

        // Check resolution hasn't already been added
        bool bDuplicate = false;
        for (int i = 1; i < vidMode; i++)
        {
            VideoMode info;
            pSettings->GetVideoModeInfo(&info, i);
            if (info.width == vidModemInfo.width && info.height == vidModemInfo.height && info.depth == vidModemInfo.depth)
                bDuplicate = true;
        }
        if (bDuplicate)
            continue;

        // Check resolution is below desktop res unless that is allowed
        if (pSettings->IsUnsafeResolution(vidModemInfo.width, vidModemInfo.height))
            continue;

        VideoMode currentInfo;
        pSettings->GetVideoModeInfo(&currentInfo, iNextVideoMode);

        if (currentInfo.width == vidModemInfo.width && currentInfo.height == vidModemInfo.height && currentInfo.depth == vidModemInfo.depth)
            if (vidMode)
                lua_pushnumber(luaVM, vidMode);
    }

    return 1;
}

int CLuaGameSettings::GetSettingsScreenWindowed(lua_State* luaVM)
{
    int  iNextVideoMode = 0;
    bool bNextWindowed = false;
    bool bNextFullScreenMinimize = false;
    int  iNextFullscreenStyle = 0;

    g_pCore->GetSettingsScreenResolutionsAvailable(iNextVideoMode, bNextWindowed, bNextFullScreenMinimize, iNextFullscreenStyle);

    lua_pushnumber(luaVM, iNextFullscreenStyle);
    return 1;
}

int CLuaGameSettings::GetSettingsBrightness(lua_State* luaVM)
{
    lua_pushnumber(luaVM, g_pGame->GetSettings()->GetBrightness() / 384.f);
    return 1;
}

int CLuaGameSettings::GetSettingsFieldOfView(lua_State* luaVM)
{
    int iFieldOfView = 0;
    g_pCore->GetCVars()->Get(xorstr_("fov"), iFieldOfView);
    lua_pushnumber(luaVM, iFieldOfView);
    return 1;
}

int CLuaGameSettings::GetSettingsDrawDistance(lua_State* luaVM)
{
    lua_pushnumber(luaVM, (g_pGame->GetSettings()->GetDrawDistance() - 0.925f) / 0.875f);
    return 1;
}

int CLuaGameSettings::SetSettingsDrawDistance(lua_State* luaVM)
{
    float fDrawDistance;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(fDrawDistance);

    if (!argStream.HasErrors())
    {
        CGameSettings* pSettings = g_pGame->GetSettings();
        pSettings->SetDrawDistance(fDrawDistance * 0.875f + 0.925f);
        pSettings->Save();

        lua_pushboolean(luaVM, true);
        return 1;
    }
    else
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());

    lua_pushboolean(luaVM, false);
    return 1;
}

int CLuaGameSettings::GetSettingsFXQuality(lua_State* luaVM)
{
    lua_pushnumber(luaVM, g_pGame->GetSettings()->GetFXQuality());
    return 1;
}

int CLuaGameSettings::GetSettingsAnisotropic(lua_State* luaVM)
{
    float fAnisotropic;
    g_pCore->GetCVars()->Get(xorstr_("anisotropic"), fAnisotropic);
    lua_pushnumber(luaVM, fAnisotropic);
    return 1;
}

int CLuaGameSettings::GetSettingsAntiAliasing(lua_State* luaVM)
{
    lua_pushnumber(luaVM, g_pGame->GetSettings()->GetAntiAliasing());
    return 1;
}

int CLuaGameSettings::GetSettingsVolumetricShadows(lua_State* luaVM)
{
    bool bVolumetricShadows;
    g_pCore->GetCVars()->Get(xorstr_("volumetric_shadows"), bVolumetricShadows);
    lua_pushboolean(luaVM, bVolumetricShadows);
    return 1;
}

int CLuaGameSettings::GetSettingsGrassEffect(lua_State* luaVM)
{
    bool bGrassEffect;
    g_pCore->GetCVars()->Get(xorstr_("grass"), bGrassEffect);
    lua_pushboolean(luaVM, bGrassEffect);
    return 1;
}

int CLuaGameSettings::GetSettingsHeatHazeEffect(lua_State* luaVM)
{
    bool bHeatHazeEffect;
    g_pCore->GetCVars()->Get(xorstr_("heat_haze"), bHeatHazeEffect);
    lua_pushboolean(luaVM, bHeatHazeEffect);
    return 1;
}

int CLuaGameSettings::GetSettingsTyreSmokeParticles(lua_State* luaVM)
{
    bool bTyreSmokeParticles;
    g_pCore->GetCVars()->Get(xorstr_("tyre_smoke_enabled"), bTyreSmokeParticles);
    lua_pushboolean(luaVM, bTyreSmokeParticles);
    return 1;
}

int CLuaGameSettings::GetSettingsHighDetailVehicles(lua_State* luaVM)
{
    bool bHighDetailVehicles;
    g_pCore->GetCVars()->Get(xorstr_("high_detail_vehicles"), bHighDetailVehicles);
    lua_pushboolean(luaVM, bHighDetailVehicles);
    return 1;
}

int CLuaGameSettings::GetSettingsHighDetailPeds(lua_State* luaVM)
{
    bool bHighDetailPeds;
    g_pCore->GetCVars()->Get(xorstr_("high_detail_peds"), bHighDetailPeds);
    lua_pushboolean(luaVM, bHighDetailPeds);
    return 1;
}

int CLuaGameSettings::GetSettingsDynamicPedShadows(lua_State* luaVM)
{
    bool bDynamicPedShadows;
    g_pCore->GetCVars()->Get(xorstr_("dynamic_ped_shadows"), bDynamicPedShadows);
    lua_pushboolean(luaVM, bDynamicPedShadows);
    return 1;
}

int CLuaGameSettings::GetSettingsMotionBlur(lua_State* luaVM)
{
    bool bMotionBlur;
    g_pCore->GetCVars()->Get(xorstr_("blur"), bMotionBlur);
    lua_pushboolean(luaVM, bMotionBlur);
    return 1;
}

int CLuaGameSettings::GetSettingsCoronaReflections(lua_State* luaVM)
{
    bool bCoronaReflections = false;
    g_pCore->GetCVars()->Get(xorstr_("corona_reflections"), bCoronaReflections);
    lua_pushboolean(luaVM, bCoronaReflections);
    return 1;
}

int CLuaGameSettings::GetSettingsWin8Color16(lua_State* luaVM)
{
    lua_pushboolean(luaVM, GetApplicationSettingInt(xorstr_("Win8Color16")));
    return 1;
}

int CLuaGameSettings::GetSettingsWin8MouseFix(lua_State* luaVM)
{
    lua_pushboolean(luaVM, GetApplicationSettingInt(xorstr_("Win8MouseFix")));
    return 1;
}

int CLuaGameSettings::GetSettingsMasterVolume(lua_State* luaVM)
{
    float fMasterVolume = 0.0f;
    g_pCore->GetCVars()->Get(xorstr_("mastervolume"), fMasterVolume);
    lua_pushnumber(luaVM, fMasterVolume);
    return 1;
}

int CLuaGameSettings::GetSettingsSFXVolume(lua_State* luaVM)
{
    lua_pushnumber(luaVM, g_pGame->GetSettings()->GetSFXVolume() / 64.f);
    return 1;
}

int CLuaGameSettings::GetSettingsMTAVolume(lua_State* luaVM)
{
    float fMTAVolume = 0.0f;
    g_pCore->GetCVars()->Get(xorstr_("mtavolume"), fMTAVolume);
    lua_pushnumber(luaVM, fMTAVolume);
    return 1;
}

int CLuaGameSettings::GetSettingsRadioVolume(lua_State* luaVM)
{
    lua_pushnumber(luaVM, g_pGame->GetSettings()->GetRadioVolume() * 0.015625f);
    return 1;
}

int CLuaGameSettings::GetSettingsVoiceVolume(lua_State* luaVM)
{
    float fVoiceVolume;
    g_pCore->GetCVars()->Get(xorstr_("voicevolume"), fVoiceVolume);
    lua_pushnumber(luaVM, fVoiceVolume);
    return 1;
}

int CLuaGameSettings::GetSettingsMouseSensitivity(lua_State* luaVM)
{
    lua_pushnumber(luaVM, g_pGame->GetSettings()->GetMouseSensitivity());
    return 1;
}

int CLuaGameSettings::GetSettingsVerticalAimSensitivity(lua_State* luaVM)
{
    lua_pushnumber(luaVM, g_pCore->GetGame()->GetControllerConfigManager()->GetVerticalAimSensitivity());
    return 1;
}

int CLuaGameSettings::GetSettingsMouseInverted(lua_State* luaVM)
{
    bool bMouseInverted = false;
    g_pCore->GetCVars()->Get(xorstr_("invert_mouse"), bMouseInverted);
    lua_pushboolean(luaVM, bMouseInverted);
    return 1;
}

int CLuaGameSettings::SetSettingsScreenResolution(lua_State* luaVM)
{
    int  iNextVideoMode = 0;
    bool bNextWindowed = false;
    bool bNextFullScreenMinimize = false;
    int  iNextFullscreenStyle = 0;

    g_pCore->GetSettingsScreenResolutionsAvailable(iNextVideoMode, bNextWindowed, bNextFullScreenMinimize, iNextFullscreenStyle);

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(iNextVideoMode);

    if (!argStream.HasErrors())
    {
        g_pCore->SetSettingsScreenResolutionsAvailable(iNextVideoMode, bNextWindowed, bNextFullScreenMinimize, iNextFullscreenStyle);
        lua_pushboolean(luaVM, true);
        return 1;
    }
    else
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());

    lua_pushboolean(luaVM, false);
    return 1;
}

int CLuaGameSettings::SetSettingsScreenWindowed(lua_State* luaVM)
{
    int  iNextVideoMode = 0;
    bool bNextWindowed = false;
    bool bNextFullScreenMinimize = false;
    int  iNextFullscreenStyle = 0;

    g_pCore->GetSettingsScreenResolutionsAvailable(iNextVideoMode, bNextWindowed, bNextFullScreenMinimize, iNextFullscreenStyle);

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(iNextFullscreenStyle);

    if (!argStream.HasErrors())
    {
        if (iNextFullscreenStyle == 1)
            bNextWindowed = true;
        else if (iNextFullscreenStyle == 2)
            bNextFullScreenMinimize = true;

        g_pCore->SetSettingsScreenResolutionsAvailable(iNextVideoMode, bNextWindowed, bNextFullScreenMinimize, iNextFullscreenStyle);

        lua_pushboolean(luaVM, true);
        return 1;
    }
    else
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());

    lua_pushboolean(luaVM, false);
    return 1;
}

int CLuaGameSettings::SetSettingsBrightness(lua_State* luaVM)
{
    float fBrightness = 0;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(fBrightness);

    if (!argStream.HasErrors())
    {
        auto pSettings = g_pGame->GetSettings();
        pSettings->SetBrightness(static_cast<unsigned int>(fBrightness * 384.f));
        pSettings->Save();

        lua_pushboolean(luaVM, true);
        return 1;
    }
    else
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());

    lua_pushboolean(luaVM, false);
    return 1;
}

int CLuaGameSettings::SetSettingsFieldOfView(lua_State* luaVM)
{
    int iFieldOfView = 0;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(iFieldOfView);

    if (!argStream.HasErrors())
    {
        const auto pSettings = g_pGame->GetSettings();
        g_pCore->GetCVars()->Set(xorstr_("fov"), iFieldOfView);
        pSettings->UpdateFieldOfViewFromSettings();
        pSettings->Save();
        lua_pushboolean(luaVM, true);
        return 1;
    }
    else
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());

    lua_pushboolean(luaVM, false);
    return 1;
}

int CLuaGameSettings::SetSettingsFXQuality(lua_State* luaVM)
{
    int iFXQuality = 0;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(iFXQuality);

    if (!argStream.HasErrors())
    {
        const auto pSettings = g_pGame->GetSettings();
        pSettings->SetFXQuality(iFXQuality);
        pSettings->Save();
        lua_pushboolean(luaVM, true);
        return 1;
    }
    else
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());

    lua_pushboolean(luaVM, false);
    return 1;
}

int CLuaGameSettings::SetSettingsAnisotropic(lua_State* luaVM)
{
    int iAnisotropic;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(iAnisotropic);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    g_pCore->GetCVars()->Set(xorstr_("anisotropic"), iAnisotropic);
    g_pGame->GetSettings()->Save();
    lua_pushboolean(luaVM, true);
    return 1;
}

int CLuaGameSettings::SetSettingsAntiAliasing(lua_State* luaVM)
{
    int iAntiAliasing = 0;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(iAntiAliasing);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());

        lua_pushboolean(luaVM, false);
        return 1;
    }

    auto pSettings = g_pGame->GetSettings();
    pSettings->SetAntiAliasing(iAntiAliasing, true);
    pSettings->Save();
    lua_pushboolean(luaVM, true);
    return 1;
}

int CLuaGameSettings::SetSettingsVolumetricShadows(lua_State* luaVM)
{
    bool bVolumetricShadows;

    CScriptArgReader argStream(luaVM);
    argStream.ReadBool(bVolumetricShadows);

    if (!argStream.HasErrors())
    {
        CGameSettings* pSettings = g_pGame->GetSettings();
        g_pCore->GetCVars()->Set(xorstr_("volumetric_shadows"), bVolumetricShadows);
        pSettings->SetVolumetricShadowsEnabled(bVolumetricShadows);
        pSettings->Save();
        lua_pushboolean(luaVM, true);
        return 1;
    }
    else
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());

    lua_pushboolean(luaVM, false);
    return 1;
}

int CLuaGameSettings::SetSettingsGrassEffect(lua_State* luaVM)
{
    bool bGrassEffect;

    CScriptArgReader argStream(luaVM);
    argStream.ReadBool(bGrassEffect);

    if (!argStream.HasErrors())
    {
        CGameSettings* pSettings = g_pGame->GetSettings();
        g_pCore->GetCVars()->Set(xorstr_("grass"), bGrassEffect);
        pSettings->SetGrassEnabled(bGrassEffect);
        pSettings->Save();
        lua_pushboolean(luaVM, true);
        return 1;
    }
    else
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());

    lua_pushboolean(luaVM, false);
    return 1;
}

int CLuaGameSettings::SetSettingsHeatHazeEffect(lua_State* luaVM)
{
    bool bHeatHazeEffect;

    CScriptArgReader argStream(luaVM);
    argStream.ReadBool(bHeatHazeEffect);

    if (!argStream.HasErrors())
    {
        CGameSettings* pSettings = g_pGame->GetSettings();
        g_pCore->GetCVars()->Set(xorstr_("heat_haze"), bHeatHazeEffect);
        g_pCore->GetMultiplayer()->SetHeatHazeEnabled(bHeatHazeEffect);
        pSettings->Save();
        lua_pushboolean(luaVM, true);
        return 1;
    }
    else
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());

    lua_pushboolean(luaVM, false);
    return 1;
}

int CLuaGameSettings::SetSettingsTyreSmokeParticles(lua_State* luaVM)
{
    bool bTyreSmokeParticles;

    CScriptArgReader argStream(luaVM);
    argStream.ReadBool(bTyreSmokeParticles);

    if (!argStream.HasErrors())
    {
        CGameSettings* pSettings = g_pGame->GetSettings();
        g_pCore->GetCVars()->Set(xorstr_("tyre_smoke_enabled"), bTyreSmokeParticles);
        g_pCore->GetMultiplayer()->SetTyreSmokeEnabled(bTyreSmokeParticles);
        pSettings->Save();
        lua_pushboolean(luaVM, true);
        return 1;
    }
    else
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());

    lua_pushboolean(luaVM, false);
    return 1;
}

int CLuaGameSettings::SetSettingsMasterVolume(lua_State* luaVM)
{
    float fMasterVolume;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(fMasterVolume);

    if (!argStream.HasErrors())
    {
        CGameSettings* pSettings = g_pGame->GetSettings();
        g_pCore->GetCVars()->Set(xorstr_("mastervolume"), fMasterVolume);
        pSettings->Save();
        lua_pushboolean(luaVM, true);
        return 1;
    }
    else
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());

    lua_pushboolean(luaVM, false);
    return 1;
}

int CLuaGameSettings::SetSettingsMTAVolume(lua_State* luaVM)
{
    float fMTAVolume;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(fMTAVolume);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    auto pSettings = g_pGame->GetSettings();
    g_pCore->GetCVars()->Set(xorstr_("mtavolume"), fMTAVolume);
    pSettings->Save();
    lua_pushboolean(luaVM, true);
    return 1;
}

int CLuaGameSettings::SetSettingsSFXVolume(lua_State* luaVM)
{
    float fSFXVolume;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(fSFXVolume);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    float fMasterVolume;
    g_pCore->GetCVars()->Get(xorstr_("mastervolume"), fMasterVolume);

    auto pSettings = g_pGame->GetSettings();
    pSettings->SetSFXVolume(static_cast<unsigned char>(fSFXVolume * fMasterVolume * 64.f));
    pSettings->Save();
    lua_pushboolean(luaVM, true);
    return 1;
}

int CLuaGameSettings::SetSettingsRadioVolume(lua_State* luaVM)
{
    float fRadioVolume;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(fRadioVolume);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    float fMasterVolume;
    g_pCore->GetCVars()->Get(xorstr_("mastervolume"), fMasterVolume);

    auto pSettings = g_pGame->GetSettings();
    pSettings->SetRadioVolume(static_cast<unsigned char>(fRadioVolume * fMasterVolume * 64.f));
    pSettings->Save();
    lua_pushboolean(luaVM, true);
    return 1;
}

int CLuaGameSettings::SetSettingsVoiceVolume(lua_State* luaVM)
{
    float fVoiceVolume;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(fVoiceVolume);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    auto pSettings = g_pGame->GetSettings();
    g_pCore->GetCVars()->Set(xorstr_("voicevolume"), fVoiceVolume);
    pSettings->Save();
    lua_pushboolean(luaVM, true);
    return 1;
}

int CLuaGameSettings::SetSettingsMouseSensitivity(lua_State* luaVM)
{
    float fMouseSensitivity;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(fMouseSensitivity);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    auto pSettings = g_pGame->GetSettings();
    pSettings->SetMouseSensitivity(fMouseSensitivity);
    pSettings->Save();
    lua_pushboolean(luaVM, true);
    return 1;
}

int CLuaGameSettings::SetSettingsVerticalAimSensitivity(lua_State* luaVM)
{
    float fVerticalAimSensitivity;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(fVerticalAimSensitivity);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    auto pController = g_pCore->GetGame()->GetControllerConfigManager();
    pController->SetVerticalAimSensitivity(fVerticalAimSensitivity);
    g_pCore->GetCVars()->Set(xorstr_("vertical_aim_sensitivity"), pController->GetVerticalAimSensitivityRawValue());
    g_pGame->GetSettings()->Save();
    lua_pushboolean(luaVM, true);
    return 1;
}

int CLuaGameSettings::SetSettingsMouseInverted(lua_State* luaVM)
{
    bool bMouseInverted;

    CScriptArgReader argStream(luaVM);
    argStream.ReadBool(bMouseInverted);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    g_pCore->GetCVars()->Set(xorstr_("invert_mouse"), bMouseInverted);
    g_pCore->GetGame()->GetControllerConfigManager()->SetMouseInverted(bMouseInverted);
    g_pGame->GetSettings()->Save();
    lua_pushboolean(luaVM, true);
    return 1;
}

int CLuaGameSettings::SetSettingsHighDetailVehicles(lua_State* luaVM)
{
    bool bHighDetailVehicles;

    CScriptArgReader argStream(luaVM);
    argStream.ReadBool(bHighDetailVehicles);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    auto pSettings = g_pGame->GetSettings();
    g_pCore->GetCVars()->Set(xorstr_("high_detail_vehicles"), bHighDetailVehicles);
    pSettings->ResetVehiclesLODDistance(false);
    pSettings->Save();
    lua_pushboolean(luaVM, true);
    return 1;
}

int CLuaGameSettings::SetSettingsHighDetailPeds(lua_State* luaVM)
{
    bool bHighDetailPeds;

    CScriptArgReader argStream(luaVM);
    argStream.ReadBool(bHighDetailPeds);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    auto pSettings = g_pGame->GetSettings();
    g_pCore->GetCVars()->Set(xorstr_("high_detail_peds"), bHighDetailPeds);
    pSettings->ResetPedsLODDistance(false);
    pSettings->Save();
    lua_pushboolean(luaVM, true);
    return 1;
}

int CLuaGameSettings::SetSettingsDynamicPedShadows(lua_State* luaVM)
{
    bool bDynamicPedShadows = false;

    CScriptArgReader argStream(luaVM);
    argStream.ReadBool(bDynamicPedShadows);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    auto pSettings = g_pGame->GetSettings();
    g_pCore->GetCVars()->Set(xorstr_("dynamic_ped_shadows"), bDynamicPedShadows);
    pSettings->SetDynamicPedShadowsEnabled(bDynamicPedShadows);
    pSettings->Save();
    lua_pushboolean(luaVM, true);
    return 1;
}

int CLuaGameSettings::SetSettingsMotionBlur(lua_State* luaVM)            // Сделать set
{
    bool bMotionBlur = false;

    CScriptArgReader argStream(luaVM);
    argStream.ReadBool(bMotionBlur);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    auto pSettings = g_pGame->GetSettings();
    g_pCore->GetCVars()->Set(xorstr_("blur"), bMotionBlur);
    pSettings->ResetBlurEnabled();
    pSettings->Save();
    lua_pushboolean(luaVM, true);
    return 1;
}

int CLuaGameSettings::SetSettingsCoronaReflections(lua_State* luaVM)            // Сделать set
{
    bool bCoronaReflections = false;

    CScriptArgReader argStream(luaVM);
    argStream.ReadBool(bCoronaReflections);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    const auto pSettings = g_pGame->GetSettings();
    g_pCore->GetCVars()->Set(xorstr_("corona_reflections"), bCoronaReflections);
    pSettings->ResetCoronaReflectionsEnabled();
    pSettings->Save();
    lua_pushboolean(luaVM, true);
    return 1;
}

int CLuaGameSettings::SetSettingsWin8Color16(lua_State* luaVM)            // Сделать set
{
    bool bWin8Color16 = false;

    CScriptArgReader argStream(luaVM);
    argStream.ReadBool(bWin8Color16);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    SetApplicationSettingInt(xorstr_("Win8Color16"), bWin8Color16);
    g_pGame->GetSettings()->Save();
    lua_pushboolean(luaVM, true);
    return 1;
}

int CLuaGameSettings::SetSettingsWin8MouseFix(lua_State* luaVM)            // Сделать set
{
    bool bWin8MouseFix = false;

    CScriptArgReader argStream(luaVM);
    argStream.ReadBool(bWin8MouseFix);

    if (!argStream.HasErrors())
    {
        SetApplicationSettingInt(xorstr_("Win8MouseFix"), bWin8MouseFix);
        g_pGame->GetSettings()->Save();
        lua_pushboolean(luaVM, true);
        return 1;
    }
    else
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());

    lua_pushboolean(luaVM, false);
    return 1;
}

int CLuaGameSettings::GetSettingsAspectRatio(lua_State* luaVM)
{
    int iAspectRatio = 0;
    int iResult = 0;

    g_pCore->GetCVars()->Get(xorstr_("aspect_ratio"), iAspectRatio);

    if (iAspectRatio == 1)
        iResult = 1;
    else if (iAspectRatio == 2)
        iResult = 3;
    else if (iAspectRatio == 3)
        iResult = 2;

    lua_pushnumber(luaVM, iResult);
    return 1;
}

int CLuaGameSettings::SetSettingsAspectRatio(lua_State* luaVM)
{
    int iAspectRatio = 0;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(iAspectRatio);

    if (!argStream.HasErrors())
    {
        const auto pCVars = g_pCore->GetCVars();
        const auto pSettings = g_pGame->GetSettings();

        int  iResult = pCVars->GetValue<int>(xorstr_("aspect_ratio"));
        bool bHudMatchAspectRatio = false;

        if (iAspectRatio == 0)
            iResult = 0;
        else if (iAspectRatio == 1)
            iResult = 1;
        else if (iAspectRatio == 2)
            iResult = 3;
        else if (iAspectRatio == 3)
            iResult = 2;

        pCVars->Get(xorstr_("hud_match_aspect_ratio"), bHudMatchAspectRatio);
        pCVars->Set(xorstr_("aspect_ratio"), iResult);
        pSettings->SetAspectRatio((eAspectRatio)pCVars->GetValue<int>(xorstr_("aspect_ratio")), bHudMatchAspectRatio);
        pSettings->Save();
        lua_pushboolean(luaVM, true);
        return 1;
    }
    else
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());

    lua_pushboolean(luaVM, false);
    return 1;
}

int CLuaGameSettings::GetSettingsBindKey(lua_State* luaVM)
{
    SString strControl;

    CScriptArgReader argStream(luaVM);
    argStream.ReadString(strControl);

    if (!argStream.HasErrors())
    {
        SBindableKey* pBind[4];
        if (g_pCore->GetKeyBinds()->GetSettingsBindKey(std::move(strControl), pBind))
        {
            int iPush = 1;
            if (pBind[iPush]->szKey)
                lua_pushstring(luaVM, pBind[iPush]->szKey);

            iPush += 1;
            if (pBind[iPush]->szKey)
                lua_pushstring(luaVM, pBind[iPush]->szKey);
            else
                iPush -= 1;

            return iPush;
        }
    }
    else
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());

    lua_pushboolean(luaVM, false);
    return 1;
}

int CLuaGameSettings::SetSettingsBindKey(lua_State* luaVM)
{
    SString strKey;
    SString strValue;
    bool    bSecondKey;

    CScriptArgReader argStream(luaVM);
    argStream.ReadString(strKey);
    argStream.ReadString(strValue);
    argStream.ReadBool(bSecondKey, false);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushboolean(luaVM, false);
        return 1;
    }

    lua_pushboolean(luaVM, g_pCore->GetKeyBinds()->SetSettingsBindKey(std::move(strKey), bSecondKey ? "" : std::move(strValue),
                                                                      bSecondKey ? std::move(strValue) : ""));
    return 1;
}