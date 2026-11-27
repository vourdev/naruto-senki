#include "Online/Session/Discovery.h"

#include "Online/Core/Log.h"

namespace online
{
namespace
{
void addUnique(std::vector<NetAddr> &v, NetAddr a)
{
	for (auto &x : v)
		if (x == a)
			return;
	v.push_back(a);
}

std::vector<uint8_t> packet(MsgType type, const std::vector<uint8_t> &payload)
{
	PacketHeader h;
	h.type = uint8_t(type);
	ByteWriter w;
	writeHeader(h, w);
	w.bytes(payload.data(), payload.size());
	return w.data();
}
} // namespace

std::vector<NetAddr> discoveryTargets(const std::vector<IfaceInfo> &ifaces, uint16_t port)
{
	std::vector<NetAddr> out;
	addUnique(out, NetAddr{ipv4(255, 255, 255, 255), port});
	for (const auto &i : ifaces)
	{
		if (!i.netmask)
			continue;
		addUnique(out, NetAddr{i.ip | ~i.netmask, port});
		const uint32_t gateway = (i.ip & i.netmask) | 1u;
		if (gateway != i.ip)
			addUnique(out, NetAddr{gateway, port});
	}
	return out;
}

bool BeaconResponder::start(const Beacon &beacon, uint16_t port)
{
	_beacon = beacon;
	if (!_socket.open(port, true, true))
		return false;
	log("room %s answering probes on %u", beacon.code.c_str(), unsigned(port));
	return true;
}

void BeaconResponder::update()
{
	uint8_t buf[kMaxPacket];
	NetAddr from;
	int n;
	while ((n = _socket.recvFrom(from, buf, sizeof(buf))) >= 0)
	{
		ByteReader r(buf, size_t(n));
		PacketHeader h;
		Probe probe;
		if (!readHeader(r, h) || h.type != uint8_t(MsgType::Probe) || !decode(r, probe) || probe.code != _beacon.code)
			continue;
		const auto reply = packet(MsgType::Beacon, toBytes(_beacon));
		_socket.sendTo(from, reply.data(), reply.size());
	}
}

bool RoomFinder::start(const std::string &code, double now, const DiscoveryOptions &opts)
{
	_opts = opts;
	_code = code;
	_started = now;
	_lastProbe = -1;
	_state = Searching;
	_targets = opts.overrideTargets.empty() ? discoveryTargets(UdpSocket::interfaces(), opts.port) : opts.overrideTargets;
	if (!_socket.open(0, true))
	{
		_state = NotFound;
		return false;
	}
	log("searching room %s (%zu targets)", code.c_str(), _targets.size());
	return true;
}

void RoomFinder::update(double now)
{
	if (_state != Searching)
		return;
	uint8_t buf[kMaxPacket];
	NetAddr from;
	int n;
	while ((n = _socket.recvFrom(from, buf, sizeof(buf))) >= 0)
	{
		ByteReader r(buf, size_t(n));
		PacketHeader h;
		Beacon b;
		if (!readHeader(r, h) || h.type != uint8_t(MsgType::Beacon) || !decode(r, b) || b.code != _code)
			continue;
		_beacon = b;
		_host = NetAddr{from.ip, b.gamePort};
		_state = Found;
		log("room %s found at %s", _code.c_str(), _host.str().c_str());
		_socket.close();
		return;
	}
	if (now - _started >= _opts.timeout)
	{
		_state = NotFound;
		log("room %s not found", _code.c_str());
		_socket.close();
		return;
	}
	if (_lastProbe < 0 || now - _lastProbe >= _opts.probeInterval)
	{
		_lastProbe = now;
		const auto probe = packet(MsgType::Probe, toBytes(Probe{_code}));
		for (const auto &t : _targets)
			_socket.sendTo(t, probe.data(), probe.size());
	}
}

void RoomFinder::stop()
{
	_socket.close();
	if (_state == Searching)
		_state = Idle;
}
} // namespace online
