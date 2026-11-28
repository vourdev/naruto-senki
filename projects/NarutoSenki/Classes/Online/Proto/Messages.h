// Online Battle packet header and room / lobby / match / battle messages.
#pragma once
#include "Online/Proto/Wire.h"

#include <cstdint>
#include <string>
#include <vector>

namespace online
{
constexpr uint32_t kMagic = 0x424F534E; // "NSOB" little-endian
constexpr uint8_t kProtocolVersion = 2;
constexpr uint16_t kDiscoveryPort = 47800;
constexpr uint16_t kGamePort = 47801;
constexpr uint8_t kMaxPlayers = 10;
constexpr uint8_t kMaxTeamSize = 5;
constexpr uint8_t kMaxSlots = kMaxTeamSize * 2; // 10 total combatants (Konoha + Akatsuki)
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

	// Stage 2: character select -> loading -> authoritative host battle sync
	StartMatch = 10,
	PickHero = 11,
	SelectReady = 12,
	SelectState = 13,
	GoBattle = 14,
	ClientLoaded = 15,
	BeginMatch = 16,
	PlayerInput = 17,
	ClientAction = 18,
	BattleSnapshot = 19,
	BattleEvent = 20,
	LeaveBattle = 21,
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
	uint32_t clientId = 0;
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
	uint8_t mode = 1; // OnlineMode: 0=1v1, 6=2v2, 1=3v3, 2=4v4, 10=5v5
	uint8_t mapId = 1;
	std::vector<LobbySlot> slots;
};

struct HostSetMode
{
	uint8_t mode = 1;
	uint8_t mapId = 1;
};

// Stage 2: Character Select & Match Launch ---------------------------------

struct SelectSlot
{
	uint8_t slotIndex = 0;
	uint8_t playerId = 255; // 255 = COM slot controlled by host AI
	uint8_t group = 0;		// 0 = Konoha, 1 = Akatsuki
	std::string name;
	std::string hero;
	bool ready = false;
};

struct StartMatch
{
	uint32_t seed = 0;
	uint8_t mode = 1;
	uint8_t teamSize = 3;
	uint8_t mapId = 1;
	bool enemyGuardian = true;
	bool teamGuardian = false;
	std::vector<SelectSlot> slots;
};

struct PickHero
{
	uint8_t slotIndex = 0;
	std::string hero;
};

struct SelectReady
{
	bool ready = false;
};

struct SelectState
{
	uint32_t rev = 0;
	float remainingSec = 30.0f;
	bool allReady = false;
	std::vector<SelectSlot> slots;
};

struct GoBattle
{
	uint32_t seed = 0;
	uint8_t mode = 1;
	uint8_t teamSize = 3;
	uint8_t mapId = 1;
	bool enemyGuardian = true;
	bool teamGuardian = false;
	std::vector<SelectSlot> lineup;
};

struct ClientLoaded
{
	uint8_t ok = 1;
};

struct BeginMatch
{
	uint32_t serverTick = 0;
};

// Stage 2: Battle Input / Snapshot / Reliable Events -----------------------

enum InputButtonBits : uint16_t
{
	kBtnNAttackHold = 1u << 0,
	kBtnNAttackClick = 1u << 1,
	kBtnSkill1 = 1u << 2,
	kBtnSkill2 = 1u << 3,
	kBtnSkill3 = 1u << 4,
	kBtnOugi1 = 1u << 5,
	kBtnOugi2 = 1u << 6,
	kBtnItem1 = 1u << 7,
	kBtnGear1 = 1u << 8,
	kBtnGear2 = 1u << 9,
	kBtnGear3 = 1u << 10,
};

struct InputSample
{
	uint32_t tick = 0;
	int8_t joyX = 0; // -100..100
	int8_t joyY = 0; // -100..100
	uint16_t buttons = 0;
};

struct PlayerInput
{
	std::vector<InputSample> samples; // up to 3 most recent frames (redundant UDP protection)
};

