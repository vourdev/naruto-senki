#include "Online/Battle/UnitMirror.h"

#include <algorithm>

namespace online
{
void UnitMirror::reset()
{
	_missing.clear();
	_seenSeq.clear();
}

void UnitMirror::retain(const std::vector<uint16_t> &liveIds)
{
	auto dead = [&](uint16_t id) { return std::find(liveIds.begin(), liveIds.end(), id) == liveIds.end(); };
	for (auto it = _missing.begin(); it != _missing.end();)
		it = dead(it->first) ? _missing.erase(it) : std::next(it);
	for (auto it = _seenSeq.begin(); it != _seenSeq.end();)
		it = dead(it->first) ? _seenSeq.erase(it) : std::next(it);
}

std::vector<UnitMirror::Step> UnitMirror::plan(const std::vector<UnitSnap> &snaps, std::vector<Local> &locals)
{
	std::vector<Step> out(snaps.size());
	for (size_t i = 0; i < snaps.size(); ++i)
	{
		const UnitSnap &us = snaps[i];
		Step &step = out[i];

		for (size_t l = 0; l < locals.size(); ++l)
			if (locals[l].boundId == us.unitId)
			{
				step.local = int(l);
				break;
			}

		if (step.local < 0)
		{
			// bind the copy the puppet's own skill (or GuardianSpawn) created: same side, same
			// name, same owner (guardians: any owner), nearest one
			const bool guardian = us.kind == uint8_t(UnitKind::Guardian);
			float best = 1e12f;
			for (size_t l = 0; l < locals.size(); ++l)
			{
				const Local &c = locals[l];
				if (c.boundId != 0 || c.dead || c.group != us.group || c.name != us.name || c.guardian != guardian)
					continue;
				if (!guardian && c.ownerSlot != us.ownerSlot)
					continue;
				const float dx = c.x - us.x, dy = c.y - us.y;
				if (dx * dx + dy * dy < best)
				{
					best = dx * dx + dy * dy;
					step.local = int(l);
				}
			}
			if (step.local >= 0)
			{
				step.bind = true;
				locals[size_t(step.local)].boundId = us.unitId;
				_missing.erase(us.unitId);
				_seenSeq[us.unitId] = us.actionSeq; // its own animation is already running
				continue;
			}

			uint8_t &miss = _missing[us.unitId];
			if (miss < 255)
				++miss;
			// guardians are never waited for (GuardianSpawn is reliable; a missing one is lost)
			if (guardian || miss > kSpawnAfterSnaps)
			{
				step.spawn = true;
				_missing.erase(us.unitId);
			}
			continue;
		}

		if (locals[size_t(step.local)].dead)
		{
			step.local = -1;
			continue;
		}
		auto seen = _seenSeq.find(us.unitId);
		if (seen == _seenSeq.end())
		{
			_seenSeq[us.unitId] = us.actionSeq;
		}
		else if (seen->second != us.actionSeq)
		{
			seen->second = us.actionSeq; // u8 wraps: any change is a new cast
			step.replay = true;
		}
	}
	return out;
}
} // namespace online
