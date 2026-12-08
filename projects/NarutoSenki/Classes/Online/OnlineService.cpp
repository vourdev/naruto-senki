#include "Online/OnlineService.h"
#include "Online/Platform/WifiHostBridge.h"

#include "Data/UnitDefines.h"
#include "Online/Core/Log.h"
#include "Online/Session/RoomCode.h"

#include <chrono>
#include <cstdlib>
#include <random>

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
#include "platform/android/jni/JniHelper.h"
#endif

USING_NS_CC;

namespace online
{
namespace
{
void ccSink(const char *line)
{
	CCLog("[NARSEN_NET] %s", line);
}

const char *kNameKey = "online_player_name";
const char *kClientIdKey = "online_client_id";
} // namespace

OnlineService *OnlineService::get()
{
	static OnlineService *instance = [] {
		setLogSink(ccSink);
		auto *s = new OnlineService();
		return s; // lives for the app lifetime, never autoreleased
	}();
	return instance;
}

void OnlineService::setMulticastLock(bool on)
{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
	JniMethodInfo t;
	if (JniHelper::getStaticMethodInfo(t, "com/kenshin/narutosenki/NarutoSenki", "setMulticastLock", "(Z)V"))
	{
		t.env->CallStaticVoidMethod(t.classID, t.methodID, jboolean(on));
		t.env->DeleteLocalRef(t.classID);
	}
#else
	(void)on;
#endif
}

// Pin the process to the Wi-Fi interface (and release it) while a session runs; see
// NarutoSenki.bindWifiNetwork().
void OnlineService::setWifiNetwork(bool on)
{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
	JniMethodInfo t;
	if (JniHelper::getStaticMethodInfo(t, "com/kenshin/narutosenki/NarutoSenki", "bindWifiNetwork", "(Z)V"))
	{
		t.env->CallStaticVoidMethod(t.classID, t.methodID, jboolean(on));
		t.env->DeleteLocalRef(t.classID);
	}
#else
	(void)on;
#endif
}

// DHCP gateway of the Wi-Fi this phone joined (the hotspot phone when joining a hotspot), 0 if none
static uint32_t wifiGateway()
{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
	JniMethodInfo t;
	if (JniHelper::getStaticMethodInfo(t, "com/kenshin/narutosenki/NarutoSenki", "getWifiGateway", "()I"))
	{
		const uint32_t g = uint32_t(t.env->CallStaticIntMethod(t.classID, t.methodID));
		t.env->DeleteLocalRef(t.classID);
		// DhcpInfo stores a.b.c.d as d<<24 | c<<16 | b<<8 | a
		return ((g & 0xFFu) << 24) | ((g >> 8 & 0xFFu) << 16) | ((g >> 16 & 0xFFu) << 8) | (g >> 24 & 0xFFu);
	}
#endif
	return 0;
}

uint32_t OnlineService::clientId()
{
	int stored = CCUserDefault::sharedUserDefault()->getIntegerForKey(kClientIdKey, 0);
	if (stored != 0)
		return uint32_t(stored);
	std::random_device rd;
	uint32_t cid = uint32_t(rd()) ^ uint32_t(std::chrono::steady_clock::now().time_since_epoch().count());
	if (cid == 0)
		cid = 1;
	CCUserDefault::sharedUserDefault()->setIntegerForKey(kClientIdKey, int(cid & 0x7FFFFFFFu));
	CCUserDefault::sharedUserDefault()->flush();
	return cid & 0x7FFFFFFFu;
}

void OnlineService::startTicking()
{
	if (_ticking)
		return;
	_ticking = true;
	_now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
	_lastNetLog = -1.0; // update() writes the first stats line right away, then every 2 s
	setMulticastLock(true);
	setWifiNetwork(true);
	CCDirector::sharedDirector()->getScheduler()->scheduleUpdateForTarget(this, 0, false);
}

void OnlineService::stopTicking()
{
	if (!_ticking)
		return;
	_ticking = false;
	CCDirector::sharedDirector()->getScheduler()->unscheduleUpdateForTarget(this);
	setMulticastLock(false);
	setWifiNetwork(false);
}

bool OnlineService::host(const std::string &name)
{
	resetSession();
	_events.clear();
	_exitMessage.clear();
	_host.reset(new HostSession());
	const uint32_t seed = uint32_t(std::chrono::steady_clock::now().time_since_epoch().count()) ^ uint32_t(std::rand());
	if (!_host->start(name, seed))
	{
		_host.reset();
		return false;
	}
	startTicking();
	return true;
}

bool OnlineService::join(const std::string &code, const std::string &name)
{
	resetSession();
	_events.clear();
	_exitMessage.clear();
	_client.reset(new ClientSession());
	startTicking();
	SessionOptions opts;
	if (const uint32_t g = wifiGateway())
		opts.gateways.push_back(g);
	if (!_client->join(code, name, _now, opts, clientId()))
	{
		_client.reset();
		stopTicking();
		return false;
	}
	return true;
}

bool OnlineService::joinIp(const std::string &ip, const std::string &code, const std::string &name)
{
	uint32_t addr = 0;
	if (!parseIpv4(ip, addr))
		return false;
	resetSession();
	_events.clear();
	_exitMessage.clear();
	_client.reset(new ClientSession());
	startTicking();
	if (!_client->joinAddr(NetAddr{addr, kGamePort}, code, name, _now, SessionOptions(), clientId()))
	{
		_client.reset();
		stopTicking();
		return false;
	}
	return true;
}

void OnlineService::resetSession()
{
	if (_host)
		_host->stop(true);
	if (_client)
		_client->leave();
	_host.reset();
	_client.reset();
	_events.clear();
	_lateBattleEvents.clear();
	_hasGoBattle = false;
	_matchBegun = false;
	_goBattle = GoBattle();
	stopTicking();
}

void OnlineService::leave()
{
	resetSession();
	// Only release LocalOnlyHotspot when explicitly leaving the online session (back to
	// mode/start menu or exiting after match over), not when transitioning host()->Room->Match.
	wifi::stopHotspot();
}

bool OnlineService::setMode(uint8_t mode, uint8_t mapId) { return _host && _host->setMode(mode, mapId); }

bool OnlineService::startMatch(bool enemyGuardian, bool teamGuardian)
{
	if (!_host)
		return false;
	std::vector<std::string> pool;
	pool.reserve(kHeroNum);
	for (size_t i = 0; i < kHeroNum; ++i)
		if (kHeroList[i] && kHeroList[i][0] != '\0')
			pool.emplace_back(kHeroList[i]);
	const uint32_t seed = uint32_t(std::chrono::steady_clock::now().time_since_epoch().count()) ^ uint32_t(std::rand());
	return _host->startSelect(seed, enemyGuardian, teamGuardian, pool);
}

bool OnlineService::pickHero(uint8_t slotIndex, const std::string &hero)
{
	if (_host)
		return _host->pickHero(slotIndex, hero, 0);
	if (_client)
		return _client->sendPickHero(slotIndex, hero);
	return false;
}

bool OnlineService::setSelectReady(bool ready)
{
	if (_host)
		return _host->setSelectReady(ready, 0);
	if (_client)
		return _client->sendSelectReady(ready);
	return false;
}

bool OnlineService::notifyLoaded()
{
	if (_host)
		return _host->notifyLoaded(0);
	if (_client)
		return _client->sendLoaded();
	return false;
}

std::string OnlineService::code() const
{
	if (_host)
		return _host->code();
	return "";
}

uint8_t OnlineService::myId() const
{
	if (_host)
		return 0;
	if (_client && _client->joined())
		return _client->myId();
	return kNoPlayer;
}

bool OnlineService::lobby(LobbyState &out, uint8_t &myIdOut) const
{
	if (_host)
	{
		out = _host->lobby().snapshot();
		myIdOut = 0;
		return true;
	}
	if (_client && _client->joined())
	{
		out = _client->lobby();
		myIdOut = _client->myId();
		return true;
	}
	return false;
}

bool OnlineService::selectState(SelectState &out, uint8_t &myIdOut) const
{
	if (_host)
	{
		out = _host->selectState();
		myIdOut = 0;
		return !out.slots.empty();
	}
	if (_client && _client->joined())
	{
		out = _client->selectState();
		myIdOut = _client->myId();
		return !out.slots.empty();
	}
	return false;
}

bool OnlineService::goBattle(GoBattle &out) const
{
	if (!_hasGoBattle)
		return false;
	out = (_host && _host->phase() >= HostSession::Phase::Loading) ? _host->goBattleConfig() : _goBattle;
	return true;
}

uint8_t OnlineService::hostGroup() const
{
	GoBattle gb;
	if (goBattle(gb))
		for (const auto &s : gb.lineup)
			if (s.playerId == 0)
				return s.group;
	return 0;
}

void OnlineService::pushEvent(const ServiceEvent &e)
{
	// screens poll every frame; a screen that stopped polling must not grow this forever
	if (_events.size() >= kMaxQueuedEvents)
		_events.erase(_events.begin());
	_events.push_back(e);
}

bool OnlineService::surrender()
{
	if (!_client)
		return false;
	const bool sent = _client->surrender(_now);
	_client.reset();
	_events.clear();
	_lateBattleEvents.clear();
	stopTicking();
	return sent;
}

std::vector<ServiceEvent> OnlineService::poll()
{
	std::vector<ServiceEvent> out;
	out.swap(_events);
	return out;
}

RemoteController *OnlineService::remoteController(uint8_t slotIndex)
{
	return _host ? _host->remoteController(slotIndex) : nullptr;
}

std::vector<ClientActionQueued> OnlineService::pollClientActions()
{
	return _host ? _host->pollClientActions() : std::vector<ClientActionQueued>{};
}

void OnlineService::broadcastSnapshot(const BattleSnapshot &snap)
{
	if (_host)
		_host->broadcastSnapshot(snap);
}

void OnlineService::broadcastBattleEvent(const BattleEvent &ev)
{
	if (_host)
		_host->broadcastBattleEvent(ev);
}

void OnlineService::broadcastDamageBatch(const DamageBatch &batch)
{
	if (_host)
		_host->broadcastDamageBatch(batch);
}

bool OnlineService::finishHostMatch(bool konohaWin, uint16_t kKills, uint16_t aKills, uint16_t totalSec)
{
	return _host && _host->finishMatch(konohaWin, kKills, aKills, totalSec);
}

void OnlineService::sendInput(const std::vector<InputSample> &samples)
{
	if (_client)
		_client->sendInput(samples);
}

bool OnlineService::sendClientAction(uint8_t kind, uint8_t arg)
{
	return _client && _client->sendClientAction(kind, arg);
}

std::vector<BattleSnapshot> OnlineService::pollSnapshots()
{
	return _client ? _client->pollSnapshots() : std::vector<BattleSnapshot>{};
}

std::vector<BattleEvent> OnlineService::pollBattleEvents()
{
	if (_client)
		return _client->pollBattleEvents();
	std::vector<BattleEvent> out;
	out.swap(_lateBattleEvents);
	return out;
}

std::vector<DamageBatch> OnlineService::pollDamageBatches()
{
	return _client ? _client->pollDamageBatches() : std::vector<DamageBatch>{};
}

double OnlineService::netRttMs() const
{
	if (_client)
		return _client->netStats().rttMs();
	if (_host)
		return _host->netStats().rttMs();
	return 0.0;
}

double OnlineService::netJitterMs() const
{
	if (_client)
		return _client->netStats().jitterMs();
	if (_host)
		return _host->netStats().jitterMs();
	return 0.0;
}

void OnlineService::update(float)
{
	// wall clock, not the scheduler dt: time spent in background must count towards timeouts
	_now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
	// One [NARSEN_NET] line every 2 s while a session runs: RTT/jitter/snapshot cadence and
	// traffic, so a lag report can be tied to numbers instead of guesswork.
	if ((_host || _client) && (_lastNetLog < 0.0 || _now - _lastNetLog >= 2.0))
	{
		_lastNetLog = _now;
		if (_client)
		{
			log("stats client %s", _client->netStats().summary().c_str());
			_client->resetNetWindow();
		}
		else
		{
			log("stats host %s", _host->netStats().summary().c_str());
			_host->resetNetWindow();
		}
	}
	if (_host)
	{
		_host->update(_now);
		for (const auto &e : _host->pollEvents())
		{
			ServiceEvent se;
			se.playerId = e.playerId;
			switch (e.type)
			{
			case HostEvent::PlayerJoined: se.type = "playerJoined"; break;
			case HostEvent::PlayerLeft: se.type = "playerLeft"; break;
			case HostEvent::PlayerTimedOut: se.type = "playerLeft"; se.reason = 1; break;
			case HostEvent::PlayerSurrendered: se.type = "playerSurrendered"; break;
			case HostEvent::LobbyChanged: se.type = "lobby"; break;
			case HostEvent::SelectChanged: se.type = "selectChanged"; break;
			case HostEvent::GoBattle:
				_goBattle = _host->goBattleConfig();
				_hasGoBattle = true;
				_matchBegun = false;
				se.type = "goBattle";
				break;
			case HostEvent::BeginMatch:
				_matchBegun = true;
				se.type = "beginMatch";
				break;
			case HostEvent::BattleEventReceived: se.type = "battleEvent"; break;
			}
			pushEvent(se);
		}
	}
	if (_client)
	{
		_client->update(_now);
		bool ended = false;
		for (const auto &e : _client->pollEvents())
		{
			ServiceEvent se;
			se.reason = e.reason;
			switch (e.type)
			{
			case ClientEvent::Searching: se.type = "searching"; break;
			case ClientEvent::NotFound: se.type = "notFound"; ended = true; break;
			case ClientEvent::Joined: se.type = "joined"; break;
			case ClientEvent::Rejected: se.type = "rejected"; ended = true; break;
			case ClientEvent::LobbyChanged: se.type = "lobby"; break;
			case ClientEvent::HostLost:
				se.type = "hostLost";
				ended = true;
				_exitMessage = (e.reason == uint8_t(HostLostReason::HostLeft)) ? "The host left the room."
																			 : "Connection to the host was lost.";
				break;
			case ClientEvent::Kicked:
				se.type = "kicked";
				ended = true;
				_exitMessage = (e.reason == uint8_t(KickReason::LoadTimeout))
								   ? "Removed from the match: loading took too long."
								   : "Removed from the match: connection too slow.";
				break;
			case ClientEvent::SelectStarted: se.type = "selectStarted"; break;
			case ClientEvent::SelectChanged: se.type = "selectChanged"; break;
			case ClientEvent::GoBattle:
				_goBattle = _client->goBattleConfig();
				_hasGoBattle = true;
				_matchBegun = false;
				se.type = "goBattle";
				break;
			case ClientEvent::BeginMatch:
				_matchBegun = true;
				se.type = "beginMatch";
				break;
			case ClientEvent::BattleEventReceived: se.type = "battleEvent"; break;
			}
			pushEvent(se);
		}
		if (ended)
		{
			_lateBattleEvents = _client->pollBattleEvents();
			_client.reset();
			stopTicking();
		}
	}
}

std::string OnlineService::localIp()
{
	const uint32_t ip = pickLanAddress(UdpSocket::interfaces());
	if (!ip)
		return "";
	const std::string s = NetAddr{ip, 0}.str();
	return s.substr(0, s.find(':'));
}

std::string OnlineService::playerName()
{
	std::string name = CCUserDefault::sharedUserDefault()->getStringForKey(kNameKey, "");
	if (name.empty())
	{
		// B15: avoid collision-prone 1..9 default names across phones on the same LAN
		std::random_device rd;
		const unsigned num = 10u + (uint32_t(rd()) % 90u);
		name = "Player " + std::to_string(num);
		setPlayerName(name);
	}
	return name;
}

void OnlineService::setPlayerName(const std::string &name)
{
	std::string clean;
	for (char c : name)
		if (c >= 32 && c < 127 && clean.size() < 12)
			clean.push_back(c);
	if (clean.empty())
		return;
	CCUserDefault::sharedUserDefault()->setStringForKey(kNameKey, clean);
	CCUserDefault::sharedUserDefault()->flush();
}
} // namespace online
