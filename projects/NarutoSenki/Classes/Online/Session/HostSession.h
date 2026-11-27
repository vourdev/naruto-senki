// Host side of a room: accepts joins, owns the Lobby, mirrors it to every client, drops
// silent peers.
#pragma once
#include "Online/Net/ReliableChannel.h"
#include "Online/Net/UdpSocket.h"
#include "Online/Session/Discovery.h"
#include "Online/Session/Lobby.h"
#include "Online/Session/SessionOptions.h"

#include <map>
#include <string>
#include <vector>

namespace online
{
struct HostEvent
{
	enum Type
	{
		PlayerJoined,
		PlayerLeft,
		PlayerTimedOut,
		LobbyChanged,
	} type;
	uint8_t playerId = kNoPlayer;
};

class HostSession
{
public:
	bool start(const std::string &hostName, uint32_t seed, const SessionOptions &opts = SessionOptions());
	void update(double now);
	// notifyClients = false only simulates a crashed host (tests)
	void stop(bool notifyClients = true);

	bool running() const { return _socket.isOpen(); }
	const std::string &code() const { return _code; }
	const Lobby &lobby() const { return _lobby; }
	bool setMode(uint8_t mode, uint8_t mapId);
	std::vector<HostEvent> pollEvents();

private:
	struct Peer
	{
		uint8_t id = kNoPlayer;
		ReliableChannel channel;
		double lastHeard = 0;
		double lastBeat = -1;
	};
	struct AddrLess
	{
		bool operator()(const NetAddr &a, const NetAddr &b) const
		{
			return a.ip != b.ip ? a.ip < b.ip : a.port < b.port;
		}
	};

	void handlePacket(const NetAddr &from, const uint8_t *data, size_t n, double now);
	void sendRaw(const NetAddr &to, MsgType type, const std::vector<uint8_t> &payload);
	void removePeer(const NetAddr &addr, HostEvent::Type why);
	void refreshBeacon();

	SessionOptions _opts;
	UdpSocket _socket;
	BeaconResponder _responder;
	std::string _code;
	std::string _hostName;
	Lobby _lobby;
	uint32_t _sentRev = 0;
	std::map<NetAddr, Peer, AddrLess> _peers;
	std::vector<HostEvent> _events;
	double _now = 0;
};
} // namespace online
