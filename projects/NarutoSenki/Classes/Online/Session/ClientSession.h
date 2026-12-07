// Joiner side of a room: finds host, joins lobby, relays Select/Loading/Battle state
// and sends inputs / reliable actions cleanly.
#pragma once
#include "Online/Core/NetStats.h"
#include "Online/Net/ReliableChannel.h"
#include "Online/Net/UdpSocket.h"
#include "Online/Session/Discovery.h"
#include "Online/Session/Lobby.h"
#include "Online/Session/SessionOptions.h"

#include <deque>
#include <map>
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
		SelectStarted,
		SelectChanged,
		GoBattle,
		BeginMatch,
		BattleEventReceived,
		Kicked, // host removed us (reason = KickReason)
	} type;
	uint8_t reason = 0; // RejectReason for Rejected, HostLostReason for HostLost, KickReason for Kicked
};

class ClientSession
{
public:
	bool join(const std::string &code, const std::string &name, double now,
			  const SessionOptions &opts = SessionOptions(), uint32_t clientId = 0);
	bool joinAddr(const NetAddr &host, const std::string &code, const std::string &name, double now,
				  const SessionOptions &opts = SessionOptions(), uint32_t clientId = 0);
	void update(double now);
	void leave();

	bool sendPickHero(uint8_t slotIndex, const std::string &hero);
	bool sendSelectReady(bool ready);
	bool sendLoaded();
	void sendInput(const std::vector<InputSample> &samples);
	bool sendClientAction(uint8_t kind, uint8_t arg);
	// Gives up the match: the host hands our hero to its AI (PlayerToCom). Sends Surrender
	// right away, then leaves the room (a lost Surrender is covered by Leave / the timeout).
	bool surrender(double now);

	static constexpr size_t kMaxQueuedSnapshots = 4 * kMaxSnapshotParts;
	static constexpr size_t kMaxQueuedBattleEvents = 1024;
	static constexpr size_t kMaxQueuedDamageBatches = 64;

	bool active() const { return _phase != Phase::Idle; }
	bool joined() const { return _phase == Phase::Joined; }
	// seconds since the last packet from the host (0 while not joined)
	double silenceSec() const { return _phase == Phase::Joined ? _now - _lastHeard : 0.0; }
	const LobbyState &lobby() const { return _lobby; }
	const StartMatch &matchConfig() const { return _startMatch; }
	const SelectState &selectState() const { return _selectState; }
	const GoBattle &goBattleConfig() const { return _goBattle; }
	uint8_t myId() const { return _myId; }
	const NetAddr &hostAddr() const { return _host; }
	const NetStats &netStats() const { return _net; }
	void resetNetWindow() { _net.resetWindow(); }

	std::vector<BattleSnapshot> pollSnapshots();
	std::vector<BattleEvent> pollBattleEvents();
	std::vector<DamageBatch> pollDamageBatches();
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
	void flushOutgoing();
	void fail(ClientEvent::Type type, uint8_t reason = 0);

	SessionOptions _opts;
	Phase _phase = Phase::Idle;
	bool _inMatch = false; // past the lobby: use the longer match timeout
	RoomFinder _finder;
	UdpSocket _socket;
	ReliableChannel _channel;
	NetAddr _host;
	std::string _code, _name;
	uint32_t _clientId = 0;
	double _now = 0, _requestStarted = 0, _lastRequest = -1, _lastHeard = 0, _lastBeat = -1;
	double _lastPing = -1;
	uint32_t _pingNonce = 0;
	std::map<uint32_t, double> _pings;
	NetStats _net;
	LobbyState _lobby;
	StartMatch _startMatch;
	SelectState _selectState;
	GoBattle _goBattle;
	uint8_t _myId = kNoPlayer;
	std::deque<BattleSnapshot> _snapshots;
	std::vector<BattleEvent> _battleEvents;
	std::deque<DamageBatch> _damageBatches;
	std::vector<ClientEvent> _events;
	size_t _droppedBattleEvents = 0;
};
} // namespace online
