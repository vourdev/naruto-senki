#pragma once

#include <cstdint>

// Bounty for killing a "rich" enemy hero (kill streak or large purse). Every hero on the
// killer's team receives it; the victim loses nothing.
constexpr uint32_t kBountyMinStreak = 3u;
constexpr uint32_t kBountyMinCoin = 1500u;
constexpr uint32_t kBountyPerStreak = 50u;
constexpr uint32_t kBountyCoinDivisor = 10u;
constexpr uint32_t kBountyCap = 600u;

constexpr uint32_t computeBountyRaw(uint32_t streak, uint32_t coin)
{
	return (streak < kBountyMinStreak && coin < kBountyMinCoin)
			   ? 0u
			   : (kBountyPerStreak * streak + coin / kBountyCoinDivisor < kBountyCap
					  ? kBountyPerStreak * streak + coin / kBountyCoinDivisor
					  : kBountyCap);
}

inline uint32_t computeBounty(uint32_t streak, uint32_t coin)
{
	return computeBountyRaw(streak, coin);
}

static_assert(computeBountyRaw(2, 1000) == 0, "below both thresholds");
static_assert(computeBountyRaw(3, 0) == 150, "streak threshold");
static_assert(computeBountyRaw(0, 1500) == 150, "coin threshold");
static_assert(computeBountyRaw(10, 5000) == 600, "capped");
