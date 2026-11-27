// Joiner side of a room: finds the host by code (or address), joins, mirrors the lobby,
// reports when the host is gone.
#pragma once
#include "Online/Net/ReliableChannel.h"
#include "Online/Net/UdpSocket.h"
#include "Online/Session/Discovery.h"
#include "Online/Session/Lobby.h"
#include "Online/Session/SessionOptions.h"

#include <string>
#include <vector>

namespace online
{
struct ClientEvent
{
	enum Type
	{
		Searching,
		NotFound,
		Joined,
		Rejected,
		LobbyChanged,
		HostLost,
	} type;
	uint8_t reason = 0; // RejectReason for Rejected
};

class ClientSession
{
public:
	// false when the code is malformed (no event is queued then)
	bool join(const std::string &code, const std::string &name, double now, const SessionOptions &opts = SessionOptions());
	bool joinAddr(const NetAddr &host, const std::string &code, const std::string &name, double now,
				  const SessionOptions &opts = SessionOptions());
	void update(double now);
	void leave();

	bool active() const { return _phase != Phase::Idle; }
	bool joined() const { return _phase == Phase::Joined; }
	const LobbyState &lobby() const { return _lobby; }
	uint8_t myId() const { return _myId; }
	const NetAddr &hostAddr() const { return _host; }
	std::vector<ClientEvent> pollEvents();

private:
	enum class Phase
	{
		Idle,
		Finding,
		Requesting,
		Joined,
	};

	void beginRequest(double now);
	void sendJoinRequest();
	void fail(ClientEvent::Type type, uint8_t reason = 0);

	SessionOptions _opts;
	Phase _phase = Phase::Idle;
	RoomFinder _finder;
	UdpSocket _socket;
	ReliableChannel _channel;
	NetAddr _host;
	std::string _code, _name;
	double _requestStarted = 0, _lastRequest = -1, _lastHeard = 0, _lastBeat = -1;
	LobbyState _lobby;
	uint8_t _myId = kNoPlayer;
	std::vector<ClientEvent> _events;
};
} // namespace online
