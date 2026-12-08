// Host side of a room: accepts joins, owns the Lobby, manages Character Select + Load
// barrier + authoritative Battle relay, and drops/converts silent peers.
#pragma once
#include "Online/Battle/RemoteController.h"
#include "Online/Core/NetStats.h"
#include "Online/Net/ReliableChannel.h"
#include "Online/Net/UdpSocket.h"
#include "Online/Session/Discovery.h"
#include "Online/Session/Lobby.h"
#include "Online/Session/SessionOptions.h"

#include <array>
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
		SelectChanged,
		GoBattle,
		BeginMatch,
		BattleEventReceived,
		PlayerSurrendered, // joiner gave up: its hero is now a COM (PlayerToCom sent)
	} type;
	uint8_t playerId = kNoPlayer;
};

struct ClientActionQueued
{
	uint8_t playerId = kNoPlayer;
	uint8_t slotIndex = 0;
	uint8_t kind = 0;
	uint8_t arg = 0;
};

class HostSession
{
public:
	enum class Phase : uint8_t
	{
		Lobby = 0,
		Select = 1,
		Loading = 2,
		Battle = 3,
		Ended = 4,
	};

	static constexpr double kSelectTimeoutSec = 30.0;
	static constexpr double kLoadTimeoutSec = 20.0;

	bool start(const std::string &hostName, uint32_t seed, const SessionOptions &opts = SessionOptions());
	void update(double now);
	// notifyClients = false only simulates a crashed host (tests)
	void stop(bool notifyClients = true);

	bool running() const { return _socket.isOpen(); }
	Phase phase() const { return _phase; }
	const std::string &code() const { return _code; }
	const Lobby &lobby() const { return _lobby; }
	bool setMode(uint8_t mode, uint8_t mapId);

	// Transitions Lobby -> Select (host only). Returns false if <2 players or wrong phase.
	bool startSelect(uint32_t matchSeed, bool enemyGuardian, bool teamGuardian,
					 const std::vector<std::string> &heroPool);
	bool pickHero(uint8_t slotIndex, const std::string &hero, uint8_t actorPlayerId = 0);
	bool setSelectReady(bool ready, uint8_t actorPlayerId = 0);
	bool notifyLoaded(uint8_t actorPlayerId = 0);
	bool finishMatch(bool konohaWin, uint16_t kKills, uint16_t aKills, uint16_t totalSec);

	void broadcastSnapshot(const BattleSnapshot &snap);
	void broadcastBattleEvent(const BattleEvent &ev);
	void broadcastDamageBatch(const DamageBatch &batch);

	const StartMatch &matchConfig() const { return _startMatch; }
	const SelectState &selectState() const { return _selectState; }
	const GoBattle &goBattleConfig() const { return _goBattle; }
	RemoteController *remoteController(uint8_t slotIndex);
	std::vector<ClientActionQueued> pollClientActions();
	std::vector<HostEvent> pollEvents();

private:
	struct Peer
	{
		uint8_t id = kNoPlayer;
		uint32_t clientId = 0;
		ReliableChannel channel;
		double lastHeard = 0;
		double lastBeat = -1;
		double lastPing = -1;
		uint32_t pingNonce = 0;
		std::map<uint32_t, double> pings; // outstanding Ping nonces -> sent time
		bool loaded = false;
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
	// every datagram leaves through here: refuses (and logs) anything over kMaxPacket
	bool sendPacket(const NetAddr &to, const std::vector<uint8_t> &pkt);
	void removePeer(const NetAddr &addr, HostEvent::Type why, KickReason kick = KickReason::Unresponsive);
	// lineup slot of `playerId` becomes a COM; broadcasts PlayerToCom. False if not in the lineup.
	bool convertPlayerToCom(uint8_t playerId);
	void refreshBeacon();
	void broadcastReliable(MsgType type, const std::vector<uint8_t> &bytes);
	void flushOutgoing();
	void advanceSelectIfReady(bool forceTimeout);
	void advanceLoadingIfReady(bool forceTimeout);
	int slotForPlayer(uint8_t playerId) const;
	uint8_t resolveMapId(uint8_t mapId, uint32_t seed) const;

	SessionOptions _opts;
	UdpSocket _socket;
	BeaconResponder _responder;
	Phase _phase = Phase::Lobby;
	std::string _code;
	std::string _hostName;
	Lobby _lobby;
	uint32_t _sentRev = 0;
	std::map<NetAddr, Peer, AddrLess> _peers;
	std::vector<HostEvent> _events;
	double _now = 0;

	// Stage 2 state
	StartMatch _startMatch;
	SelectState _selectState;
	GoBattle _goBattle;
	std::vector<std::string> _heroPool;
	uint32_t _selectSentRev = 0;
	double _phaseStartedAt = 0;
	bool _hostLoaded = false;
	std::array<RemoteController, kMaxSlots> _remoteInputs;
	std::vector<ClientActionQueued> _clientActions;
	bool _matchEndSent = false;
	size_t _snapshotsTruncated = 0;
	NetStats _net;
	size_t _oversizeDrops = 0;

public:
	// diagnostics for tests / logs
	const NetStats &netStats() const { return _net; }
	void resetNetWindow() { _net.resetWindow(); }
	size_t snapshotsTruncated() const { return _snapshotsTruncated; }
	size_t oversizeDrops() const { return _oversizeDrops; }
	// Builds the datagrams broadcastSnapshot() sends for `snap` (header included).
	static std::vector<std::vector<uint8_t>> buildSnapshotPackets(const BattleSnapshot &snap, bool *truncated = nullptr);
};
} // namespace online
