// Glue between the engine-free online core and cocos2d-x: ticks the active session every
// frame (only while one is active), turns session events into a queue for Lua, holds the
// Android multicast lock while a room is open or searched, routes core logs to CCLog.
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
	std::string type; // searching|notFound|joined|rejected|lobby|playerJoined|playerLeft|hostLost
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

	bool active() const { return _host || _client; }
	bool isHost() const { return _host != nullptr; }
	std::string code() const;
	// current lobby as seen by this phone (host: own lobby; client: last state received)
	bool lobby(LobbyState &out, uint8_t &myId) const;
	std::vector<ServiceEvent> poll();

	static std::string localIp();
	static std::string playerName();
	static void setPlayerName(const std::string &name);

	void update(float dt) override;

private:
	void startTicking();
	void stopTicking();
	static void setMulticastLock(bool on);

	std::unique_ptr<HostSession> _host;
	std::unique_ptr<ClientSession> _client;
	std::vector<ServiceEvent> _events;
	double _now = 0;
	bool _ticking = false;
};
} // namespace online
