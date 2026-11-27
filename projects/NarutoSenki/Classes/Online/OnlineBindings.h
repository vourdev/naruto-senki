#pragma once
struct lua_State;

namespace online
{
// global Lua table `online` (Online Battle screens in lua/online/)
void registerLuaBindings(lua_State *L);
} // namespace online
