// Rolling network health for [NARSEN_NET]: RTT/jitter from Ping/Pong plus the arrival
// pattern and size of BattleSnapshot ticks. Header-only on purpose: it adds no source file
// to Android.mk (the build lists every .cpp explicitly).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>

namespace online
{
class NetStats
{
public:
	static constexpr size_t kIntervalSamples = 32;

	void noteRtt(double ms)
	{
		if (ms < 0.0 || ms > 5000.0)
			return;
		if (!_hasRtt)
		{
			_rtt = ms;
			_hasRtt = true;
			return;
		}
		_jitter = _jitter + (std::fabs(ms - _rtt) - _jitter) * 0.2;
		_rtt = _rtt + (ms - _rtt) * 0.2;
	}

	void noteSnapshot(uint32_t tick, uint8_t parts, size_t bytes, double nowSec)
	{
		if (_lastTick != 0 && tick > _lastTick && _lastAt > 0.0)
		{
			const double iv = (nowSec - _lastAt) * 1000.0;
			if (iv > 0.0 && iv < 1000.0)
			{
				_intervals[_intervalHead] = iv;
				_intervalHead = (_intervalHead + 1) % kIntervalSamples;
				_intervalCount = std::min(_intervalCount + 1, kIntervalSamples);
			}
		}
		_lastTick = tick;
		_lastAt = nowSec;
		_lastParts = parts;
		_bytes += bytes;
		_snapshots++;
	}

	void noteSent(size_t bytes) { _bytes += bytes; }
	// Called after the periodic log line so the next line reports a fresh window.
	void resetWindow()
	{
		_bytes = 0;
		_snapshots = 0;
	}

	double rttMs() const { return _rtt; }
	double jitterMs() const { return _jitter; }
	bool hasRtt() const { return _hasRtt; }
	uint8_t lastParts() const { return _lastParts; }
	size_t bytesSinceReset() const { return _bytes; }
	size_t snapshotsSinceReset() const { return _snapshots; }

	// percentile 0..1 over the recent snapshot intervals (0.5 = median, 0.95 = p95)
	double intervalMs(double pct) const
	{
		if (_intervalCount == 0)
			return 0.0;
		std::array<double, kIntervalSamples> sorted{};
		std::copy(_intervals.begin(), _intervals.begin() + _intervalCount, sorted.begin());
		std::sort(sorted.begin(), sorted.begin() + _intervalCount);
		const double idx = pct * double(_intervalCount - 1) + 0.5;
		const size_t clamped = static_cast<size_t>(std::min<double>(std::max(idx, 0.0), double(_intervalCount - 1)));
		return sorted[clamped];
	}

	std::string summary() const
	{
		char buf[224];
		std::snprintf(buf, sizeof(buf),
					  "rtt=%.0fms jitter=%.1fms snap_p40=%.1fms snap_p95=%.1fms parts=%u bytes=%zu snaps=%zu",
					  _rtt, _jitter, intervalMs(0.4), intervalMs(0.95), unsigned(_lastParts), _bytes, _snapshots);
		return std::string(buf);
	}

private:
	double _rtt = 0.0;
	double _jitter = 0.0;
	bool _hasRtt = false;
	uint32_t _lastTick = 0;
	double _lastAt = 0.0;
	uint8_t _lastParts = 1;
	size_t _bytes = 0;
	size_t _snapshots = 0;
	std::array<double, kIntervalSamples> _intervals{};
	size_t _intervalHead = 0;
	size_t _intervalCount = 0;
};
} // namespace online
