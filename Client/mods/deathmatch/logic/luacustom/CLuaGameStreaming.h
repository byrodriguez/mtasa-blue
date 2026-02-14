/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/mods/deathmatch/luacustom/CLuaGameStreaming.cpp
 *  PURPOSE:     Lua functions for game streaming
 *
 *****************************************************************************/

#pragma once

#include <luadefs/CLuaDefs.h>
#include <lua/CLuaMultiReturn.h>

class CLuaGameStreaming : public CLuaDefs
{
public:
	static void LoadFunctions();

    LUA_DECLARE(GetModelRefCount);
    LUA_DECLARE(GetClientStreamingMemory); // 2 Variant 'GetMaxStreamingMemory'

    LUA_DECLARE(GetClientDrawDistance);
    LUA_DECLARE(SetClientDrawDistance);

    LUA_DECLARE(RemoveModelFromMemory);
    LUA_DECLARE(GetLoadedModelsInMemory);

    LUA_DECLARE(GetMaxStreamingMemory);
    LUA_DECLARE(GetStreamingMemory);
    LUA_DECLARE(TakeOffStreamMemory);
};