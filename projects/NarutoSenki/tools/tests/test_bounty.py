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
        self.assertIn("setStreak(0)", src[call:call + 2500])

    def test_streak_copied_on_deathmatch_swap(self):
        rd = (PROJECT / "Classes" / "GameMode" / "Impl" / "RandomDeathmatch.hpp").read_text()
        self.assertIn("newChar->setStreak(c->getStreak());", rd)


if __name__ == "__main__":
    unittest.main()
