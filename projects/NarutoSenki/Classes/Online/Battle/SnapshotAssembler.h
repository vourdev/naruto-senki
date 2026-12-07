// Joiner-side reassembly of split BattleSnapshot ticks. Parts of the newest tick are applied
// as they arrive; only when every part of a tick arrived does the joiner learn the complete
// set of live minions/units, and only then may it remove local copies the host no longer has.
#pragma once
#include "Online/Proto/Messages.h"

#include <cstdint>
#include <vector>

namespace online
{
struct SnapshotFrame
{
	uint32_t tick = 0;
	bool world = true; // the completed tick carried the minion/unit lists
	std::vector<uint16_t> flogIds; // every minion alive on the host at `tick`
	std::vector<uint16_t> unitIds; // every guardian/clone/summon alive on the host at `tick`
};

class SnapshotAssembler
{
public:
	enum class Result
	{
		Stale,	  // older tick or duplicate part: ignore its contents
		Partial,  // newest tick, apply its contents, more parts pending
		Complete, // this part completed its tick: `out` holds the full id sets
	};

	Result add(const BattleSnapshot &part, SnapshotFrame &out);
	void reset();

	bool hasTick() const { return _hasTick; }
	uint32_t tick() const { return _tick; }

private:
	bool _hasTick = false;
	bool _done = false;
	bool _world = true;
	uint32_t _tick = 0;
	uint8_t _partCount = 0;
	uint16_t _gotMask = 0;
	SnapshotFrame _frame;
};
} // namespace online
