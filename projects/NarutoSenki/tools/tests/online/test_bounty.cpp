#include "TestKit.h"

#include "Data/Bounty.hpp"

TEST(bounty_zero_below_thresholds) { CHECK_EQ(computeBounty(2, 1000), 0u); }
TEST(bounty_streak_threshold) { CHECK_EQ(computeBounty(3, 0), 150u); }
TEST(bounty_coin_threshold) { CHECK_EQ(computeBounty(0, 1500), 150u); }
TEST(bounty_capped) { CHECK_EQ(computeBounty(10, 5000), 600u); }
TEST(bounty_combined) { CHECK_EQ(computeBounty(4, 1600), 360u); }
