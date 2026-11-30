// Joiner-side bookkeeping for guardians, clones, summons and puppets (UnitSnap). Engine-free:
// GameLayer describes its local copies, the mirror decides per host unit whether to keep
// updating a bound copy, bind a fresh local copy, spawn one, and whether to replay its action.
#pragma once
#include "Online/Proto/Messages.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace online
{
class UnitMirror
{
public:
	// Snapshots a host unit may go without a local copy before the joiner spawns one: the
	// puppet's own skill normally creates it within a few frames, and binding that copy avoids
	// a duplicate. 6 snapshots ~ 0.3 s at 20 Hz.
	static constexpr uint8_t kSpawnAfterSnaps = 6;

	struct Local
	{
		uint16_t boundId = 0; // 0 = not bound to a host unit yet
		std::string name;
		uint8_t ownerSlot = 255;
		uint8_t group = 0;
		bool guardian = false;
		bool dead = false;
		float x = 0;
		float y = 0;
	};

	struct Step
	{
		int local = -1;		  // index into `locals` to update, -1 = none
		bool bind = false;	  // locals[local] must be bound to the snap's unitId now
		bool spawn = false;	  // no local copy: create one (then call onSpawned)
		bool replay = false;  // play snap.action on the copy (counter advanced)
	};

	// One step per snap. Marks the locals it binds (boundId set) so a later snap in the same
	// call cannot take them.
	std::vector<Step> plan(const std::vector<UnitSnap> &snaps, std::vector<Local> &locals);
	// The joiner created a copy for `snap`; its current action counter is the baseline.
	void onSpawned(const UnitSnap &snap) { _seenSeq[snap.unitId] = snap.actionSeq; }
	// After a complete tick: forget host units that no longer exist.
	void retain(const std::vector<uint16_t> &liveIds);
	void reset();

	size_t trackedCount() const { return _seenSeq.size() + _missing.size(); }

private:
	std::map<uint16_t, uint8_t> _missing; // host id -> snapshots seen without any local copy
	std::map<uint16_t, uint8_t> _seenSeq; // host id -> action counter already played locally
};
} // namespace online
