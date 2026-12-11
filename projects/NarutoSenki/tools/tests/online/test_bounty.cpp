#include "TestKit.h"

#include "Data/Bounty.hpp"

TEST(bounty_zero_below_thresholds) { CHECK_EQ(computeBounty(2, 1000), 0u); }
TEST(bounty_streak_threshold) { CHECK_EQ(computeBounty(3, 0), 150u); }
TEST(bounty_coin_threshold) { CHECK_EQ(computeBounty(0, 1500), 150u); }
TEST(bounty_capped) { CHECK_EQ(computeBounty(10, 5000), 600u); }
TEST(bounty_combined) { CHECK_EQ(computeBounty(4, 1600), 360u); }

#include "Online/Proto/Messages.h"
#include "Online/Proto/Wire.h"

using namespace online;

TEST(bounty_kill_report_round_trip)
{
	BattleEvent ev;
	ev.kind = static_cast<uint8_t>(BattleEventKind::KillReport);
	ev.arg2 = 4;
	ev.bounty = 600;
	ev.name = "Naruto";
	ev.extra = "Sasuke";
	ByteWriter w;
	CHECK(encode(ev, w));
	ByteReader r(w.data().data(), w.data().size());
	BattleEvent out;
	CHECK(decode(r, out));
	CHECK_EQ(out.bounty, 600u);
	CHECK_EQ(out.arg2, 4);
	CHECK_EQ(out.extra, std::string("Sasuke"));
}

TEST(bounty_protocol_version_bumped) { CHECK_EQ(kProtocolVersion, 8); }
