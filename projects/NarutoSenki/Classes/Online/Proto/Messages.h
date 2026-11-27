// Online Battle packet header and stage-1 (room / lobby) messages.
#pragma once
#include "Online/Proto/Wire.h"

#include <cstdint>
#include <string>
#include <vector>

namespace online
{
constexpr uint32_t kMagic = 0x424F534E; // "NSOB" little-endian
constexpr uint8_t kProtocolVersion = 1;
constexpr uint16_t kDiscoveryPort = 47800;
constexpr uint16_t kGamePort = 47801;
constexpr uint8_t kMaxPlayers = 5;
constexpr size_t kMaxPacket = 1200;

enum class MsgType : uint8_t
{
	Beacon = 1,
	JoinRequest,
	JoinAccept,
	JoinReject,
	LobbyState,
	Leave,
	Heartbeat,
	HostSetMode,
	Probe, // joiner -> discovery port: "is room <code> here?"
};

enum class Channel : uint8_t
{
	Unreliable = 0,
	Reliable = 1,
};

struct PacketHeader
{
	uint32_t magic = kMagic;
	uint8_t version = kProtocolVersion;
	uint8_t type = 0;
	uint16_t seq = 0;	  // reliable sequence number (reliable channel only)
	uint16_t ack = 0;	  // latest reliable seq received from the peer
	uint32_t ackBits = 0; // bit i = (ack - 1 - i) received
	uint8_t channel = 0;
};

void writeHeader(const PacketHeader &h, ByteWriter &w);
// false on short data or wrong magic (version is checked by the session)
bool readHeader(ByteReader &r, PacketHeader &h);

struct Beacon
{
	std::string code;
	std::string hostName;
	uint8_t players = 0;
	uint8_t maxPlayers = kMaxPlayers;
	uint16_t gamePort = kGamePort;
};

struct Probe
{
	std::string code;
};

struct JoinRequest
{
	std::string code;
	std::string name;
	uint8_t protoVersion = kProtocolVersion;
};

struct JoinAccept
{
	uint8_t playerId = 0;
};

enum class RejectReason : uint8_t
{
	Full = 1,
	Version = 2,
	BadCode = 3,
	Started = 4,
};

struct JoinReject
{
	uint8_t reason = 0;
};

struct LobbySlot
{
	uint8_t playerId = 0;
	std::string name;
	bool isHost = false;
	bool connected = true;
};

struct LobbyState
{
	uint32_t rev = 0;
	uint8_t mode = 1; // GameMode: OneVsOne=0, Classic=1, FourVsFour=2
	uint8_t mapId = 1;
	std::vector<LobbySlot> slots;
};

struct HostSetMode
{
	uint8_t mode = 1;
	uint8_t mapId = 1;
};

bool encode(const Beacon &m, ByteWriter &w);
bool decode(ByteReader &r, Beacon &m);
bool encode(const Probe &m, ByteWriter &w);
bool decode(ByteReader &r, Probe &m);
bool encode(const JoinRequest &m, ByteWriter &w);
bool decode(ByteReader &r, JoinRequest &m);
bool encode(const JoinAccept &m, ByteWriter &w);
bool decode(ByteReader &r, JoinAccept &m);
bool encode(const JoinReject &m, ByteWriter &w);
bool decode(ByteReader &r, JoinReject &m);
bool encode(const LobbyState &m, ByteWriter &w);
bool decode(ByteReader &r, LobbyState &m);
bool encode(const HostSetMode &m, ByteWriter &w);
bool decode(ByteReader &r, HostSetMode &m);

template <typename T>
std::vector<uint8_t> toBytes(const T &m)
{
	ByteWriter w;
	encode(m, w);
	return w.data();
}

template <typename T>
bool fromBytes(const std::vector<uint8_t> &bytes, T &m)
{
	ByteReader r(bytes.data(), bytes.size());
	return decode(r, m);
}
} // namespace online
