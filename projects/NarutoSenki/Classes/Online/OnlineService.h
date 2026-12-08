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
	std::string type; // searching|notFound|joined|rejected|lobby|playerJoined|playerLeft|playerSurrendered|hostLost|kicked|selectStarted|selectChanged|goBattle|beginMatch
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
	double hostSilenceSec() const { return _client ? _client->silenceSec() : 0.0; }
	bool isMatchBegun() const { return _matchBegun; }
	bool hasGoBattle() const { return _hasGoBattle; }
	std::string code() const;
	uint8_t myId() const;
	uint32_t clientId();

	bool lobby(LobbyState &out, uint8_t &myId) const;
	bool selectState(SelectState &out, uint8_t &myId) const;
	// Host: the live lineup (slots of players who left/surrendered read playerId = kNoPlayer).
	bool goBattle(GoBattle &out) const;
	std::vector<ServiceEvent> poll();

	// Authoritative battle helpers
	RemoteController *remoteController(uint8_t slotIndex);
	std::vector<ClientActionQueued> pollClientActions();
	void broadcastSnapshot(const BattleSnapshot &snap);
	void broadcastBattleEvent(const BattleEvent &ev);
	void broadcastDamageBatch(const DamageBatch &batch);
	bool finishHostMatch(bool konohaWin, uint16_t kKills, uint16_t aKills, uint16_t totalSec);
	uint8_t hostGroup() const; // lineup group of the host's own slot (0 = Konoha)

	// Client battle helpers
	void sendInput(const std::vector<InputSample> &samples);
	bool sendClientAction(uint8_t kind, uint8_t arg);
	// Joiner gives up: host converts the hero to COM, this device leaves the room.
	bool surrender();
	std::vector<BattleSnapshot> pollSnapshots();
	std::vector<BattleEvent> pollBattleEvents();
	std::vector<DamageBatch> pollDamageBatches();

	double nowSec() const { return _now; }
	double netRttMs() const;
	double netJitterMs() const;
	// Why the last session ended on its own (host left, kicked, ...); empty if it did not.
	const std::string &exitMessage() const { return _exitMessage; }
	static constexpr size_t kMaxQueuedEvents = 256;

	static std::string localIp();
	static std::string playerName();
	static void setPlayerName(const std::string &name);

	void update(float) override;

private:
	void resetSession();
	void startTicking();
	void stopTicking();
	static void setMulticastLock(bool on);
	static void setWifiNetwork(bool on);

	std::unique_ptr<HostSession> _host;
	std::unique_ptr<ClientSession> _client;
	void pushEvent(const ServiceEvent &e);

	std::vector<ServiceEvent> _events;
	std::vector<BattleEvent> _lateBattleEvents; // received right before the client session ended
	std::string _exitMessage;
	GoBattle _goBattle;
	bool _hasGoBattle = false;
	bool _matchBegun = false;
	double _now = 0;
	double _lastNetLog = -1.0;
	bool _ticking = false;
};
} // namespace online
