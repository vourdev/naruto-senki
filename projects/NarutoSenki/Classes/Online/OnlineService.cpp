#include "Online/OnlineService.h"

#include "Online/Core/Log.h"
#include "Online/Session/RoomCode.h"

#include <chrono>
#include <cstdlib>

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
	if (JniHelper::getStaticMethodInfo(t, "com/blacksoul/narutosenki/NarutoSenki", "setMulticastLock", "(Z)V"))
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
	if (JniHelper::getStaticMethodInfo(t, "com/blacksoul/narutosenki/NarutoSenki", "getWifiGateway", "()I"))
	{
		const uint32_t g = uint32_t(t.env->CallStaticIntMethod(t.classID, t.methodID));
		t.env->DeleteLocalRef(t.classID);
		// DhcpInfo stores a.b.c.d as d<<24 | c<<16 | b<<8 | a
		return ((g & 0xFFu) << 24) | ((g >> 8 & 0xFFu) << 16) | ((g >> 16 & 0xFFu) << 8) | (g >> 24 & 0xFFu);
	}
#endif
	return 0;
}

void OnlineService::startTicking()
{
	if (_ticking)
		return;
	_ticking = true;
	_now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
	setMulticastLock(true);
	CCDirector::sharedDirector()->getScheduler()->scheduleUpdateForTarget(this, 0, false);
}

void OnlineService::stopTicking()
{
	if (!_ticking)
		return;
	_ticking = false;
	CCDirector::sharedDirector()->getScheduler()->unscheduleUpdateForTarget(this);
	setMulticastLock(false);
}

bool OnlineService::host(const std::string &name)
{
	leave();
	_events.clear();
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
	leave();
	_events.clear();
	_client.reset(new ClientSession());
	startTicking();
	SessionOptions opts;
	if (const uint32_t g = wifiGateway())
		opts.gateways.push_back(g);
	if (!_client->join(code, name, _now, opts))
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
	leave();
	_events.clear();
	_client.reset(new ClientSession());
	startTicking();
	if (!_client->joinAddr(NetAddr{addr, kGamePort}, code, name, _now))
	{
		_client.reset();
		stopTicking();
		return false;
	}
	return true;
}

void OnlineService::leave()
{
	if (_host)
		_host->stop(true);
	if (_client)
		_client->leave();
	_host.reset();
	_client.reset();
	stopTicking();
}

bool OnlineService::setMode(uint8_t mode, uint8_t mapId) { return _host && _host->setMode(mode, mapId); }

std::string OnlineService::code() const
{
	if (_host)
		return _host->code();
	return "";
}

bool OnlineService::lobby(LobbyState &out, uint8_t &myId) const
{
	if (_host)
	{
		out = _host->lobby().snapshot();
		myId = 0;
		return true;
	}
	if (_client && _client->joined())
	{
		out = _client->lobby();
		myId = _client->myId();
		return true;
	}
	return false;
}

std::vector<ServiceEvent> OnlineService::poll()
{
	std::vector<ServiceEvent> out;
	out.swap(_events);
	return out;
}

void OnlineService::update(float)
{
	// wall clock, not the scheduler dt: time spent in background must count towards timeouts
	_now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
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
			case HostEvent::LobbyChanged: se.type = "lobby"; break;
			}
			_events.push_back(se);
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
			case ClientEvent::HostLost: se.type = "hostLost"; ended = true; break;
			}
			_events.push_back(se);
		}
		if (ended)
		{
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
		name = "Player " + std::to_string(1 + std::rand() % 9);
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
