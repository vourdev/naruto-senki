#include "Online/Battle/RemoteController.h"

#include <algorithm>

namespace online
{
void RemoteController::reset()
{
	_lastTick = 0;
	_hasTick = false;
	_prevButtons = 0;
	_queue.clear();
	_presses.clear();
}

void RemoteController::pushSamples(const std::vector<InputSample> &samples, double arrivalSec)
{
	if (samples.empty())
		return;

	std::vector<InputSample> sorted = samples;
	std::sort(sorted.begin(), sorted.end(), [](const InputSample &a, const InputSample &b) {
		return a.tick < b.tick;
	});

	for (const auto &s : sorted)
	{
		if (_hasTick && int32_t(s.tick - _lastTick) <= 0)
			continue;
		const bool dup = std::any_of(_queue.begin(), _queue.end(), [&](const Entry &e) {
			return e.sample.tick == s.tick;
		});
		if (!dup)
			_queue.push_back(Entry{s, arrivalSec});
	}
	std::sort(_queue.begin(), _queue.end(), [](const Entry &a, const Entry &b) {
		return a.sample.tick < b.sample.tick;
	});
	while (_queue.size() > 32)
		_queue.erase(_queue.begin());
}

DecodedStep RemoteController::drainStep(double nowSec)
{
	DecodedStep out;
	// Drop stale queued samples (> 500 ms old) before applying fresh controls
	_queue.erase(std::remove_if(_queue.begin(), _queue.end(), [&](const Entry &e) {
					 return (nowSec - e.arrivalSec) > kStaleSec;
				 }),
				 _queue.end());

	if (_queue.empty())
		return out;

	// fixed order inside one sample: skills before the basic attack, item/gears last
	static const uint16_t kOrder[] = {kBtnSkill1, kBtnSkill2, kBtnSkill3, kBtnOugi1, kBtnOugi2, kBtnNAttackClick,
									  kBtnItem1,  kBtnGear1,  kBtnGear2,  kBtnGear3};
	out.hasInput = true;
	for (const auto &e : _queue)
	{
		const uint16_t b = e.sample.buttons;
		// the joiner clears its press bits after every sample, so a bit set in two consecutive
		// samples is two presses (not a held button)
		for (uint16_t bit : kOrder)
		{
			if (!(b & bit))
				continue;
			if (_presses.size() >= kMaxPresses)
				_presses.erase(_presses.begin());
			_presses.push_back(Press{bit, e.arrivalSec});
		}
		out.edgePressed |= uint16_t(b & uint16_t(~_prevButtons));
		_prevButtons = b;
		out.joyX = e.sample.joyX;
		out.joyY = e.sample.joyY;
		out.nAttackHeld = (b & kBtnNAttackHold) != 0;
		_lastTick = e.sample.tick;
		_hasTick = true;
	}
	_queue.clear();
	return out;
}

bool RemoteController::popPress(uint16_t &button, double nowSec)
{
	while (!_presses.empty())
	{
		const Press p = _presses.front();
		_presses.erase(_presses.begin());
		if (nowSec - p.arrivalSec > kStaleSec)
			continue;
		button = p.button;
		return true;
	}
	return false;
}
} // namespace online
