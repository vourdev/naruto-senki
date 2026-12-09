#include "Online/Session/HostSession.h"

#include "Data/CharacterRegistry.h"
#include "Online/Core/Log.h"
#include "Online/Session/RoomCode.h"

#include <algorithm>
#include <cmath>

namespace online
{
namespace
{
static std::string canonicalHeroKey(const std::string &hero)
{
	if (hero.empty())
		return {};
	const char *base = CharacterRegistry::getBaseCharacter(hero);
	return base ? std::string(base) : hero;
}

std::string pickUnusedHero(const std::vector<std::string> &pool, const std::vector<SelectSlot> &slots, uint32_t &rng)
{
	auto isUsed = [&](const std::string &h) {
		const std::string key = canonicalHeroKey(h);
		for (const auto &s : slots)
			if (!s.hero.empty() && canonicalHeroKey(s.hero) == key)
				return true;
		return false;
	};
	std::vector<std::string> avail;
	avail.reserve(pool.size());
	for (const auto &h : pool)
		if (!h.empty() && !isUsed(h))
			avail.push_back(h);
	if (avail.empty())
		avail = pool;
	if (avail.empty())
		return "NarutoKuramaLink";
	rng = rng * 1664525u + 1013904223u;
	return avail[rng % avail.size()];
}
} // namespace

bool HostSession::start(const std::string &hostName, uint32_t seed, const SessionOptions &opts)
{
	stop(false);
	_opts = opts;
	_hostName = hostName;
	_code = room::generate(seed);
	_phase = Phase::Lobby;
	_sentRev = 0;
	_selectSentRev = 0;
	_hostLoaded = false;
	_peers.clear();
	_events.clear();
	_clientActions.clear();
	_matchEndSent = false;
	for (auto &rc : _remoteInputs)
		rc.reset();

	if (!_socket.open(opts.gamePort, false, true))
		return false;

	// B17: add host to lobby only after game + discovery sockets both opened cleanly
	_lobby = Lobby();
	Beacon b;
	b.code = _code;
	b.hostName = hostName;
	b.players = 1;
	b.maxPlayers = kMaxPlayers;
	b.gamePort = _socket.localPort();
	if (!_responder.start(b, opts.discoveryPort))
	{
		_socket.close();
		return false;
	}
	_lobby.addPlayer(hostName, true);
	log("hosting room %s on %u", _code.c_str(), unsigned(_socket.localPort()));
	return true;
}

void HostSession::stop(bool notifyClients)
{
	if (!_socket.isOpen())
		return;
	if (notifyClients)
	{
		const MsgType quitMsg = (_phase == Phase::Battle || _phase == Phase::Loading) ? MsgType::LeaveBattle : MsgType::Leave;
		for (auto &kv : _peers)
			for (int i = 0; i < 2; ++i)
				sendPacket(kv.first, kv.second.channel.wrapUnreliable(quitMsg, {}));
	}
	_peers.clear();
	_responder.stop();
	_socket.close();
	_phase = Phase::Ended;
	log("room %s closed", _code.c_str());
}

bool HostSession::setMode(uint8_t mode, uint8_t mapId)
{
	if (_phase != Phase::Lobby)
		return false;
	return _lobby.setMode(mode, mapId);
}

std::vector<HostEvent> HostSession::pollEvents()
{
	std::vector<HostEvent> out;
	out.swap(_events);
	return out;
}

std::vector<ClientActionQueued> HostSession::pollClientActions()
{
	std::vector<ClientActionQueued> out;
	out.swap(_clientActions);
	return out;
}

RemoteController *HostSession::remoteController(uint8_t slotIndex)
{
	if (slotIndex >= _remoteInputs.size())
		return nullptr;
	return &_remoteInputs[slotIndex];
}

bool HostSession::sendPacket(const NetAddr &to, const std::vector<uint8_t> &pkt)
{
	if (pkt.empty())
		return false;
	if (pkt.size() > kMaxPacket)
	{
		++_oversizeDrops;
		log("dropping %zu-byte packet type %u to %s (limit %zu)", pkt.size(), pkt.size() > 5 ? unsigned(pkt[5]) : 0u,
			to.str().c_str(), kMaxPacket);
		return false;
	}
	_socket.sendTo(to, pkt.data(), pkt.size());
	return true;
}

void HostSession::sendRaw(const NetAddr &to, MsgType type, const std::vector<uint8_t> &payload)
{
	PacketHeader h;
	h.type = uint8_t(type);
	ByteWriter w;
	writeHeader(h, w);
	w.bytes(payload.data(), payload.size());
	sendPacket(to, w.data());
}

std::vector<std::vector<uint8_t>> HostSession::buildSnapshotPackets(const BattleSnapshot &snap, bool *truncated)
{
	std::vector<std::vector<uint8_t>> out;
	for (const auto &part : splitSnapshot(snap, kSnapshotBudget, truncated))
	{
		PacketHeader h;
		h.type = uint8_t(MsgType::BattleSnapshot);
		ByteWriter w;
		writeHeader(h, w);
		if (!encode(part, w))
			continue;
		out.push_back(std::move(w.data()));
	}
	return out;
}

void HostSession::broadcastReliable(MsgType type, const std::vector<uint8_t> &bytes)
{
	for (auto &kv : _peers)
		kv.second.channel.queueReliable(type, bytes);
}

void HostSession::broadcastSnapshot(const BattleSnapshot &snap)
{
	if (!_socket.isOpen() || _phase != Phase::Battle)
		return;
	bool truncated = false;
	const auto parts = splitSnapshot(snap, kSnapshotBudget, &truncated);
	if (truncated && (_snapshotsTruncated++ % 100) == 0)
		log("snapshot tick %u needs more than %u parts: some minions/units left out", unsigned(snap.tick),
			unsigned(kMaxSnapshotParts));
	// host-side cadence for the same [NARSEN_NET] summary joiners get (bytes are counted per peer)
	_net.noteSnapshot(snap.tick, uint8_t(parts.size()), 0, _now);
	for (const auto &part : parts)
	{
		ByteWriter w;
		if (!encode(part, w))
			continue;
		for (auto &kv : _peers)
		{
			if (!sendPacket(kv.first, kv.second.channel.wrapUnreliable(MsgType::BattleSnapshot, w.data())))
				continue;
			_net.noteSent(w.data().size());
		}
	}
}

void HostSession::broadcastBattleEvent(const BattleEvent &ev)
{
	if (!_socket.isOpen())
		return;
	broadcastReliable(MsgType::BattleEvent, toBytes(ev));
	flushOutgoing();
}

void HostSession::broadcastDamageBatch(const DamageBatch &batch)
{
	if (!_socket.isOpen() || _phase != Phase::Battle || batch.popups.empty())
		return;
	const auto bytes = toBytes(batch);
	for (auto &kv : _peers)
		sendPacket(kv.first, kv.second.channel.wrapUnreliable(MsgType::DamageBatch, bytes));
}

void HostSession::flushOutgoing()
{
	for (auto &kv : _peers)
	{
		std::vector<std::vector<uint8_t>> packets;
		kv.second.channel.buildOutgoing(_now, packets);
		for (auto &pkt : packets)
			sendPacket(kv.first, pkt);
	}
}

void HostSession::refreshBeacon()
{
	if (_phase != Phase::Lobby)
		return;
	Beacon b;
	b.code = _code;
	b.hostName = _hostName;
	b.players = uint8_t(_lobby.playerCount());
	b.maxPlayers = kMaxPlayers;
	b.gamePort = _socket.localPort();
	_responder.setBeacon(b);
}

bool HostSession::convertPlayerToCom(uint8_t playerId)
{
	if (playerId == kNoPlayer || (_phase != Phase::Loading && _phase != Phase::Battle))
		return false;
	for (auto &s : _goBattle.lineup)
	{
		if (s.playerId != playerId)
			continue;
		s.playerId = kNoPlayer;
		if (s.slotIndex < _remoteInputs.size())
			_remoteInputs[s.slotIndex].reset();
		BattleEvent ev;
		ev.kind = uint8_t(BattleEventKind::PlayerToCom);
		ev.slotIndex = s.slotIndex;
		ev.name = s.name;
		broadcastBattleEvent(ev);
		return true;
	}
	return false;
}

void HostSession::removePeer(const NetAddr &addr, HostEvent::Type why, KickReason kick)
{
	auto it = _peers.find(addr);
	if (it == _peers.end())
		return;
	const uint8_t id = it->second.id;
	if (why == HostEvent::PlayerTimedOut)
	{
		// tell the peer why it is gone (it may still be listening, e.g. stuck on the load screen)
		const auto body = toBytes(Kicked{uint8_t(kick)});
		for (int i = 0; i < 2; ++i)
			sendPacket(addr, it->second.channel.wrapUnreliable(MsgType::Kicked, body));
	}
	_peers.erase(it);
	_lobby.removePlayer(id);

	if (_phase == Phase::Select)
	{
		for (auto &s : _selectState.slots)
		{
			if (s.playerId == id)
			{
				s.playerId = kNoPlayer;
				s.name = "COM";
				s.ready = !s.hero.empty();
			}
		}
		++_selectState.rev;
		advanceSelectIfReady(false); // the leaver may have been the last one not ready
	}
	else if (_phase == Phase::Loading || _phase == Phase::Battle)
	{
		// Loading too: the lineup already went out with GoBattle, so peers (and the host's own
		// battle) must learn that this slot is now played by the host AI
		convertPlayerToCom(id);
	}

	_events.push_back({why, id});
	log("player %u %s", unsigned(id), why == HostEvent::PlayerLeft ? "left" : "timed out");
}

int HostSession::slotForPlayer(uint8_t playerId) const
{
	// once the lineup is fixed it is the truth: a surrendered/converted player owns no slot
	const auto &slots = (_phase == Phase::Loading || _phase == Phase::Battle || _phase == Phase::Ended)
							? _goBattle.lineup
							: _selectState.slots;
	for (const auto &s : slots)
		if (s.playerId == playerId)
			return int(s.slotIndex);
	return -1;
}

uint8_t HostSession::resolveMapId(uint8_t mapId, uint32_t seed) const
{
	if (mapId >= 1 && mapId <= kMaxMapId)
		return mapId;
	return uint8_t(1 + (seed % kMaxMapId));
}

bool HostSession::startSelect(uint32_t matchSeed, bool enemyGuardian, bool teamGuardian,
							  const std::vector<std::string> &heroPool)
{
	if (_phase != Phase::Lobby || _lobby.playerCount() < 2)
		return false;

	const auto &st = _lobby.snapshot();
	uint8_t ts = teamSizeForOnlineMode(st.mode);
	if (ts < 2)
		ts = 2;
	const size_t totalSlots = size_t(ts) * 2;
	if (st.slots.size() > totalSlots)
		return false;

	_heroPool = heroPool;
	_phase = Phase::Select;
	_phaseStartedAt = _now;
	_responder.stop(); // no new joins once START pressed

	_startMatch = StartMatch{};
	_startMatch.seed = matchSeed;
	_startMatch.mode = st.mode;
	_startMatch.teamSize = ts;
	_startMatch.mapId = resolveMapId(st.mapId, matchSeed);
	_startMatch.enemyGuardian = enemyGuardian;
	_startMatch.teamGuardian = teamGuardian;
	_startMatch.slots.clear();

	// Slots 0..ts-1 are Konoha (host's team), ts..2ts-1 Akatsuki.
	// Joined players fill Host's team first in lobby order (so friends are teammates),
	// overflowing to Akatsuki only if more than `ts` humans join; empty slots become COMs.
	std::vector<SelectSlot> slots(totalSlots);
	for (size_t i = 0; i < totalSlots; ++i)
	{
		slots[i].slotIndex = uint8_t(i);
		slots[i].group = uint8_t(i < ts ? 0 : 1);
		slots[i].playerId = kNoPlayer;
	}
	for (size_t h = 0; h < st.slots.size() && h < totalSlots; ++h)
	{
		slots[h].playerId = st.slots[h].playerId;
		slots[h].name = st.slots[h].name;
	}
	size_t comNum = 1;
	for (auto &slot : slots)
		if (slot.playerId == kNoPlayer)
			slot.name = "COM " + std::to_string(comNum++);
	_startMatch.slots = std::move(slots);

	_selectState = SelectState{};
	_selectState.rev = 1;
	_selectState.remainingSec = float(kSelectTimeoutSec);
	_selectState.allReady = false;
	_selectState.slots = _startMatch.slots;
	_selectSentRev = 0;

	broadcastReliable(MsgType::StartMatch, toBytes(_startMatch));
	_events.push_back({HostEvent::SelectChanged, kNoPlayer});
	log("match START: mode=%u teamSize=%u map=%u humans=%zu",
		unsigned(st.mode), unsigned(ts), unsigned(_startMatch.mapId), st.slots.size());
	return true;
}

bool HostSession::pickHero(uint8_t slotIndex, const std::string &hero, uint8_t actorPlayerId)
{
	if (_phase != Phase::Select || hero.empty() || slotIndex >= _selectState.slots.size())
		return false;

	auto &target = _selectState.slots[slotIndex];
	// Clients can pick only their own slot; Host (0) can pick own slot or any COM slot
	if (actorPlayerId == 0)
	{
		if (target.playerId != 0 && target.playerId != kNoPlayer)
			return false;
	}
	else if (target.playerId != actorPlayerId)
	{
		return false;
	}

	// Disallow picking a hero (or another skin of the same base hero) already locked into another slot
	const std::string heroBase = canonicalHeroKey(hero);
	for (const auto &s : _selectState.slots)
	{
		if (s.slotIndex != slotIndex && !s.hero.empty() && canonicalHeroKey(s.hero) == heroBase)
			return false;
	}

	target.hero = hero;
	if (target.playerId == kNoPlayer)
		target.ready = true;
	else
		target.ready = false; // changing pick requires confirming Ready again

	++_selectState.rev;
	_events.push_back({HostEvent::SelectChanged, target.playerId});
	return true;
}

bool HostSession::setSelectReady(bool ready, uint8_t actorPlayerId)
{
	if (_phase != Phase::Select)
		return false;
	const int mySlot = slotForPlayer(actorPlayerId);
	if (mySlot < 0)
		return false;
	auto &s = _selectState.slots[size_t(mySlot)];
	if (ready && s.hero.empty())
		return false;
	if (s.ready != ready)
	{
		s.ready = ready;
		++_selectState.rev;
		_events.push_back({HostEvent::SelectChanged, actorPlayerId});
	}
	advanceSelectIfReady(false);
	return true;
}

void HostSession::advanceSelectIfReady(bool forceTimeout)
{
	if (_phase != Phase::Select)
		return;

	uint32_t rng = _startMatch.seed ^ _selectState.rev;
	bool readyToGo = true;
	for (auto &s : _selectState.slots)
	{
		if (forceTimeout)
		{
			if (s.hero.empty())
				s.hero = pickUnusedHero(_heroPool, _selectState.slots, rng);
			s.ready = true;
		}
		else
		{
			if (s.hero.empty() || !s.ready)
			{
				readyToGo = false;
				break;
			}
		}
	}
	if (!readyToGo && !forceTimeout)
		return;

	_selectState.allReady = true;
	++_selectState.rev;
	_goBattle = GoBattle{};
	_goBattle.seed = _startMatch.seed;
	_goBattle.mode = _startMatch.mode;
	_goBattle.teamSize = _startMatch.teamSize;
	_goBattle.mapId = _startMatch.mapId;
	_goBattle.enemyGuardian = _startMatch.enemyGuardian;
	_goBattle.teamGuardian = _startMatch.teamGuardian;
	_goBattle.lineup = _selectState.slots;

	_phase = Phase::Loading;
	_phaseStartedAt = _now;
	_hostLoaded = false;
	for (auto &kv : _peers)
		kv.second.loaded = false;

	broadcastReliable(MsgType::GoBattle, toBytes(_goBattle));
	_events.push_back({HostEvent::GoBattle, kNoPlayer});
}

bool HostSession::notifyLoaded(uint8_t actorPlayerId)
{
	if (_phase != Phase::Loading)
		return false;
	if (actorPlayerId == 0)
		_hostLoaded = true;
	else
	{
		for (auto &kv : _peers)
			if (kv.second.id == actorPlayerId)
				kv.second.loaded = true;
	}
	advanceLoadingIfReady(false);
	return true;
}

void HostSession::advanceLoadingIfReady(bool forceTimeout)
{
	if (_phase != Phase::Loading || !_hostLoaded)
		return;

	if (forceTimeout)
	{
		std::vector<NetAddr> stale;
		for (const auto &kv : _peers)
			if (!kv.second.loaded)
				stale.push_back(kv.first);
		for (const auto &a : stale)
			removePeer(a, HostEvent::PlayerTimedOut, KickReason::LoadTimeout);
	}
	else
	{
		for (const auto &kv : _peers)
			if (!kv.second.loaded)
				return;
	}

	_phase = Phase::Battle;
	_phaseStartedAt = _now;
	for (auto &rc : _remoteInputs)
		rc.reset();

	BeginMatch bm{0};
	broadcastReliable(MsgType::BeginMatch, toBytes(bm));
	_events.push_back({HostEvent::BeginMatch, kNoPlayer});
}

bool HostSession::finishMatch(bool konohaWin, uint16_t kKills, uint16_t aKills, uint16_t totalSec)
{
	// the only sender of MatchEnd, exactly once per match
	if (_matchEndSent || (_phase != Phase::Battle && _phase != Phase::Loading))
		return false;
	_matchEndSent = true;
	BattleEvent ev;
	ev.kind = uint8_t(BattleEventKind::MatchEnd);
	ev.flags = konohaWin ? 1 : 0;
	ev.arg1 = kKills;
	ev.arg2 = aKills;
	ev.tick = totalSec;
	broadcastReliable(MsgType::BattleEvent, toBytes(ev));
	_phase = Phase::Ended;
	return true;
}

void HostSession::handlePacket(const NetAddr &from, const uint8_t *data, size_t n, double now)
{
	ByteReader r(data, n);
	PacketHeader h;
	if (!readHeader(r, h))
		return;

	auto it = _peers.find(from);
	if (it == _peers.end())
	{
		if (h.type != uint8_t(MsgType::JoinRequest))
			return;
		JoinRequest req;
		if (!decode(r, req))
			return;
		RejectReason reason{};
		if (h.version != kProtocolVersion || req.protoVersion != kProtocolVersion)
			reason = RejectReason::Version;
		else if (req.code != _code)
			reason = RejectReason::BadCode;
		else if (_phase != Phase::Lobby) // B11: reject joins once battle/select started
			reason = RejectReason::Started;
		else
		{
			// B15: deduplicate rejoin from new port using clientId if present
			if (req.clientId != 0)
			{
				for (auto oldIt = _peers.begin(); oldIt != _peers.end(); ++oldIt)
				{
					if (oldIt->second.clientId == req.clientId)
					{
						Peer moved = std::move(oldIt->second);
						_peers.erase(oldIt);
						moved.lastHeard = now;
						moved.channel = ReliableChannel();
						moved.channel.queueReliable(MsgType::JoinAccept, toBytes(JoinAccept{moved.id}));
						_lobby.updateSlotName(moved.id, req.name);
						_sentRev = 0; // push fresh lobby snapshot to rejoined peer
						_peers.emplace(from, std::move(moved));
						return;
					}
				}
			}
			if (_lobby.playerCount() >= kMaxPlayers)
				reason = RejectReason::Full;
		}
		if (reason != RejectReason{})
		{
			sendRaw(from, MsgType::JoinReject, toBytes(JoinReject{uint8_t(reason)}));
			return;
		}
		const uint8_t id = _lobby.addPlayer(req.name, false);
		Peer &peer = _peers[from];
		peer.id = id;
		peer.clientId = req.clientId;
		peer.lastHeard = now;
		peer.channel.queueReliable(MsgType::JoinAccept, toBytes(JoinAccept{id}));
		_events.push_back({HostEvent::PlayerJoined, id});
		log("player %u '%s' joined from %s", unsigned(id), req.name.c_str(), from.str().c_str());
		return;
	}

	Peer &peer = it->second;
	peer.lastHeard = now;
	_lobby.setSlotConnected(peer.id, true);
	std::vector<Delivered> msgs;
	peer.channel.onReceive(h, r, msgs);
	for (const auto &m : msgs)
	{
		switch (m.type)
		{
		case MsgType::Leave:
		case MsgType::LeaveBattle:
			removePeer(from, HostEvent::PlayerLeft);
			return;
		case MsgType::PickHero:
		{
			PickHero p;
			if (fromBytes(m.payload, p))
				pickHero(p.slotIndex, p.hero, peer.id);
			break;
		}
		case MsgType::SelectReady:
		{
			SelectReady sr;
			if (fromBytes(m.payload, sr))
				setSelectReady(sr.ready, peer.id);
			break;
		}
		case MsgType::ClientLoaded:
		{
			ClientLoaded cl;
			if (fromBytes(m.payload, cl) && cl.ok)
				notifyLoaded(peer.id);
			break;
		}
		case MsgType::Ping:
		{
			Ping ping;
			if (fromBytes(m.payload, ping))
			{
				Pong pong;
				pong.nonce = ping.nonce;
				sendPacket(from, _peers[from].channel.wrapUnreliable(MsgType::Pong, toBytes(pong)));
				flushOutgoing();
			}
			break;
		}
		case MsgType::Pong:
		{
			// the host pings every peer too, so its [NARSEN_NET] line has a real RTT
			Pong pong;
			if (fromBytes(m.payload, pong))
			{
				auto sent = peer.pings.find(pong.nonce);
				if (sent != peer.pings.end())
				{
					_net.noteRtt((now - sent->second) * 1000.0);
					peer.pings.erase(sent);
				}
			}
			break;
		}
		case MsgType::PlayerInput:
		{
			if (_phase == Phase::Battle)
			{
				PlayerInput pi;
				if (fromBytes(m.payload, pi))
				{
					const int slotIdx = slotForPlayer(peer.id);
					if (slotIdx >= 0 && size_t(slotIdx) < _remoteInputs.size())
						_remoteInputs[size_t(slotIdx)].pushSamples(pi.samples, now);
				}
			}
			break;
		}
		case MsgType::ClientAction:
		{
			ClientAction ca;
			if (_phase == Phase::Battle && fromBytes(m.payload, ca) &&
				ca.kind == uint8_t(ClientActionKind::Surrender))
			{
				if (convertPlayerToCom(peer.id))
				{
					_events.push_back({HostEvent::PlayerSurrendered, peer.id});
					log("player %u surrendered: slot handed to COM", unsigned(peer.id));
				}
			}
			else if (_phase == Phase::Battle && fromBytes(m.payload, ca))
			{
				const int slotIdx = slotForPlayer(peer.id);
				if (slotIdx >= 0)
					_clientActions.push_back({peer.id, uint8_t(slotIdx), ca.kind, ca.arg});
			}
			break;
		}
		default:
			break;
		}
	}
}

void HostSession::update(double now)
{
	if (!_socket.isOpen())
		return;
	_now = now;
	if (_phase == Phase::Lobby)
		_responder.update();

	uint8_t buf[kMaxPacket];
	NetAddr from;
	int n;
	while ((n = _socket.recvFrom(from, buf, sizeof(buf))) >= 0)
		handlePacket(from, buf, size_t(n), now);

	std::vector<NetAddr> lost;
	for (auto &kv : _peers)
	{
		const double silence = now - kv.second.lastHeard;
		const double timeout = _phase == Phase::Lobby ? _opts.timeout : _opts.matchTimeout;
		if (silence > timeout || kv.second.channel.failed())
			lost.push_back(kv.first);
		else if (_phase == Phase::Lobby && silence > _opts.timeout * 0.45)
			_lobby.setSlotConnected(kv.second.id, false);
	}
	for (auto &a : lost)
		removePeer(a, HostEvent::PlayerTimedOut, KickReason::Unresponsive);

	if (_phase == Phase::Lobby)
	{
		const LobbyState &state = _lobby.snapshot();
		if (state.rev != _sentRev)
		{
			_sentRev = state.rev;
			refreshBeacon();
			broadcastReliable(MsgType::LobbyState, toBytes(state));
			_events.push_back({HostEvent::LobbyChanged, kNoPlayer});
		}
	}
	else if (_phase == Phase::Select)
	{
		const double elapsed = now - _phaseStartedAt;
		const float rem = float(std::max(0.0, kSelectTimeoutSec - elapsed));
		const float prevFloor = std::floor(_selectState.remainingSec);
		const float nextFloor = std::floor(rem);
		_selectState.remainingSec = rem;
		if (elapsed >= kSelectTimeoutSec)
			advanceSelectIfReady(true);
		else if (_selectState.rev != _selectSentRev || nextFloor != prevFloor)
		{
			_selectSentRev = _selectState.rev;
			broadcastReliable(MsgType::SelectState, toBytes(_selectState));
		}
	}
	else if (_phase == Phase::Loading)
	{
		if (now - _phaseStartedAt >= kLoadTimeoutSec)
			advanceLoadingIfReady(true);
		else
			advanceLoadingIfReady(false); // a peer that left while loading no longer holds the barrier
	}

	for (auto &kv : _peers)
	{
		Peer &p = kv.second;
		std::vector<std::vector<uint8_t>> packets;
		p.channel.buildOutgoing(now, packets);
		if (p.lastBeat < 0 || now - p.lastBeat >= _opts.heartbeatInterval)
		{
			p.lastBeat = now;
			packets.push_back(p.channel.wrapUnreliable(MsgType::Heartbeat, {}));
		}
		if (p.lastPing < 0 || now - p.lastPing >= 1.0)
		{
			p.lastPing = now;
			Ping ping;
			ping.nonce = ++p.pingNonce;
			p.pings[ping.nonce] = now;
			while (p.pings.size() > 16)
				p.pings.erase(p.pings.begin());
			packets.push_back(p.channel.wrapUnreliable(MsgType::Ping, toBytes(ping)));
		}
		for (auto &pkt : packets)
			sendPacket(kv.first, pkt);
	}
}
} // namespace online
