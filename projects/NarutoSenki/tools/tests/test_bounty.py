"""Bounty: rich enemy hero death pays every hero on the killer's team (Data/Bounty.hpp)."""
import re
import unittest
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[2]
BOUNTY = PROJECT / "Classes" / "Data" / "Bounty.hpp"
HPBAR = PROJECT / "Classes" / "HPBar.cpp"


def compute_bounty(streak, coin):
    if streak < 3 and coin < 1500:
        return 0
    return min(600, 50 * streak + coin // 10)


class BountyTest(unittest.TestCase):
    def test_formula_mirror(self):
        self.assertEqual(compute_bounty(2, 1000), 0)
        self.assertEqual(compute_bounty(3, 0), 150)
        self.assertEqual(compute_bounty(0, 1500), 150)
        self.assertEqual(compute_bounty(10, 5000), 600)

    def test_constants(self):
        src = BOUNTY.read_text()
        for name, value in [("kBountyMinStreak", 3), ("kBountyMinCoin", 1500), ("kBountyPerStreak", 50),
                            ("kBountyCoinDivisor", 10), ("kBountyCap", 600)]:
            self.assertRegex(src, rf"{name}\s*=\s*{value}u?;", name)
        self.assertIn("inline uint32_t computeBounty(uint32_t streak, uint32_t coin)", src)

    def test_hpbar_awards_only_in_hero_slayer_branch(self):
        src = HPBAR.read_text()
        self.assertEqual(src.count("computeBounty("), 1)
        branch = src.index("else if (_delegate->isPlayerOrCom())")
        call = src.index("computeBounty(")
        self.assertGreater(call, src.index("if (currentSlayer->isNotFlog())", branch))
        window = src[branch:call]
        self.assertIn("!_delegate->isGuardian()", window)
        self.assertIn("isNotGuardian()", window)
        # the victim's streak resets after the bounty block (once paid), not before it
        self.assertGreater(src.index("_delegate->setStreak(0);", call), src.index("if (bountyKill)", call))

    def test_streak_copied_on_deathmatch_swap(self):
        rd = (PROJECT / "Classes" / "GameMode" / "Impl" / "RandomDeathmatch.hpp").read_text()
        self.assertIn("newChar->setStreak(c->getStreak());", rd)

    def test_hpbar_ally_loop_skips_guardians_and_report_carries_bounty(self):
        src = HPBAR.read_text()
        self.assertIn("!ally->isPlayerOrCom() || !ally->isNotGuardian()", src)
        self.assertRegex(src, r"setReport\(currentSlayer->getName\(\), _delegate->getName\(\),\s*currentSlayer->getKillNum\(\), bounty\)")
        self.assertIn("notifyOnlineKillReport(currentSlayer, _delegate, bounty)", src)

    def test_hud_shows_bounty_label_and_cache_keeps_it(self):
        hud = (PROJECT / "Classes" / "HudLayer.cpp").read_text()
        hdr = (PROJECT / "Classes" / "HudLayer.h").read_text()
        self.assertIn("uint32_t bounty = 0;", hdr)
        self.assertIn("uint32_t killNum, uint32_t bounty = 0)", hdr)
        self.assertIn('"BOUNTY +{}"', hud)
        self.assertIn("attachBountyLabel(banner, data.bounty)", hud)
        self.assertIn("playSingleKillSound(dead)", hud)

    def test_client_never_pays_bounty(self):
        gl = (PROJECT / "Classes" / "GameLayer.cpp").read_text()
        self.assertIn("ev.bounty = bounty;", gl)
        i = gl.index("kind == online::BattleEventKind::KillReport")
        block = gl[i:i + 600]
        self.assertIn("ev.bounty", block)
        self.assertNotIn("addCoin", block)  # coin arrives via UnitSnap (hs.coin)


if __name__ == "__main__":
    unittest.main()
