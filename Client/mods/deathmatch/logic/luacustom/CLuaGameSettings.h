/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/mods/deathmatch/luacustom/CLuaGameSettings.h
 *  PURPOSE:     Lua functions for game settings
 *
 *****************************************************************************/

#pragma once

#include <luadefs/CLuaDefs.h>
#include <lua/CLuaMultiReturn.h>

class CLuaGameSettings : public CLuaDefs
{
public:
	static void LoadFunctions();

    LUA_DECLARE(GetSettingsScreenResolutionsAvailable);
    LUA_DECLARE(GetSettingsScreenResolution);
    LUA_DECLARE(GetSettingsScreenWindowed);
    LUA_DECLARE(GetSettingsBrightness);
    LUA_DECLARE(GetSettingsFieldOfView);
    LUA_DECLARE(GetSettingsDrawDistance);
    LUA_DECLARE(SetSettingsDrawDistance);
    LUA_DECLARE(GetSettingsDynamicPedShadows);
    LUA_DECLARE(GetSettingsMotionBlur);
    LUA_DECLARE(GetSettingsCoronaReflections);
    LUA_DECLARE(GetSettingsWin8Color16);
    LUA_DECLARE(GetSettingsWin8MouseFix);
    LUA_DECLARE(SetSettingsDynamicPedShadows);
    LUA_DECLARE(SetSettingsMotionBlur);
    LUA_DECLARE(SetSettingsCoronaReflections);
    LUA_DECLARE(SetSettingsWin8Color16);
    LUA_DECLARE(SetSettingsWin8MouseFix);
    LUA_DECLARE(GetSettingsFXQuality);
    LUA_DECLARE(GetSettingsAnisotropic);
    LUA_DECLARE(GetSettingsAntiAliasing);
    LUA_DECLARE(GetSettingsVolumetricShadows);
    LUA_DECLARE(GetSettingsGrassEffect);
    LUA_DECLARE(GetSettingsHeatHazeEffect);
    LUA_DECLARE(GetSettingsTyreSmokeParticles);
    LUA_DECLARE(GetSettingsHighDetailVehicles);
    LUA_DECLARE(GetSettingsHighDetailPeds);
    LUA_DECLARE(GetSettingsMasterVolume);
    LUA_DECLARE(GetSettingsSFXVolume);
    LUA_DECLARE(GetSettingsMTAVolume);
    LUA_DECLARE(GetSettingsRadioVolume);
    LUA_DECLARE(GetSettingsVoiceVolume);
    LUA_DECLARE(GetSettingsMouseSensitivity);
    LUA_DECLARE(GetSettingsVerticalAimSensitivity);
    LUA_DECLARE(GetSettingsMouseInverted);
    LUA_DECLARE(SetSettingsScreenResolution);
    LUA_DECLARE(SetSettingsScreenWindowed);
    LUA_DECLARE(SetSettingsBrightness);
    LUA_DECLARE(SetSettingsFieldOfView);
    LUA_DECLARE(SetSettingsFXQuality);
    LUA_DECLARE(SetSettingsAnisotropic);
    LUA_DECLARE(SetSettingsAntiAliasing);
    LUA_DECLARE(SetSettingsVolumetricShadows);
    LUA_DECLARE(SetSettingsGrassEffect);
    LUA_DECLARE(SetSettingsHeatHazeEffect);
    LUA_DECLARE(SetSettingsTyreSmokeParticles);
    LUA_DECLARE(SetSettingsMasterVolume);
    LUA_DECLARE(SetSettingsMTAVolume);
    LUA_DECLARE(SetSettingsSFXVolume);
    LUA_DECLARE(SetSettingsRadioVolume);
    LUA_DECLARE(SetSettingsVoiceVolume);
    LUA_DECLARE(SetSettingsMouseSensitivity);
    LUA_DECLARE(SetSettingsVerticalAimSensitivity);
    LUA_DECLARE(SetSettingsMouseInverted);
    LUA_DECLARE(SetSettingsHighDetailVehicles);
    LUA_DECLARE(SetSettingsHighDetailPeds);
    LUA_DECLARE(GetSettingsAspectRatio);
    LUA_DECLARE(SetSettingsAspectRatio);

    LUA_DECLARE(GetSettingsBindKey);
    LUA_DECLARE(SetSettingsBindKey);
};