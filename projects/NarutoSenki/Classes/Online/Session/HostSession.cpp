#include "Online/Session/HostSession.h"

#include "Online/Core/Log.h"
#include "Online/Session/RoomCode.h"

namespace online
{
bool HostSession::start(const std::string &hostName, uint32_t seed, const SessionOptions &opts)
{
	_opts = opts;
	_hostName = hostName;
	_code = room::generate(seed);
	_lobby = Lobby();
	_lobby.addPlayer(hostName, true);
	_sentRev = 0;
	_peers.clear();
	_events.clear();
	if (!_socket.open(opts.gamePort, false, true))
		return false;
	Beacon b;
	b.code = _code;
	b.hostName = hostName;
	b.players = 1;
	b.gamePort = _socket.localPort();
	if (!_responder.start(b, opts.discoveryPort))
	{
		_socket.close();
		return false;
	}
	log("hosting room %s on %u", _code.c_str(), unsigned(_socket.localPort()));
	return true;
}

void HostSession::stop(bool notifyClients)
{
	if (!_socket.isOpen())
		return;
	if (notifyClients)
		for (auto &kv : _peers)
			for (int i = 0; i < 2; ++i)
			{
				const auto pkt = kv.second.channel.wrapUnreliable(MsgType::Leave, {});
				_socket.sendTo(kv.first, pkt.data(), pkt.size());
			}
	_peers.clear();
	_responder.stop();
	_socket.close();
	log("room %s closed", _code.c_str());
}

bool HostSession::setMode(uint8_t mode, uint8_t mapId) { return _lobby.setMode(mode, mapId); }

std::vector<HostEvent> HostSession::pollEvents()
{
	std::vector<HostEvent> out;
	out.swap(_events);
	return out;
}

void HostSession::sendRaw(const NetAddr &to, MsgType type, const std::vector<uint8_t> &payload)
{
	PacketHeader h;
	h.type = uint8_t(type);
	ByteWriter w;
	writeHeader(h, w);
	w.bytes(payload.data(), payload.size());
	_socket.sendTo(to, w.data().data(), w.data().size());
}

void HostSession::refreshBeacon()
{
	Beacon b;
	b.code = _code;
	b.hostName = _hostName;
	b.players = uint8_t(_lobby.playerCount());
	b.gamePort = _socket.localPort();
	_responder.setBeacon(b);
}

void HostSession::removePeer(const NetAddr &addr, HostEvent::Type why)
{
	auto it = _peers.find(addr);
	if (it == _peers.end())
		return;
	const uint8_t id = it->second.id;
	_peers.erase(it);
	_lobby.removePlayer(id);
	_events.push_back({why, id});
	log("player %u %s", unsigned(id), why == HostEvent::PlayerLeft ? "left" : "timed out");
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
		JoinRequest req;
		if (h.type != uint8_t(MsgType::JoinRequest) || !decode(r, req))
			return;
		RejectReason reason{};
		if (h.version != kProtocolVersion || req.protoVersion != kProtocolVersion)
			reason = RejectReason::Version;
		else if (req.code != _code)
			reason = RejectReason::BadCode;
		else if (_lobby.playerCount() >= kMaxPlayers)
			reason = RejectReason::Full;
		if (reason != RejectReason{})
		{
			sendRaw(from, MsgType::JoinReject, toBytes(JoinReject{uint8_t(reason)}));
			return;
		}
		const uint8_t id = _lobby.addPlayer(req.name, false);
		Peer &peer = _peers[from];
		peer.id = id;
		peer.lastHeard = now;
		peer.channel.queueReliable(MsgType::JoinAccept, toBytes(JoinAccept{id}));
		_events.push_back({HostEvent::PlayerJoined, id});
		log("player %u '%s' joined from %s", unsigned(id), req.name.c_str(), from.str().c_str());
		return;
	}

	Peer &peer = it->second;
	peer.lastHeard = now;
	std::vector<Delivered> msgs;
	peer.channel.onReceive(h, r, msgs);
	for (const auto &m : msgs)
	{
		if (m.type == MsgType::Leave)
		{
			removePeer(from, HostEvent::PlayerLeft);
			return;
		}
	}
}

void HostSession::update(double now)
{
	if (!_socket.isOpen())
		return;
	_now = now;
	_responder.update();

	uint8_t buf[kMaxPacket];
	NetAddr from;
	int n;
	while ((n = _socket.recvFrom(from, buf, sizeof(buf))) >= 0)
		handlePacket(from, buf, size_t(n), now);

	std::vector<NetAddr> lost;
	for (auto &kv : _peers)
		if (now - kv.second.lastHeard > _opts.timeout || kv.second.channel.failed())
			lost.push_back(kv.first);
	for (auto &a : lost)
		removePeer(a, HostEvent::PlayerTimedOut);

	const LobbyState &state = _lobby.snapshot();
	if (state.rev != _sentRev)
	{
		_sentRev = state.rev;
		refreshBeacon();
		const auto bytes = toBytes(state);
		for (auto &kv : _peers)
			kv.second.channel.queueReliable(MsgType::LobbyState, bytes);
		_events.push_back({HostEvent::LobbyChanged, kNoPlayer});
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
		for (auto &pkt : packets)
			_socket.sendTo(kv.first, pkt.data(), pkt.size());
	}
}
} // namespace online