enum class ClientActionKind : uint8_t
{
	BuyGear = 1,
	SellGear = 2,
	UseGear = 3,
	UseItem = 4,
	Surrender = 5,
};

struct ClientAction
{
	uint8_t kind = 0;
	uint8_t arg = 0;
};

struct HeroSnap
{
	uint8_t slotIndex = 0;
	float x = 0;
	float y = 0;
	uint32_t hp = 0;
	uint32_t maxHp = 0;
	uint32_t ckr = 0;
	uint32_t ckr2 = 0;
	uint32_t coin = 0;
	uint8_t lv = 1;
	uint8_t state = 0;
	uint16_t flags = 0; // bit0=flipX, bit1=visible, bit2=armored, bit3=invinc, bit4=dead, bit5=ougiLocked
	uint16_t actionSeq = 0;
	uint8_t killNum = 0;
	uint8_t deadNum = 0;
	uint8_t flogNum = 0;
	uint8_t rebornSec = 0;
	uint8_t gears[3] = {255, 255, 255};
};

struct TowerSnap
{
	uint8_t towerIdx = 0;
	uint32_t hp = 0;
	uint32_t maxHp = 0;
	bool destroyed = false;
};

struct FlogSnap
{
	uint16_t flogId = 0;
	uint8_t group = 0;
	float x = 0;
	float y = 0;
	uint32_t hp = 0;
	uint32_t maxHp = 0;
	uint8_t state = 0;
	bool flipX = false;
};

struct BattleSnapshot
{
	uint32_t tick = 0;
	uint16_t gameSeconds = 0;
	uint16_t konohaKills = 0;
	uint16_t akatsukiKills = 0;
	std::vector<HeroSnap> heroes;
	std::vector<TowerSnap> towers;
	std::vector<FlogSnap> flogs;
};

enum class BattleEventKind : uint8_t
{
	ActionCast = 1,
	Transform = 2,
	OugiStart = 3,
	OugiEnd = 4,
	KillReport = 5,
	SpawnEffect = 6,
	GuardianSpawn = 7,
	TowerDestroyed = 8,
	MatchEnd = 9,
	PlayerToCom = 10,
};

struct BattleEvent
{
	uint32_t tick = 0;
	uint8_t kind = 0;
	uint8_t slotIndex = 0;
	uint16_t arg1 = 0;
	uint16_t arg2 = 0;
	float x = 0;
	float y = 0;
	uint8_t flags = 0;
	std::string name;
	std::string extra;
};

struct LeaveBattle
{
	uint8_t slotIndex = 0;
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

bool encode(const SelectSlot &m, ByteWriter &w);
bool decode(ByteReader &r, SelectSlot &m);
bool encode(const StartMatch &m, ByteWriter &w);
bool decode(ByteReader &r, StartMatch &m);
bool encode(const PickHero &m, ByteWriter &w);
bool decode(ByteReader &r, PickHero &m);
bool encode(const SelectReady &m, ByteWriter &w);
bool decode(ByteReader &r, SelectReady &m);
bool encode(const SelectState &m, ByteWriter &w);
bool decode(ByteReader &r, SelectState &m);
bool encode(const GoBattle &m, ByteWriter &w);
bool decode(ByteReader &r, GoBattle &m);
bool encode(const ClientLoaded &m, ByteWriter &w);
bool decode(ByteReader &r, ClientLoaded &m);
bool encode(const BeginMatch &m, ByteWriter &w);
bool decode(ByteReader &r, BeginMatch &m);
bool encode(const PlayerInput &m, ByteWriter &w);
bool decode(ByteReader &r, PlayerInput &m);
bool encode(const ClientAction &m, ByteWriter &w);
bool decode(ByteReader &r, ClientAction &m);
bool encode(const BattleSnapshot &m, ByteWriter &w);
bool decode(ByteReader &r, BattleSnapshot &m);
bool encode(const BattleEvent &m, ByteWriter &w);
bool decode(ByteReader &r, BattleEvent &m);
bool encode(const LeaveBattle &m, ByteWriter &w);
bool decode(ByteReader &r, LeaveBattle &m);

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
