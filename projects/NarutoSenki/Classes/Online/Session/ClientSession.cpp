#include "Online/Session/ClientSession.h"

#include <algorithm>

#include "Online/Core/Log.h"
#include "Online/Session/RoomCode.h"

namespace online
{
bool ClientSession::join(const std::string &code, const std::string &name, double now,
						 const SessionOptions &opts, uint32_t clientId)
{
	std::string normalized;
	if (!room::normalize(code, normalized))
		return false;
	leave();
	_opts = opts;
	_code = normalized;
	_name = name;
	_clientId = clientId;
	DiscoveryOptions d;
	d.port = opts.discoveryPort;
	d.overrideTargets = opts.discoveryTargets;
	d.gateways = opts.gateways;
	d.timeout = std::max(opts.timeout, d.timeout); // search a little longer than a lobby timeout
	_finder.start(_code, now, d);
	_phase = Phase::Finding;
	_events.push_back({ClientEvent::Searching});
	return true;
}

bool ClientSession::joinAddr(const NetAddr &host, const std::string &code, const std::string &name, double now,
							 const SessionOptions &opts, uint32_t clientId)
{
	std::string normalized;
	if (!room::normalize(code, normalized))
		return false;
	leave();
	_opts = opts;
	_code = normalized;
	_name = name;
	_clientId = clientId;
	_host = host;
	_events.push_back({ClientEvent::Searching});
	beginRequest(now);
	return true;
}

void ClientSession::beginRequest(double now)
{
	_channel = ReliableChannel();
	if (!_socket.open(0, false))
	{
		fail(ClientEvent::NotFound);
		return;
	}
	_phase = Phase::Requesting;
	_requestStarted = now;
	_lastRequest = -1;
	_lastHeard = now;
	_lastBeat = -1; // B16: reset heartbeat timer per join attempt
}

void ClientSession::sendJoinRequest()
{
	JoinRequest req;
	req.code = _code;
	req.name = _name;
	req.protoVersion = _opts.protoVersion;
	req.clientId = _clientId;
	PacketHeader h;
	h.type = uint8_t(MsgType::JoinRequest);
	ByteWriter w;
	writeHeader(h, w);
	encode(req, w);
	_socket.sendTo(_host, w.data().data(), w.data().size());
}

void ClientSession::fail(ClientEvent::Type type, uint8_t reason)
{
	_events.push_back({type, reason});
	_finder.stop();
	_socket.close();
	_phase = Phase::Idle;
	_inMatch = false;
	_myId = kNoPlayer;
	log("client: %s (reason %u)",
		type == ClientEvent::HostLost	? "host lost"
		: type == ClientEvent::Rejected ? "rejected"
		: type == ClientEvent::Kicked	? "kicked"
										: "not found",
		unsigned(reason));
	_snapshots.clear(); // battle events stay: a MatchEnd may sit right before the host's Leave
	_damageBatches.clear();
}

void ClientSession::leave()
{
	if (_phase == Phase::Joined || _phase == Phase::Requesting)
		for (int i = 0; i < 2; ++i)
		{
			const auto pkt = _channel.wrapUnreliable(MsgType::Leave, {});
			_socket.sendTo(_host, pkt.data(), pkt.size());
		}
	_finder.stop();
	_socket.close();
	_phase = Phase::Idle;
	_inMatch = false;
	_myId = kNoPlayer;
	_lobby = LobbyState();
	_startMatch = StartMatch();
	_selectState = SelectState();
	_goBattle = GoBattle();
	_snapshots.clear();
	_battleEvents.clear();
	_damageBatches.clear();
}

bool ClientSession::sendPickHero(uint8_t slotIndex, const std::string &hero)
{
	if (_phase != Phase::Joined || hero.empty())
		return false;
	_channel.queueReliable(MsgType::PickHero, toBytes(PickHero{slotIndex, hero}));
	return true;
}

bool ClientSession::sendSelectReady(bool ready)
{
	if (_phase != Phase::Joined)
		return false;
	_channel.queueReliable(MsgType::SelectReady, toBytes(SelectReady{ready}));
	return true;
}

bool ClientSession::sendLoaded()
{
	if (_phase != Phase::Joined)
		return false;
	_channel.queueReliable(MsgType::ClientLoaded, toBytes(ClientLoaded{1}));
	return true;
}

void ClientSession::sendInput(const std::vector<InputSample> &samples)
{
	if (_phase != Phase::Joined || !_socket.isOpen() || samples.empty())
		return;
	PlayerInput pi;
	const size_t start = samples.size() > 3 ? samples.size() - 3 : 0;
	pi.samples.assign(samples.begin() + long(start), samples.end());
	const auto pkt = _channel.wrapUnreliable(MsgType::PlayerInput, toBytes(pi));
	_socket.sendTo(_host, pkt.data(), pkt.size());
}

void ClientSession::flushOutgoing()
{
	if (!_socket.isOpen() || _phase != Phase::Joined)
		return;
	std::vector<std::vector<uint8_t>> packets;
	_channel.buildOutgoing(_now, packets);
	for (auto &p : packets)
		_socket.sendTo(_host, p.data(), p.size());
}

bool ClientSession::sendClientAction(uint8_t kind, uint8_t arg)
{
	if (_phase != Phase::Joined)
		return false;
	_channel.queueReliable(MsgType::ClientAction, toBytes(ClientAction{kind, arg}));
	flushOutgoing();
	return true;
}

bool ClientSession::surrender(double now)
{
	if (_phase != Phase::Joined)
		return false;
	_channel.queueReliable(MsgType::ClientAction, toBytes(ClientAction{uint8_t(ClientActionKind::Surrender), 0}));
	std::vector<std::vector<uint8_t>> packets;
	_channel.buildOutgoing(now, packets);
	for (auto &p : packets)
		_socket.sendTo(_host, p.data(), p.size());
	leave();
	return true;
}

std::vector<BattleSnapshot> ClientSession::pollSnapshots()
{
	std::vector<BattleSnapshot> out;
	out.insert(out.end(), std::make_move_iterator(_snapshots.begin()), std::make_move_iterator(_snapshots.end()));
	_snapshots.clear();
	return out;
}

std::vector<BattleEvent> ClientSession::pollBattleEvents()
{
	std::vector<BattleEvent> out;
	out.swap(_battleEvents);
	return out;
}

std::vector<DamageBatch> ClientSession::pollDamageBatches()
{
	std::vector<DamageBatch> out;
	out.insert(out.end(), std::make_move_iterator(_damageBatches.begin()),
			   std::make_move_iterator(_damageBatches.end()));
	_damageBatches.clear();
	return out;
}

std::vector<ClientEvent> ClientSession::pollEvents()
{
	std::vector<ClientEvent> out;
	out.swap(_events);
	return out;
}

void ClientSession::update(double now)
{
	_now = now;
	if (_phase == Phase::Finding)
	{
		_finder.update(now);
		if (_finder.state() == RoomFinder::Found)
		{
			_host = _finder.hostAddr();
			beginRequest(now);
		}
		else if (_finder.state() == RoomFinder::NotFound)
			fail(ClientEvent::NotFound);
		return;
	}
	if (_phase != Phase::Requesting && _phase != Phase::Joined)
		return;

	uint8_t buf[kMaxPacket];
	NetAddr from;
	int n;
	while (_phase != Phase::Idle && (n = _socket.recvFrom(from, buf, sizeof(buf))) >= 0)
	{
		if (from != _host)
			continue;
		ByteReader r(buf, size_t(n));
		PacketHeader h;
		if (!readHeader(r, h))
			continue;
		_lastHeard = now;
		if (h.type == uint8_t(MsgType::JoinReject))
		{
			JoinReject rej;
			decode(r, rej);
			fail(ClientEvent::Rejected, rej.reason);
			return;
		}
		std::vector<Delivered> msgs;
		_channel.onReceive(h, r, msgs);
		for (auto &m : msgs)
		{
			switch (m.type)
			{
			case MsgType::JoinAccept:
			{
				JoinAccept acc;
				if (fromBytes(m.payload, acc))
				{
					_myId = acc.playerId;
					_phase = Phase::Joined;
					_events.push_back({ClientEvent::Joined});
					log("joined room %s as player %u", _code.c_str(), unsigned(_myId));
				}
				break;
			}
			case MsgType::LobbyState:
			{
				LobbyState st;
				if (fromBytes(m.payload, st) && st.rev >= _lobby.rev)
				{
					_lobby = st;
					_events.push_back({ClientEvent::LobbyChanged});
				}
				break;
			}
			case MsgType::StartMatch:
				_inMatch = true;
			{
				StartMatch sm;
				if (fromBytes(m.payload, sm))
				{
					_startMatch = std::move(sm);
					_selectState = SelectState{1, 30.0f, false, _startMatch.slots};
					_events.push_back({ClientEvent::SelectStarted});
				}
				break;
			}
			case MsgType::SelectState:
			{
				SelectState ss;
				if (fromBytes(m.payload, ss) && ss.rev >= _selectState.rev)
				{
					_selectState = std::move(ss);
					_events.push_back({ClientEvent::SelectChanged});
				}
				break;
			}
			case MsgType::GoBattle:
			{
				GoBattle gb;
				if (fromBytes(m.payload, gb))
				{
					_goBattle = std::move(gb);
					_events.push_back({ClientEvent::GoBattle});
				}
				break;
			}
			case MsgType::BeginMatch:
			{
				_events.push_back({ClientEvent::BeginMatch});
				break;
			}
			case MsgType::Ping:
			{
				// the host measures its own RTT with the same probe
				Ping ping;
				if (fromBytes(m.payload, ping))
				{
					Pong pong;
					pong.nonce = ping.nonce;
					const auto pkt = _channel.wrapUnreliable(MsgType::Pong, toBytes(pong));
					_socket.sendTo(_host, pkt.data(), pkt.size());
				}
				break;
			}
			case MsgType::Pong:
			{
				Pong pong;
				if (fromBytes(m.payload, pong))
				{
					auto sent = _pings.find(pong.nonce);
					if (sent != _pings.end())
					{
						_net.noteRtt((now - sent->second) * 1000.0);
						_pings.erase(sent);
					}
				}
				break;
			}
			case MsgType::BattleSnapshot:
			{
				BattleSnapshot snap;
				if (fromBytes(m.payload, snap))
				{
					_net.noteSnapshot(snap.tick, snap.partCount, m.payload.size(), now);
					_snapshots.push_back(std::move(snap));
					while (_snapshots.size() > kMaxQueuedSnapshots)
						_snapshots.pop_front();
				}
				break;
			}
			case MsgType::BattleEvent:
			{
				BattleEvent ev;
				if (fromBytes(m.payload, ev))
				{
					// nobody polls once the battle screen is gone: keep the queue bounded
					if (_battleEvents.size() >= kMaxQueuedBattleEvents)
					{
						_battleEvents.erase(_battleEvents.begin());
						if ((_droppedBattleEvents++ % 100) == 0)
							log("battle event queue full: dropping oldest");
					}
					_battleEvents.push_back(std::move(ev));
				}
				break;
			}
			case MsgType::DamageBatch:
			{
				DamageBatch db;
				if (fromBytes(m.payload, db))
				{
					_damageBatches.push_back(std::move(db));
					while (_damageBatches.size() > kMaxQueuedDamageBatches)
						_damageBatches.pop_front();
				}
				break;
			}
			case MsgType::Leave:
			case MsgType::LeaveBattle:
				fail(ClientEvent::HostLost, uint8_t(HostLostReason::HostLeft));
				return;
			case MsgType::Kicked:
			{
				Kicked k;
				fail(ClientEvent::Kicked, fromBytes(m.payload, k) ? k.reason : uint8_t(KickReason::Unresponsive));
				return;
			}
			default:
				break;
			}
		}
	}
	if (_phase == Phase::Idle)
		return;

	if (now - _lastHeard > (_inMatch ? _opts.matchTimeout : _opts.timeout) || _channel.failed())
	{
		fail(_phase == Phase::Joined ? ClientEvent::HostLost : ClientEvent::NotFound,
			 uint8_t(HostLostReason::Timeout));
		return;
	}
	if (_phase == Phase::Requesting && (_lastRequest < 0 || now - _lastRequest >= _opts.heartbeatInterval))
	{
		_lastRequest = now;
		sendJoinRequest();
	}

	std::vector<std::vector<uint8_t>> packets;
	_channel.buildOutgoing(now, packets);
	if (_phase == Phase::Joined && (_lastBeat < 0 || now - _lastBeat >= _opts.heartbeatInterval))
	{
		_lastBeat = now;
		packets.push_back(_channel.wrapUnreliable(MsgType::Heartbeat, {}));
	}
	if (_phase == Phase::Joined && (_lastPing < 0 || now - _lastPing >= 1.0))
	{
		_lastPing = now;
		Ping ping;
		ping.nonce = ++_pingNonce;
		_pings[ping.nonce] = now;
		while (_pings.size() > 16)
			_pings.erase(_pings.begin());
		packets.push_back(_channel.wrapUnreliable(MsgType::Ping, toBytes(ping)));
	}
	for (auto &p : packets)
		_socket.sendTo(_host, p.data(), p.size());
}
} // namespace online
