#include "Online/Proto/Messages.h"

#include <algorithm>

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
	w.u32(m.clientId);
	return true;
}

bool decode(ByteReader &r, JoinRequest &m)
{
	if (!(r.str(m.code) && r.str(m.name) && r.u8(m.protoVersion)))
		return false;
	if (!r.u32(m.clientId))
		m.clientId = 0;
	return true;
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

bool encode(const SelectSlot &m, ByteWriter &w)
{
	w.u8(m.slotIndex);
	w.u8(m.playerId);
	w.u8(m.group);
	w.str(m.name);
	w.str(m.hero);
	w.u8(m.ready ? 1 : 0);
	return true;
}

bool decode(ByteReader &r, SelectSlot &m)
{
	uint8_t rdy = 0;
	if (!(r.u8(m.slotIndex) && r.u8(m.playerId) && r.u8(m.group) && r.str(m.name) && r.str(m.hero) && r.u8(rdy)))
		return false;
	m.ready = rdy != 0;
	return true;
}

bool encode(const StartMatch &m, ByteWriter &w)
{
	w.u32(m.seed);
	w.u8(m.mode);
	w.u8(m.teamSize);
	w.u8(m.mapId);
	w.u8(uint8_t((m.enemyGuardian ? 1 : 0) | (m.teamGuardian ? 2 : 0)));
	w.u8(uint8_t(m.slots.size()));
	for (const auto &s : m.slots)
		encode(s, w);
	return true;
}

bool decode(ByteReader &r, StartMatch &m)
{
	uint8_t flags = 0, n = 0;
	if (!(r.u32(m.seed) && r.u8(m.mode) && r.u8(m.teamSize) && r.u8(m.mapId) && r.u8(flags) && r.u8(n)) || n > kMaxSlots)
		return false;
	m.enemyGuardian = (flags & 1) != 0;
	m.teamGuardian = (flags & 2) != 0;
	m.slots.clear();
	for (uint8_t i = 0; i < n; ++i)
	{
		SelectSlot s;
		if (!decode(r, s))
			return false;
		m.slots.push_back(std::move(s));
	}
	return true;
}

bool encode(const PickHero &m, ByteWriter &w)
{
	w.u8(m.slotIndex);
	w.str(m.hero);
	return true;
}

bool decode(ByteReader &r, PickHero &m) { return r.u8(m.slotIndex) && r.str(m.hero); }

bool encode(const SelectReady &m, ByteWriter &w)
{
	w.u8(m.ready ? 1 : 0);
	return true;
}

bool decode(ByteReader &r, SelectReady &m)
{
	uint8_t v = 0;
	if (!r.u8(v))
		return false;
	m.ready = v != 0;
	return true;
}

bool encode(const SelectState &m, ByteWriter &w)
{
	w.u32(m.rev);
	w.f32q(m.remainingSec, 0.1f);
	w.u8(m.allReady ? 1 : 0);
	w.u8(uint8_t(m.slots.size()));
	for (const auto &s : m.slots)
		encode(s, w);
	return true;
}

bool decode(ByteReader &r, SelectState &m)
{
	uint8_t allRdy = 0, n = 0;
	if (!(r.u32(m.rev) && r.f32q(m.remainingSec, 0.1f) && r.u8(allRdy) && r.u8(n)) || n > kMaxSlots)
		return false;
	m.allReady = allRdy != 0;
	m.slots.clear();
	for (uint8_t i = 0; i < n; ++i)
	{
		SelectSlot s;
		if (!decode(r, s))
			return false;
		m.slots.push_back(std::move(s));
	}
	return true;
}

bool encode(const GoBattle &m, ByteWriter &w)
{
	w.u32(m.seed);
	w.u8(m.mode);
	w.u8(m.teamSize);
	w.u8(m.mapId);
	w.u8(uint8_t((m.enemyGuardian ? 1 : 0) | (m.teamGuardian ? 2 : 0)));
	w.u8(uint8_t(m.lineup.size()));
	for (const auto &s : m.lineup)
		encode(s, w);
	return true;
}

bool decode(ByteReader &r, GoBattle &m)
{
	uint8_t flags = 0, n = 0;
	if (!(r.u32(m.seed) && r.u8(m.mode) && r.u8(m.teamSize) && r.u8(m.mapId) && r.u8(flags) && r.u8(n)) || n > kMaxSlots)
		return false;
	m.enemyGuardian = (flags & 1) != 0;
	m.teamGuardian = (flags & 2) != 0;
	m.lineup.clear();
	for (uint8_t i = 0; i < n; ++i)
	{
		SelectSlot s;
		if (!decode(r, s))
			return false;
		m.lineup.push_back(std::move(s));
	}
	return true;
}

bool encode(const ClientLoaded &m, ByteWriter &w)
{
	w.u8(m.ok);
	return true;
}

bool decode(ByteReader &r, ClientLoaded &m) { return r.u8(m.ok); }

bool encode(const BeginMatch &m, ByteWriter &w)
{
	w.u32(m.serverTick);
	return true;
}

bool decode(ByteReader &r, BeginMatch &m) { return r.u32(m.serverTick); }

bool encode(const PlayerInput &m, ByteWriter &w)
{
	const uint8_t n = uint8_t(m.samples.size() > 3 ? 3 : m.samples.size());
	w.u8(n);
	for (uint8_t i = 0; i < n; ++i)
	{
		const auto &s = m.samples[i];
		w.varint(s.tick);
		w.u8(uint8_t(s.joyX));
		w.u8(uint8_t(s.joyY));
		w.u16(s.buttons);
	}
	return true;
}

bool decode(ByteReader &r, PlayerInput &m)
{
	uint8_t n = 0;
	if (!r.u8(n) || n > 3)
		return false;
	m.samples.clear();
	for (uint8_t i = 0; i < n; ++i)
	{
		InputSample s;
		uint8_t jx = 0, jy = 0;
		if (!(r.varint(s.tick) && r.u8(jx) && r.u8(jy) && r.u16(s.buttons)))
			return false;
		s.joyX = int8_t(jx);
		s.joyY = int8_t(jy);
		m.samples.push_back(s);
	}
	return true;
}

bool encode(const ClientAction &m, ByteWriter &w)
{
	w.u8(m.kind);
	w.u8(m.arg);
	return true;
}

bool decode(ByteReader &r, ClientAction &m) { return r.u8(m.kind) && r.u8(m.arg); }

static void encodeHero(const HeroSnap &h, ByteWriter &w)
{
	w.u8(h.slotIndex);
	w.f32q(h.x, 1.0f);
	w.f32q(h.y, 1.0f);
	w.varint(h.hp);
	w.varint(h.maxHp);
	w.varint(h.ckr);
	w.varint(h.ckr2);
	w.varint(h.coin);
	w.u8(h.lv);
	w.u8(h.state);
	w.u16(h.flags);
	w.u16(h.actionSeq);
	w.u8(h.nAttackSeq);
	w.u8(h.killNum);
	w.u8(h.deadNum);
	w.u8(h.flogNum);
	w.u8(h.rebornSec);
	w.u8(h.gears[0]);
	w.u8(h.gears[1]);
	w.u8(h.gears[2]);
}

static bool decodeHero(ByteReader &r, HeroSnap &h)
{
	return r.u8(h.slotIndex) && r.f32q(h.x, 1.0f) && r.f32q(h.y, 1.0f) && r.varint(h.hp) && r.varint(h.maxHp) &&
		   r.varint(h.ckr) && r.varint(h.ckr2) && r.varint(h.coin) && r.u8(h.lv) && r.u8(h.state) &&
		   r.u16(h.flags) && r.u16(h.actionSeq) && r.u8(h.nAttackSeq) && r.u8(h.killNum) && r.u8(h.deadNum) &&
		   r.u8(h.flogNum) && r.u8(h.rebornSec) && r.u8(h.gears[0]) && r.u8(h.gears[1]) && r.u8(h.gears[2]);
}

static void encodeTower(const TowerSnap &t, ByteWriter &w)
{
	w.u8(t.towerIdx);
	w.varint(t.hp);
	w.varint(t.maxHp);
	w.u8(t.destroyed ? 1 : 0);
}

bool encode(const FlogSnap &f, ByteWriter &w)
{
	w.u16(f.flogId);
	w.u8(uint8_t((f.group & 1) | (f.flipX ? 2 : 0)));
	w.f32q(f.x, 1.0f);
	w.f32q(f.y, 1.0f);
	w.varint(f.hp);
	w.varint(f.maxHp);
	w.u8(f.state);
	return true;
}

bool decode(ByteReader &r, FlogSnap &f)
{
	uint8_t packed = 0;
	if (!(r.u16(f.flogId) && r.u8(packed) && r.f32q(f.x, 1.0f) && r.f32q(f.y, 1.0f) && r.varint(f.hp) &&
		  r.varint(f.maxHp) && r.u8(f.state)))
		return false;
	f.group = packed & 1;
	f.flipX = (packed & 2) != 0;
	return true;
}

bool encode(const UnitSnap &u, ByteWriter &w)
{
	w.u16(u.unitId);
	w.u8(u.ownerSlot);
	w.u8(uint8_t((u.group & 1) | (u.flipX ? 2 : 0) | ((u.kind & 3) << 2)));
	w.str(u.name);
	w.f32q(u.x, 1.0f);
	w.f32q(u.y, 1.0f);
	w.varint(u.hp);
	w.varint(u.maxHp);
	w.u8(u.state);
	w.u8(u.action);
	w.u8(u.actionSeq);
	return true;
}

bool decode(ByteReader &r, UnitSnap &u)
{
	uint8_t packed = 0;
	if (!(r.u16(u.unitId) && r.u8(u.ownerSlot) && r.u8(packed) && r.str(u.name) && r.f32q(u.x, 1.0f) &&
		  r.f32q(u.y, 1.0f) && r.varint(u.hp) && r.varint(u.maxHp) && r.u8(u.state) && r.u8(u.action) &&
		  r.u8(u.actionSeq)))
		return false;
	u.group = packed & 1;
	u.flipX = (packed & 2) != 0;
	u.kind = (packed >> 2) & 3;
	return true;
}

bool encode(const BattleSnapshot &m, ByteWriter &w)
{
	if (m.heroes.size() > kMaxSlots || m.towers.size() > kMaxTowerSnaps || m.flogs.size() > kMaxEntriesPerPart ||
		m.units.size() > kMaxEntriesPerPart || m.partCount == 0 || m.partCount > kMaxSnapshotParts ||
		m.part >= m.partCount)
		return false; // callers split with splitSnapshot(); never silently cut entries here
	w.varint(m.tick);
	w.u8(uint8_t((m.part & 0x0F) | ((m.partCount & 0x0F) << 4)));
	w.u8(m.world ? 1 : 0);
	w.u16(m.gameSeconds);
	w.u16(m.konohaKills);
	w.u16(m.akatsukiKills);
	w.u8(uint8_t(m.heroes.size()));
	for (const auto &h : m.heroes)
		encodeHero(h, w);
	w.u8(uint8_t(m.towers.size()));
	for (const auto &t : m.towers)
		encodeTower(t, w);
	w.u8(uint8_t(m.flogs.size()));
	for (const auto &f : m.flogs)
		encode(f, w);
	w.u8(uint8_t(m.units.size()));
	for (const auto &u : m.units)
		encode(u, w);
	return true;
}

bool decode(ByteReader &r, BattleSnapshot &m)
{
	uint8_t partInfo = 0, hn = 0, worldFlag = 1;
	if (!(r.varint(m.tick) && r.u8(partInfo) && r.u8(worldFlag) && r.u16(m.gameSeconds) && r.u16(m.konohaKills) &&
		  r.u16(m.akatsukiKills) && r.u8(hn)) ||
		hn > kMaxSlots)
		return false;
	m.part = partInfo & 0x0F;
	m.partCount = partInfo >> 4;
	m.world = worldFlag != 0;
	if (m.partCount == 0 || m.partCount > kMaxSnapshotParts || m.part >= m.partCount)
		return false;
	m.heroes.clear();
	for (uint8_t i = 0; i < hn; ++i)
	{
		HeroSnap h;
		if (!decodeHero(r, h))
			return false;
		m.heroes.push_back(h);
	}
	uint8_t tn = 0;
	if (!r.u8(tn) || tn > kMaxTowerSnaps)
		return false;
	m.towers.clear();
	for (uint8_t i = 0; i < tn; ++i)
	{
		TowerSnap t;
		uint8_t d = 0;
		if (!(r.u8(t.towerIdx) && r.varint(t.hp) && r.varint(t.maxHp) && r.u8(d)))
			return false;
		t.destroyed = d != 0;
		m.towers.push_back(t);
	}
	uint8_t fn = 0;
	if (!r.u8(fn))
		return false;
	m.flogs.clear();
	for (uint8_t i = 0; i < fn; ++i)
	{
		FlogSnap f;
		if (!decode(r, f))
			return false;
		m.flogs.push_back(f);
	}
	uint8_t un = 0;
	if (!r.u8(un))
		return false;
	m.units.clear();
	for (uint8_t i = 0; i < un; ++i)
	{
		UnitSnap u;
		if (!decode(r, u))
			return false;
		m.units.push_back(u);
	}
	return true;
}

namespace
{
template <typename T>
size_t encodedSize(const T &m)
{
	ByteWriter w;
	encode(m, w);
	return w.data().size();
}
} // namespace

std::vector<BattleSnapshot> splitSnapshot(const BattleSnapshot &full, size_t budget, bool *truncated)
{
	if (truncated)
		*truncated = false;
	std::vector<BattleSnapshot> parts;
	auto newPart = [&]() -> BattleSnapshot & {
		BattleSnapshot p;
		p.tick = full.tick;
		p.gameSeconds = full.gameSeconds;
		p.konohaKills = full.konohaKills;
		p.akatsukiKills = full.akatsukiKills;
		p.world = full.world;
		parts.push_back(std::move(p));
		return parts.back();
	};

	BattleSnapshot &first = newPart();
	first.heroes.assign(full.heroes.begin(), full.heroes.begin() + std::min<size_t>(full.heroes.size(), kMaxSlots));
	first.towers.assign(full.towers.begin(), full.towers.begin() + std::min<size_t>(full.towers.size(), kMaxTowerSnaps));
	// part/partCount are filled in at the end; size them as the 1-byte field they encode to
	size_t used = encodedSize(first);

	bool dropped = false;
	auto place = [&](size_t entrySize, auto pushInto, auto countOf) {
		BattleSnapshot *cur = &parts.back();
		if (used + entrySize > budget || countOf(*cur) >= kMaxEntriesPerPart)
		{
			if (parts.size() >= kMaxSnapshotParts)
			{
				dropped = true;
				return;
			}
			cur = &newPart();
			used = encodedSize(*cur);
		}
		pushInto(*cur);
		used += entrySize;
	};

	for (const auto &f : full.flogs)
		place(encodedSize(f), [&](BattleSnapshot &p) { p.flogs.push_back(f); },
			  [](const BattleSnapshot &p) { return p.flogs.size(); });
	for (const auto &u : full.units)
		place(encodedSize(u), [&](BattleSnapshot &p) { p.units.push_back(u); },
			  [](const BattleSnapshot &p) { return p.units.size(); });

	const uint8_t count = uint8_t(parts.size());
	for (uint8_t i = 0; i < count; ++i)
	{
		parts[i].part = i;
		parts[i].partCount = count;
	}
	if (truncated)
		*truncated = dropped;
	return parts;
}

bool encode(const BattleEvent &m, ByteWriter &w)
{
	w.varint(m.tick);
	w.u8(m.kind);
	w.u8(m.slotIndex);
	w.u16(m.arg1);
	w.u16(m.arg2);
	w.varint(m.bounty);
	w.f32q(m.x, 1.0f);
	w.f32q(m.y, 1.0f);
	w.u8(m.flags);
	w.str(m.name);
	w.str(m.extra);
	return true;
}

bool decode(ByteReader &r, BattleEvent &m)
{
	return r.varint(m.tick) && r.u8(m.kind) && r.u8(m.slotIndex) && r.u16(m.arg1) && r.u16(m.arg2) && r.varint(m.bounty) &&
		   r.f32q(m.x, 1.0f) && r.f32q(m.y, 1.0f) && r.u8(m.flags) && r.str(m.name) && r.str(m.extra);
}

bool encode(const LeaveBattle &m, ByteWriter &w)
{
	w.u8(m.slotIndex);
	return true;
}

bool decode(ByteReader &r, LeaveBattle &m) { return r.u8(m.slotIndex); }

bool encode(const Kicked &m, ByteWriter &w)
{
	w.u8(m.reason);
	return true;
}

bool decode(ByteReader &r, Kicked &m) { return r.u8(m.reason); }

bool encode(const DamagePopup &m, ByteWriter &w)
{
	w.f32q(m.x, 1.0f);
	w.f32q(m.y, 1.0f);
	w.varint(m.value);
	w.u8(m.style);
	w.u8(m.attackerSlot);
	w.u8(m.targetSlot);
	return true;
}

bool decode(ByteReader &r, DamagePopup &m)
{
	return r.f32q(m.x, 1.0f) && r.f32q(m.y, 1.0f) && r.varint(m.value) && r.u8(m.style) &&
		   r.u8(m.attackerSlot) && r.u8(m.targetSlot);
}

bool encode(const DamageBatch &m, ByteWriter &w)
{
	w.varint(m.tick);
	const uint8_t n = uint8_t(m.popups.size() > 64 ? 64 : m.popups.size());
	w.u8(n);
	for (uint8_t i = 0; i < n; ++i)
		encode(m.popups[i], w);
	return true;
}

bool decode(ByteReader &r, DamageBatch &m)
{
	m.popups.clear();
	uint8_t n = 0;
	if (!r.varint(m.tick) || !r.u8(n))
		return false;
	if (n > 64)
		n = 64;
	m.popups.resize(n);
	for (uint8_t i = 0; i < n; ++i)
		if (!decode(r, m.popups[i]))
			return false;
	return true;
}
bool encode(const Ping &m, ByteWriter &w)
{
	w.u32(m.nonce);
	return true;
}

bool decode(ByteReader &r, Ping &m)
{
	return r.u32(m.nonce);
}

bool encode(const Pong &m, ByteWriter &w)
{
	w.u32(m.nonce);
	return true;
}

bool decode(ByteReader &r, Pong &m)
{
	return r.u32(m.nonce);
}
} // namespace online
