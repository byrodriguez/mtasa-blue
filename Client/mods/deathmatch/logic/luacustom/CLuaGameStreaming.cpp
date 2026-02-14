/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/mods/deathmatch/luacustom/CLuaGameStreaming.cpp
 *  PURPOSE:     Lua functions for game streaming
 *
 *****************************************************************************/

#include "StdInc.h"
#include "CLuaGameStreaming.h"
#include <lua/CLuaCFunctions.h>
#include <lua/CLuaFunctionParser.h>
#include "game/CStreaming.h"
#include "game/CSettings.h"

void CLuaGameStreaming::LoadFunctions()
{
    struct struct_func
    {
        std::string   strFunctionName;
        lua_CFunction iFunction;
    } functions[] = {
        {xorstr_("takeOffStreamMemory"), TakeOffStreamMemory},

        {xorstr_("getMaxStreamingMemory"), GetMaxStreamingMemory},
        {xorstr_("getStreamingMemory"),    GetStreamingMemory},

        {xorstr_("getMaxStreamMemory"), GetMaxStreamingMemory},
        {xorstr_("getStreamMemory"),    GetStreamingMemory},
        {xorstr_("removeModel"),   RemoveModelFromMemory},

        {xorstr_("removeModelFromMemory"),   RemoveModelFromMemory},
        {xorstr_("getLoadedModelsInMemory"), GetLoadedModelsInMemory},

        {xorstr_("getModelRefCount"),         GetModelRefCount},
        {xorstr_("getClientStreamingMemory"), GetClientStreamingMemory},

        {xorstr_("getClientDrawDistance"), GetClientDrawDistance},
        {xorstr_("setClientDrawDistance"), SetClientDrawDistance}
    };

    // Add functions
    for (const auto& item : functions)
        CLuaCFunctions::AddFunction(item.strFunctionName.c_str(), item.iFunction);
}

int CLuaGameStreaming::RemoveModelFromMemory(lua_State* luaVM)
{
    ushort usModel;
    bool   bRef;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(usModel);
    argStream.ReadBool(bRef, false);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        return 0;
    }

    auto pModelInfo = g_pGame->GetModelInfo(usModel);

    if (pModelInfo)
    {
        g_pClientGame->RestreamModel(usModel);
    }

    return 0;
}

int CLuaGameStreaming::GetLoadedModelsInMemory(lua_State* luaVM)
{
    int32_t iIndex = 0;

    lua_createtable(luaVM, 0, 1);

    for (int32_t iModel = 0; iModel < g_pGame->GetCountOfAllFileIDs(); iModel++)
    {
        auto pModelInfo = g_pGame->GetModelInfo(iModel);

        if (pModelInfo)
        {
            lua_pushnumber(luaVM, iIndex++);
            lua_pushnumber(luaVM, iModel);
            lua_settable(luaVM, -3);
        }
        else
        {
            lua_pushnumber(luaVM, iIndex++);
            lua_pushboolean(luaVM, false);
            lua_settable(luaVM, -3);
        }
    }

    return 1;
}

int CLuaGameStreaming::GetMaxStreamingMemory(lua_State* luaVM)
{
    const auto uiMaxMemory = g_pGame->GetStreaming()->GetMaxMemory();
    lua_pushnumber(luaVM, uiMaxMemory);
    return 1;
}

int CLuaGameStreaming::TakeOffStreamMemory(lua_State* luaVM)
{
    std::uint32_t uiBytes;
    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(uiBytes);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        return 0;
    }

    g_pGame->GetStreaming()->MakeSpaceFor(uiBytes);

    return 0;
}

int CLuaGameStreaming::GetStreamingMemory(lua_State* luaVM)
{
    const auto uiMaxMemory = g_pGame->GetStreaming()->GetMemoryUsed();
    lua_pushnumber(luaVM, uiMaxMemory);
    return 1;
}

int CLuaGameStreaming::GetModelRefCount(lua_State* luaVM)
{
    ushort usModel = 0;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(usModel);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        lua_pushnumber(luaVM, 0);
        return 1;
    }

    auto pModelInfo = g_pGame->GetModelInfo(usModel);

    if (pModelInfo)
    {
        lua_pushnumber(luaVM, pModelInfo->GetRefCount());
    }
    else
    {
        lua_pushnumber(luaVM, 0);
    }

    return 1;
}

int CLuaGameStreaming::GetClientStreamingMemory(lua_State* luaVM)
{
    lua_pushnumber(luaVM, g_pMultiplayer->GetLimits()->GetStreamingMemory());
    return 1;
}

int CLuaGameStreaming::GetClientDrawDistance(lua_State* luaVM)
{
    lua_pushnumber(luaVM, *(float*)0xB6F118);
    return 1;
}

int CLuaGameStreaming::SetClientDrawDistance(lua_State* luaVM)
{
    float fDrawDistance = 0.0f;

    CScriptArgReader argStream(luaVM);
    argStream.ReadNumber(fDrawDistance);

    if (argStream.HasErrors())
    {
        m_pScriptDebugging->LogCustom(luaVM, argStream.GetFullErrorMessage());
        return 0;
    }

    g_pGame->GetSettings()->SetDrawDistance(fDrawDistance);
    return 0;
}