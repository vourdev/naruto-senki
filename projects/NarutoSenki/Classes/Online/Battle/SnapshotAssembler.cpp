#include "Online/Battle/SnapshotAssembler.h"

namespace online
{
void SnapshotAssembler::reset()
{
	_hasTick = false;
	_done = false;
	_world = true;
	_tick = 0;
	_partCount = 0;
	_gotMask = 0;
	_frame = SnapshotFrame();
}

SnapshotAssembler::Result SnapshotAssembler::add(const BattleSnapshot &part, SnapshotFrame &out)
{
	if (part.partCount == 0 || part.partCount > kMaxSnapshotParts || part.part >= part.partCount)
		return Result::Stale;

	if (!_hasTick || int32_t(part.tick - _tick) > 0)
	{
		// a newer tick replaces an unfinished older one: its missing parts are lost for good
		_hasTick = true;
		_done = false;
		_tick = part.tick;
		_partCount = part.partCount;
		_gotMask = 0;
		_frame = SnapshotFrame();
		_frame.tick = part.tick;
		_world = part.world;
	}
	else if (part.tick != _tick || _done || part.partCount != _partCount)
	{
		return Result::Stale;
	}

	const uint16_t bit = uint16_t(1u << part.part);
	if (_gotMask & bit)
		return Result::Stale;
	_gotMask |= bit;
	for (const auto &f : part.flogs)
		_frame.flogIds.push_back(f.flogId);
	for (const auto &u : part.units)
		_frame.unitIds.push_back(u.unitId);

	const uint16_t full = uint16_t((1u << _partCount) - 1u);
	if (_gotMask != full)
		return Result::Partial;
	_done = true;
	_frame.world = _world;
	out = _frame;
	return Result::Complete;
}
} // namespace online
