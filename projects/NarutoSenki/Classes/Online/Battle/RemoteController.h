// Host-side per-remote-player input buffer: orders redundant PlayerInput samples by tick,
// discards stale packets (> 500 ms), exposes held axes and keeps every button press in a FIFO
// (two quick taps, or two buttons in one frame, are two presses, not one merged edge).
#pragma once
#include "Online/Proto/Messages.h"

#include <cstddef>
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

// Buttons a joiner reports as one-shot presses (everything except the held basic attack)
constexpr uint16_t kPressButtons = uint16_t(kBtnNAttackClick | kBtnSkill1 | kBtnSkill2 | kBtnSkill3 | kBtnOugi1 |
										   kBtnOugi2 | kBtnItem1 | kBtnGear1 | kBtnGear2 | kBtnGear3);

class RemoteController
{
public:
	static constexpr double kStaleSec = 0.5; // drop queued input older than 500 ms
	static constexpr size_t kMaxPresses = 16;

	void reset();
	void pushSamples(const std::vector<InputSample> &samples, double arrivalSec);
	// Pops up to all non-stale queued steps (discarding expired ones) and merges edges cleanly.
	DecodedStep drainStep(double nowSec);
	// Next queued press (one InputButtonBits bit), oldest first; presses older than kStaleSec
	// are discarded. Call after drainStep(); the host applies one press per frame.
	bool popPress(uint16_t &button, double nowSec);
	size_t pendingPresses() const { return _presses.size(); }

	uint32_t lastTick() const { return _lastTick; }
	size_t queuedCount() const { return _queue.size(); }

private:
	struct Entry
	{
		InputSample sample;
		double arrivalSec = 0.0;
	};
	struct Press
	{
		uint16_t button = 0;
		double arrivalSec = 0.0;
	};

	uint32_t _lastTick = 0;
	bool _hasTick = false;
	uint16_t _prevButtons = 0;
	std::vector<Entry> _queue;
	std::vector<Press> _presses;
};
} // namespace online
