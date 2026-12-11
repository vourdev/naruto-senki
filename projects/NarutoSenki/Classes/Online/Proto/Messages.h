// Online Battle packet header and room / lobby / match / battle messages.
#pragma once
#include "Online/Proto/Wire.h"

#include <cstdint>
#include <string>
#include <vector>

namespace online
{
constexpr uint32_t kMagic = 0x424F534E; // "NSOB" little-endian
constexpr uint8_t kProtocolVersion = 8; // 3: split snapshots, unit snaps, nAttackSeq, Kicked, Surrender
										// 4: UnitSnap carries the unit name and its current action + replay counter
										// 5: DamageBatch synced damage popups
										// 6: max 8 players / 4 VS 4 (5 VS 5 removed)
									// 7: Ping/Pong net stats + world tick flag (minions/units at 10 Hz)
										// 8: BattleEvent carries the kill bounty
constexpr uint16_t kDiscoveryPort = 47800;
constexpr uint16_t kGamePort = 47801;
constexpr uint8_t kMaxPlayers = 8;  // largest mode is 4 VS 4
constexpr uint8_t kMaxTeamSize = 4;
constexpr uint8_t kMaxSlots = kMaxTeamSize * 2; // 8 total combatants (Konoha + Akatsuki)
constexpr size_t kMaxPacket = 1200;
constexpr size_t kHeaderSize = 15;									// encoded PacketHeader
constexpr size_t kMaxPayload = kMaxPacket - kHeaderSize;			// largest body that fits one datagram
constexpr size_t kSnapshotBudget = kMaxPayload - 32;				// per snapshot part, with slack
constexpr uint8_t kMaxSnapshotParts = 8;
constexpr uint8_t kMaxTowerSnaps = 16;
constexpr uint8_t kMaxEntriesPerPart = 255; // flog / unit counts are u8 per part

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
	Kicked = 22,	  // host -> joiner: you were removed (KickReason)
	DamageBatch = 23, // host -> joiners: floating damage popups for a tick
	Ping = 24,		  // joiner -> host: RTT probe (nonce echoed by Pong)
	Pong = 25,		  // host -> joiner: echo of Ping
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

enum class KickReason : uint8_t
{
	Unresponsive = 1, // silent past the timeout or the reliable channel gave up
	LoadTimeout = 2,  // did not finish loading before the load barrier timed out
};

struct Kicked
{
	uint8_t reason = 0;
};

struct Ping
{
	uint32_t nonce = 0;
};

struct Pong
{
	uint32_t nonce = 0;
};

// Reason carried by ClientEvent::HostLost
enum class HostLostReason : uint8_t
{
	Timeout = 0,  // nothing heard from the host
	HostLeft = 1, // host closed the room / left the match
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
	uint8_t mode = 6; // OnlineMode: 6=2v2 (min), 1=3v3, 2=4v4 (max)
	uint8_t mapId = 1;
	std::vector<LobbySlot> slots;
};

struct HostSetMode
{
	uint8_t mode = 1;
	uint8_t mapId = 1;
};

// Stage 2: character select and match launch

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

// Stage 2: battle input, snapshots and reliable events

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
	uint8_t nAttackSeq = 0; // bumped per basic attack on the host (replaces per-hit reliable events)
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

// Guardians, clones, summons and puppets (units without a lineup slot).
enum class UnitKind : uint8_t
{
	Guardian = 0,
	Clone = 1,
	Summon = 2,
	Kugutsu = 3,
};

struct UnitSnap
{
	uint16_t unitId = 0;
	uint8_t ownerSlot = 255; // lineup slot of the master hero, 255 = none (guardian)
	uint8_t kind = 0;		 // UnitKind
	uint8_t group = 0;
	std::string name; // unit XML name: lets a joiner spawn a copy it does not have yet
	float x = 0;
	float y = 0;
	uint32_t hp = 0;
	uint32_t maxHp = 0;
	uint8_t state = 0;
	bool flipX = false;
	uint8_t action = 0;	   // ABType of the unit's latest attack/skill/ougi
	uint8_t actionSeq = 0; // bumped on every cast on the host: a change means "play `action` again"
};

// One snapshot tick is sent as 1..kMaxSnapshotParts datagrams. Part 0 carries the clock,
// score, heroes and towers; every part carries a share of the minions and units. A joiner
// only treats a minion/unit as gone when it is missing from a tick whose parts all arrived.
struct BattleSnapshot
{
	uint32_t tick = 0;
	uint8_t part = 0;
	uint8_t partCount = 1;
	bool world = true; // false: this tick carries heroes/towers only (world runs at 10 Hz)
	uint16_t gameSeconds = 0;
	uint16_t konohaKills = 0;
	uint16_t akatsukiKills = 0;
	std::vector<HeroSnap> heroes;
	std::vector<TowerSnap> towers;
	std::vector<FlogSnap> flogs;
	std::vector<UnitSnap> units;
};

// Splits a full snapshot (no caps) into parts that each encode to <= budget bytes.
// Entries beyond kMaxSnapshotParts parts are dropped (and reported by the return flag).
std::vector<BattleSnapshot> splitSnapshot(const BattleSnapshot &full, size_t budget = kSnapshotBudget,
										  bool *truncated = nullptr);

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
	uint32_t bounty = 0; // KillReport: coin paid to each hero of the killer team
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

struct DamagePopup
{
	float x = 0;
	float y = 0;
	uint32_t value = 0;
	uint8_t style = 0; // bits 0..1: 0=white, 1=yellow, 2=red; bit 2: 0x04 = flog scale
	uint8_t attackerSlot = 255;
	uint8_t targetSlot = 255;
};

struct DamageBatch
{
	uint32_t tick = 0;
	std::vector<DamagePopup> popups;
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
bool encode(const Kicked &m, ByteWriter &w);
bool decode(ByteReader &r, Kicked &m);
bool encode(const UnitSnap &m, ByteWriter &w);
bool decode(ByteReader &r, UnitSnap &m);
bool encode(const FlogSnap &m, ByteWriter &w);
bool decode(ByteReader &r, FlogSnap &m);
bool encode(const DamagePopup &m, ByteWriter &w);
bool decode(ByteReader &r, DamagePopup &m);
bool encode(const DamageBatch &m, ByteWriter &w);
bool decode(ByteReader &r, DamageBatch &m);
bool encode(const Ping &m, ByteWriter &w);
bool decode(ByteReader &r, Ping &m);
bool encode(const Pong &m, ByteWriter &w);
bool decode(ByteReader &r, Pong &m);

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
