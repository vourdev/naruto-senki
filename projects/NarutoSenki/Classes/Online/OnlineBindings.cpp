#include "Online/OnlineBindings.h"

#include "Online/Core/Log.h"
#include "Online/OnlineService.h"

extern "C"
{
#include "lauxlib.h"
#include "lua.h"
}

namespace online
{
namespace
{
OnlineService *svc() { return OnlineService::get(); }

std::string argStr(lua_State *L, int i)
{
	const char *s = lua_tostring(L, i);
	return s ? s : "";
}

void pushLobby(lua_State *L, const LobbyState &st, uint8_t myId)
{
	lua_newtable(L);
	lua_pushnumber(L, st.rev);
	lua_setfield(L, -2, "rev");
	lua_pushnumber(L, st.mode);
	lua_setfield(L, -2, "mode");
	lua_pushnumber(L, st.mapId);
	lua_setfield(L, -2, "map");
	lua_pushnumber(L, myId);
	lua_setfield(L, -2, "myId");
	lua_pushboolean(L, svc()->isHost());
	lua_setfield(L, -2, "isHost");
	lua_pushstring(L, svc()->code().c_str());
	lua_setfield(L, -2, "code");
	lua_newtable(L);
	int i = 1;
	for (const auto &s : st.slots)
	{
		lua_newtable(L);
		lua_pushnumber(L, s.playerId);
		lua_setfield(L, -2, "id");
		lua_pushstring(L, s.name.c_str());
		lua_setfield(L, -2, "name");
		lua_pushboolean(L, s.isHost);
		lua_setfield(L, -2, "isHost");
		lua_pushboolean(L, s.connected);
		lua_setfield(L, -2, "connected");
		lua_rawseti(L, -2, i++);
	}
	lua_setfield(L, -2, "slots");
}

int l_host(lua_State *L)
{
	lua_pushboolean(L, svc()->host(argStr(L, 1)));
	return 1;
}

int l_join(lua_State *L)
{
	const bool ok = svc()->join(argStr(L, 1), argStr(L, 2));
	lua_pushboolean(L, ok);
	if (ok)
		return 1;
	lua_pushstring(L, "badCode");
	return 2;
}

int l_joinIp(lua_State *L)
{
	lua_pushboolean(L, svc()->joinIp(argStr(L, 1), argStr(L, 2), argStr(L, 3)));
	return 1;
}

int l_leave(lua_State *)
{
	svc()->leave();
	return 0;
}

int l_setMode(lua_State *L)
{
	lua_pushboolean(L, svc()->setMode(uint8_t(luaL_checkinteger(L, 1)), uint8_t(luaL_checkinteger(L, 2))));
	return 1;
}

int l_lobby(lua_State *L)
{
	LobbyState st;
	uint8_t myId = 0;
	if (!svc()->lobby(st, myId))
	{
		lua_pushnil(L);
		return 1;
	}
	pushLobby(L, st, myId);
	return 1;
}

int l_poll(lua_State *L)
{
	lua_newtable(L);
	int i = 1;
	for (const auto &e : svc()->poll())
	{
		lua_newtable(L);
		lua_pushstring(L, e.type.c_str());
		lua_setfield(L, -2, "type");
		lua_pushnumber(L, e.reason);
		lua_setfield(L, -2, "reason");
		lua_pushnumber(L, e.playerId);
		lua_setfield(L, -2, "playerId");
		lua_rawseti(L, -2, i++);
	}
	return 1;
}

int l_isHost(lua_State *L)
{
	lua_pushboolean(L, svc()->isHost());
	return 1;
}

int l_active(lua_State *L)
{
	lua_pushboolean(L, svc()->active());
	return 1;
}

int l_localIp(lua_State *L)
{
	lua_pushstring(L, OnlineService::localIp().c_str());
	return 1;
}

int l_playerName(lua_State *L)
{
	lua_pushstring(L, OnlineService::playerName().c_str());
	return 1;
}

int l_setPlayerName(lua_State *L)
{
	OnlineService::setPlayerName(argStr(L, 1));
	return 0;
}

const luaL_Reg kFuncs[] = {
	{"host", l_host},
	{"join", l_join},
	{"joinIp", l_joinIp},
	{"leave", l_leave},
	{"setMode", l_setMode},
	{"lobby", l_lobby},
	{"poll", l_poll},
	{"isHost", l_isHost},
	{"active", l_active},
	{"localIp", l_localIp},
	{"playerName", l_playerName},
	{"setPlayerName", l_setPlayerName},
	{nullptr, nullptr},
};
} // namespace

void registerLuaBindings(lua_State *L)
{
	luaL_register(L, "online", kFuncs);
	lua_pop(L, 1);
	OnlineService::get(); // installs the CCLog sink
	log("lua bindings registered");
}
} // namespace online
