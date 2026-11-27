#include "Online/Proto/Messages.h"

namespace online
{
void writeHeader(const PacketHeader &h, ByteWriter &w)
{
	w.u32(h.magic);
	w.u8(h.version);
	w.u8(h.type);
	w.u16(h.seq);
	w.u16(h.ack);
	w.u32(h.ackBits);
	w.u8(h.channel);
}

bool readHeader(ByteReader &r, PacketHeader &h)
{
	if (!(r.u32(h.magic) && r.u8(h.version) && r.u8(h.type) && r.u16(h.seq) && r.u16(h.ack) &&
		  r.u32(h.ackBits) && r.u8(h.channel)))
		return false;
	return h.magic == kMagic;
}

bool encode(const Beacon &m, ByteWriter &w)
{
	w.str(m.code);
	w.str(m.hostName);
	w.u8(m.players);
	w.u8(m.maxPlayers);
	w.u16(m.gamePort);
	return true;
}

bool decode(ByteReader &r, Beacon &m)
{
	return r.str(m.code) && r.str(m.hostName) && r.u8(m.players) && r.u8(m.maxPlayers) && r.u16(m.gamePort);
}

bool encode(const Probe &m, ByteWriter &w)
{
	w.str(m.code);
	return true;
}

bool decode(ByteReader &r, Probe &m) { return r.str(m.code); }

bool encode(const JoinRequest &m, ByteWriter &w)
{
	w.str(m.code);
	w.str(m.name);
	w.u8(m.protoVersion);
	return true;
}

bool decode(ByteReader &r, JoinRequest &m)
{
	return r.str(m.code) && r.str(m.name) && r.u8(m.protoVersion);
}

bool encode(const JoinAccept &m, ByteWriter &w)
{
	w.u8(m.playerId);
	return true;
}

bool decode(ByteReader &r, JoinAccept &m) { return r.u8(m.playerId); }

bool encode(const JoinReject &m, ByteWriter &w)
{
	w.u8(m.reason);
	return true;
}

bool decode(ByteReader &r, JoinReject &m) { return r.u8(m.reason); }

bool encode(const LobbyState &m, ByteWriter &w)
{
	w.u32(m.rev);
	w.u8(m.mode);
	w.u8(m.mapId);
	w.u8(uint8_t(m.slots.size()));
	for (const auto &s : m.slots)
	{
		w.u8(s.playerId);
		w.str(s.name);
		w.u8(uint8_t((s.isHost ? 1 : 0) | (s.connected ? 2 : 0)));
	}
	return true;
}

bool decode(ByteReader &r, LobbyState &m)
{
	uint8_t n = 0;
	if (!(r.u32(m.rev) && r.u8(m.mode) && r.u8(m.mapId) && r.u8(n)) || n > kMaxPlayers)
		return false;
	m.slots.clear();
	for (uint8_t i = 0; i < n; ++i)
	{
		LobbySlot s;
		uint8_t flags = 0;
		if (!(r.u8(s.playerId) && r.str(s.name) && r.u8(flags)))
			return false;
		s.isHost = flags & 1;
		s.connected = flags & 2;
		m.slots.push_back(s);
	}
	return true;
}

bool encode(const HostSetMode &m, ByteWriter &w)
{
	w.u8(m.mode);
	w.u8(m.mapId);
	return true;
}

bool decode(ByteReader &r, HostSetMode &m) { return r.u8(m.mode) && r.u8(m.mapId); }
} // namespace online
