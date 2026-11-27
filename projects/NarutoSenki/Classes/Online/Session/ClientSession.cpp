#include "Online/Session/ClientSession.h"

#include "Online/Core/Log.h"
#include "Online/Session/RoomCode.h"

namespace online
{
bool ClientSession::join(const std::string &code, const std::string &name, double now, const SessionOptions &opts)
{
	std::string normalized;
	if (!room::normalize(code, normalized))
		return false;
	leave();
	_opts = opts;
	_code = normalized;
	_name = name;
	DiscoveryOptions d;
	d.port = opts.discoveryPort;
	d.overrideTargets = opts.discoveryTargets;
	d.gateways = opts.gateways;
	d.timeout = opts.timeout;
	_finder.start(_code, now, d);
	_phase = Phase::Finding;
	_events.push_back({ClientEvent::Searching});
	return true;
}

bool ClientSession::joinAddr(const NetAddr &host, const std::string &code, const std::string &name, double now,
							 const SessionOptions &opts)
{
	std::string normalized;
	if (!room::normalize(code, normalized))
		return false;
	leave();
	_opts = opts;
	_code = normalized;
	_name = name;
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
}

void ClientSession::sendJoinRequest()
{
	JoinRequest req;
	req.code = _code;
	req.name = _name;
	req.protoVersion = _opts.protoVersion;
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
	_myId = kNoPlayer;
	log("client: %s (reason %u)", type == ClientEvent::HostLost ? "host lost" : type == ClientEvent::Rejected ? "rejected" : "not found",
		unsigned(reason));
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
	_myId = kNoPlayer;
	_lobby = LobbyState();
}

std::vector<ClientEvent> ClientSession::pollEvents()
{
	std::vector<ClientEvent> out;
	out.swap(_events);
	return out;
}

void ClientSession::update(double now)
{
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
			if (m.type == MsgType::JoinAccept)
			{
				JoinAccept acc;
				if (fromBytes(m.payload, acc))
				{
					_myId = acc.playerId;
					_phase = Phase::Joined;
					_events.push_back({ClientEvent::Joined});
					log("joined room %s as player %u", _code.c_str(), unsigned(_myId));
				}
			}
			else if (m.type == MsgType::LobbyState)
			{
				LobbyState st;
				if (fromBytes(m.payload, st) && st.rev >= _lobby.rev)
				{
					_lobby = st;
					_events.push_back({ClientEvent::LobbyChanged});
				}
			}
			else if (m.type == MsgType::Leave)
			{
				fail(ClientEvent::HostLost);
				return;
			}
		}
	}
	if (_phase == Phase::Idle)
		return;

	if (now - _lastHeard > _opts.timeout || _channel.failed())
	{
		fail(_phase == Phase::Joined ? ClientEvent::HostLost : ClientEvent::NotFound);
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
	for (auto &p : packets)
		_socket.sendTo(_host, p.data(), p.size());
}
} // namespace online
