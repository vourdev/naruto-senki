// Glue between the engine-free online core and cocos2d-x: ticks the active session every
// frame (only while one is active), turns session events into a queue for Lua/battle, holds
// the Android multicast lock while a room is open or searched, routes core logs to CCLog.
#pragma once
#include "cocos2d.h"

#include "Online/Session/ClientSession.h"
#include "Online/Session/HostSession.h"

#include <memory>
#include <string>
#include <vector>

namespace online
{
struct ServiceEvent
{
	std::string type; // searching|notFound|joined|rejected|lobby|playerJoined|playerLeft|hostLost|selectStarted|selectChanged|goBattle|beginMatch|battleEvent
	int reason = 0;
	int playerId = -1;
};

class OnlineService : public cocos2d::CCObject
{
public:
	static OnlineService *get();

	bool host(const std::string &name);
	bool join(const std::string &code, const std::string &name);
	bool joinIp(const std::string &ip, const std::string &code, const std::string &name);
	void leave();
	bool setMode(uint8_t mode, uint8_t mapId);

	bool startMatch(bool enemyGuardian, bool teamGuardian);
	bool pickHero(uint8_t slotIndex, const std::string &hero);
	bool setSelectReady(bool ready);
	bool notifyLoaded();

	bool active() const { return _host || _client; }
	bool isHost() const { return _host != nullptr; }
	bool isMatchBegun() const { return _matchBegun; }
	bool hasGoBattle() const { return _hasGoBattle; }
	std::string code() const;
	uint8_t myId() const;
	uint32_t clientId();

	bool lobby(LobbyState &out, uint8_t &myId) const;
	bool selectState(SelectState &out, uint8_t &myId) const;
	bool goBattle(GoBattle &out) const { if (!_hasGoBattle) return false; out = _goBattle; return true; }
	std::vector<ServiceEvent> poll();

	// Authoritative battle helpers
	RemoteController *remoteController(uint8_t slotIndex);
	std::vector<ClientActionQueued> pollClientActions();
	void broadcastSnapshot(const BattleSnapshot &snap);
	void broadcastBattleEvent(const BattleEvent &ev);
	bool finishHostMatch(bool konohaWin, uint16_t kKills, uint16_t aKills, uint16_t totalSec);

	// Client battle helpers
	void sendInput(const std::vector<InputSample> &samples);
	bool sendClientAction(uint8_t kind, uint8_t arg);
	std::vector<BattleSnapshot> pollSnapshots();
	std::vector<BattleEvent> pollBattleEvents();

	double nowSec() const { return _now; }

	static std::string localIp();
	static std::string playerName();
	static void setPlayerName(const std::string &name);

	void update(float) override;

private:
	void startTicking();
	void stopTicking();
	static void setMulticastLock(bool on);

	std::unique_ptr<HostSession> _host;
	std::unique_ptr<ClientSession> _client;
	std::vector<ServiceEvent> _events;
	GoBattle _goBattle;
	bool _hasGoBattle = false;
	bool _matchBegun = false;
	double _now = 0;
	bool _ticking = false;
};
} // namespace online
