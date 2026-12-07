#include "Online/OnlineBindings.h"

#include "GameMode/GameModeImpl.h"
#include "LoadLayer.h"
#include "Online/Core/Log.h"
#include "Online/OnlineService.h"
#include "Online/Platform/WifiHostBridge.h"
#include "StartMenu.h"
#include "UI/NswosOptions.hpp"
#include "cocos2d.h"

#include <cstdlib>
#include <string>
#include <vector>

USING_NS_CC;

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

void pushSelectState(lua_State *L, const SelectState &ss, uint8_t myId)
{
	const auto &sm = svc()->isHost() ? StartMatch() : StartMatch();
	(void)sm;
	lua_newtable(L);
	lua_pushnumber(L, ss.rev);
	lua_setfield(L, -2, "rev");
	lua_pushnumber(L, ss.remainingSec);
	lua_setfield(L, -2, "remaining");
	lua_pushboolean(L, ss.allReady);
	lua_setfield(L, -2, "allReady");
	lua_pushnumber(L, myId);
	lua_setfield(L, -2, "myId");
	lua_pushboolean(L, svc()->isHost());
	lua_setfield(L, -2, "isHost");

	LobbyState lb;
	uint8_t dummyId = 0;
	if (svc()->lobby(lb, dummyId))
	{
		lua_pushnumber(L, teamSizeForOnlineMode(lb.mode));
		lua_setfield(L, -2, "teamSize");
		lua_pushnumber(L, lb.mapId);
		lua_setfield(L, -2, "map");
	}
	else
	{
		lua_pushnumber(L, ss.slots.size() / 2);
		lua_setfield(L, -2, "teamSize");
		lua_pushnumber(L, 1);
		lua_setfield(L, -2, "map");
	}

	lua_newtable(L);
	int i = 1;
	for (const auto &s : ss.slots)
	{
		lua_newtable(L);
		lua_pushnumber(L, s.slotIndex);
		lua_setfield(L, -2, "slot");
		lua_pushnumber(L, s.playerId);
		lua_setfield(L, -2, "playerId");
		lua_pushnumber(L, s.group);
		lua_setfield(L, -2, "group");
		lua_pushstring(L, s.name.c_str());
		lua_setfield(L, -2, "name");
		lua_pushstring(L, s.hero.c_str());
		lua_setfield(L, -2, "hero");
		lua_pushboolean(L, s.ready);
		lua_setfield(L, -2, "ready");
		lua_pushboolean(L, s.playerId == kNoPlayer);
		lua_setfield(L, -2, "isCom");
		lua_pushboolean(L, s.playerId != kNoPlayer && s.playerId == myId);
		lua_setfield(L, -2, "isMine");
		lua_rawseti(L, -2, i++);
	}
	lua_setfield(L, -2, "slots");
}

