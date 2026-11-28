// Host-side per-remote-player input buffer: orders redundant PlayerInput samples by tick,
// discards stale packets (> 500 ms), and exposes clean edge-triggered actions + held axes.
#pragma once
#include "Online/Proto/Messages.h"

#include <cstdint>
#include <vector>

namespace online
{
struct DecodedStep
{
	bool hasInput = false;
	int8_t joyX = 0;
	int8_t joyY = 0;
	bool nAttackHeld = false;
	uint16_t edgePressed = 0; // bitmask of newly asserted InputButtonBits
};

class RemoteController
{
public:
	static constexpr double kStaleSec = 0.5; // drop queued input older than 500 ms

	void reset();
	void pushSamples(const std::vector<InputSample> &samples, double arrivalSec);
	// Pops up to all non-stale queued steps (discarding expired ones) and merges edges cleanly.
	DecodedStep drainStep(double nowSec);

	uint32_t lastTick() const { return _lastTick; }
	size_t queuedCount() const { return _queue.size(); }

private:
	struct Entry
	{
		InputSample sample;
		double arrivalSec = 0.0;
	};

	uint32_t _lastTick = 0;
	bool _hasTick = false;
	uint16_t _prevButtons = 0;
	std::vector<Entry> _queue;
};
} // namespace online