int l_isTransitioning(lua_State *L)
{
	CCScene *running = CCDirector::sharedDirector()->getRunningScene();
	lua_pushboolean(L, running && dynamic_cast<CCTransitionScene *>(running) != nullptr);
	return 1;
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

int l_startMatch(lua_State *L)
{
	const bool enemyG = nswos::options::isEnemyGuardianEnabled();
	const bool teamG = nswos::options::isTeamGuardianEnabled();
	lua_pushboolean(L, svc()->startMatch(enemyG, teamG));
	return 1;
}

int l_pickHero(lua_State *L)
{
	const uint8_t slotIndex = uint8_t(luaL_checkinteger(L, 1));
	const std::string hero = argStr(L, 2);
	lua_pushboolean(L, svc()->pickHero(slotIndex, hero));
	return 1;
}

int l_setReady(lua_State *L)
{
	const bool rdy = lua_toboolean(L, 1) != 0;
	lua_pushboolean(L, svc()->setSelectReady(rdy));
	return 1;
}

int l_selectState(lua_State *L)
{
	SelectState ss;
	uint8_t myId = 0;
	if (!svc()->selectState(ss, myId))
	{
		lua_pushnil(L);
		return 1;
	}
	pushSelectState(L, ss, myId);
	return 1;
}

int l_launchBattle(lua_State *L)
{
	if (!svc()->hasGoBattle())
	{
		lua_pushboolean(L, false);
		return 1;
	}

	s_GameMode = GameMode::Online;
	auto *handler = getGameModeHandler();
	if (!handler)
	{
		lua_pushboolean(L, false);
		return 1;
	}

	handler->setOldCheats(Cheats);
	Cheats = 0;
	handler->init();

	Scene *loadScene = Scene::create();
	LoadLayer *loadLayer = LoadLayer::create();
	handler->onInitHeros();
	loadLayer->preloadAudio();
	loadScene->addChild(loadLayer);

	Director::sharedDirector()->replaceScene(TransitionFade::create(0.5f, loadScene));
	lua_pushboolean(L, true);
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

// Why the room ended on its own (host left, kicked, ...), or nil
int l_exitMessage(lua_State *L)
{
	const std::string &msg = svc()->exitMessage();
	if (msg.empty())
		lua_pushnil(L);
	else
		lua_pushstring(L, msg.c_str());
	return 1;
}

int l_hasGoBattle(lua_State *L)
{
	lua_pushboolean(L, svc()->hasGoBattle());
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

std::vector<std::string> splitPacked(const std::string &packed)
{
	std::vector<std::string> out;
	size_t start = 0;
	while (true)
	{
		const size_t bar = packed.find('|', start);
		out.push_back(packed.substr(start, bar == std::string::npos ? std::string::npos : bar - start));
		if (bar == std::string::npos)
			break;
		start = bar + 1;
	}
	while (out.size() < 5)
		out.push_back(std::string());
	return out;
}

void pushHotspotInfo(lua_State *L, const std::string &packed)
{
	const std::vector<std::string> f = splitPacked(packed);
	lua_newtable(L);
	lua_pushstring(L, f[0].c_str()); lua_setfield(L, -2, "ssid");
	lua_pushstring(L, f[1].c_str()); lua_setfield(L, -2, "pass");
	lua_pushstring(L, f[2].c_str()); lua_setfield(L, -2, "band");
	lua_pushstring(L, f[3].c_str()); lua_setfield(L, -2, "state");
	lua_pushstring(L, f[4].c_str()); lua_setfield(L, -2, "error");
}

void pushNetworkInfo(lua_State *L, const std::string &packed)
{
	const std::vector<std::string> f = splitPacked(packed);
	lua_newtable(L);
	lua_pushstring(L, f[0].c_str()); lua_setfield(L, -2, "ssid");
	lua_pushnumber(L, atof(f[1].c_str())); lua_setfield(L, -2, "freq");
	lua_pushboolean(L, f[2] == "1"); lua_setfield(L, -2, "is5g");
	lua_pushstring(L, f[3].c_str()); lua_setfield(L, -2, "ip");
}

int l_startHotspot(lua_State *L)
{
	pushHotspotInfo(L, wifi::startHotspot());
	return 1;
}

int l_stopHotspot(lua_State *L)
{
	pushHotspotInfo(L, wifi::stopHotspot());
	return 1;
}

int l_hotspotInfo(lua_State *L)
{
	pushHotspotInfo(L, wifi::hotspotInfo());
	return 1;
}

int l_networkInfo(lua_State *L)
{
	pushNetworkInfo(L, wifi::networkInfo());
	return 1;
}

int l_requestNetworkPermissions(lua_State *L)
{
	lua_pushboolean(L, wifi::requestPermissions());
	return 1;
}

int l_networkPermission(lua_State *L)
{
	lua_pushstring(L, wifi::permissionState().c_str());
	return 1;
}

int l_hotspotQr(lua_State *L)
{
	lua_pushstring(L, wifi::writeHotspotQr().c_str());
	return 1;
}

const luaL_Reg kFuncs[] = {
	{"host", l_host},
	{"join", l_join},
	{"joinIp", l_joinIp},
	{"leave", l_leave},
	{"setMode", l_setMode},
	{"startMatch", l_startMatch},
	{"pickHero", l_pickHero},
	{"setReady", l_setReady},
	{"selectState", l_selectState},
	{"hasGoBattle", l_hasGoBattle},
	{"exitMessage", l_exitMessage},
	{"launchBattle", l_launchBattle},
	{"lobby", l_lobby},
	{"poll", l_poll},
	{"isHost", l_isHost},
	{"active", l_active},
	{"localIp", l_localIp},
	{"startHotspot", l_startHotspot},
	{"stopHotspot", l_stopHotspot},
	{"hotspotInfo", l_hotspotInfo},
	{"networkInfo", l_networkInfo},
	{"requestNetworkPermissions", l_requestNetworkPermissions},
	{"networkPermission", l_networkPermission},
	{"hotspotQr", l_hotspotQr},
	{"playerName", l_playerName},
	{"setPlayerName", l_setPlayerName},
	{"isTransitioning", l_isTransitioning},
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
