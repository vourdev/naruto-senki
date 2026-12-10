import re
import unittest
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[2]
CLASSES = PROJECT / "Classes"
CHAR_BASE_H = CLASSES / "CharacterBase.h"
CHAR_BASE_CPP = CLASSES / "CharacterBase.cpp"
FLOG_HPP = CLASSES / "Core" / "Warrior" / "Flog.hpp"
GENERIC_SHINOBI_HPP = CLASSES / "Core" / "Shinobi" / "GenericShinobi.hpp"
MODE_1V1_HPP = CLASSES / "GameMode" / "Impl" / "1v1.hpp"


def extract_block(src: str, signature_pattern: str) -> str:
    """Return the braced body starting at the first '{' after signature_pattern."""
    m = re.search(signature_pattern, src)
    if not m:
        raise AssertionError(f"Signature not found: {signature_pattern}")
    brace_start = src.find("{", m.end())
    if brace_start == -1:
        raise AssertionError(f"Opening brace not found for: {signature_pattern}")
    depth = 0
    for idx in range(brace_start, len(src)):
        ch = src[idx]
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                return src[m.start() : idx + 1]
    raise AssertionError(f"Unclosed brace for: {signature_pattern}")


class ModeArenaAndAiTests(unittest.TestCase):
    def test_character_base_single_screen_x_clamping_includes_flogs(self):
        src = CHAR_BASE_CPP.read_text()

        wall_fn = extract_block(src, r"static inline void getUnitWallX\([^)]*\)")
        self.assertIn("GameLayer::isSingleScreenMode()", wall_fn)
        self.assertNotIn("GameMode::Training", wall_fn)

        update_fn = extract_block(src, r"void CharacterBase::update\(float dt\)")
        self.assertIn("GameLayer::isSingleScreenMode()", update_fn)
        self.assertIn("isFlog()", update_fn)
        self.assertIn("GameLayer::getArenaBoundsX", update_fn)

        set_pos_fn = extract_block(src, r"void CharacterBase::setPosition\(const Vec2 &pos\)")
        self.assertIn("GameLayer::isSingleScreenMode()", set_pos_fn)
        self.assertIn("isFlog()", set_pos_fn)
        self.assertIn("GameLayer::getArenaBoundsX", set_pos_fn)

        gear12_fn = extract_block(src, r"void CharacterBase::useGear\(GearType type\)")
        gear12_section = gear12_fn[gear12_fn.find("GearType::Gear12") :]
        self.assertIn("GameLayer::isSingleScreenMode()", gear12_section)
        self.assertNotIn("s_GameMode == GameMode::Training", gear12_section)

        set_move_fn = extract_block(src, r"void CharacterBase::setMove\(int moveLength\)")
        self.assertIn("GameLayer::isSingleScreenMode()", set_move_fn)
        self.assertNotIn("GameMode::Training", set_move_fn)

    def test_step_on_and_step_back_use_single_screen_bounds(self):
        src = CHAR_BASE_CPP.read_text()

        step_on_fn = extract_block(src, r"void CharacterBase::stepOn\(\)")
        self.assertIn("GameLayer::isSingleScreenMode()", step_on_fn)
        self.assertNotIn("isTrainingMode()", step_on_fn)

        for sig in (r"bool CharacterBase::stepBack\(\)", r"bool CharacterBase::stepBack2\(\)"):
            fn = extract_block(src, sig)
            self.assertNotIn("isTrainingMode()", fn)
            uses_inline_single_screen = (
                "GameLayer::isSingleScreenMode()" in fn and "GameLayer::getArenaBoundsX" in fn
            )
            uses_shared_helper = "getRetreatBoundsX(" in fn
            self.assertTrue(
                uses_inline_single_screen or uses_shared_helper,
                f"{sig} must compute retreat bounds via GameLayer::isSingleScreenMode()",
            )

        if "getRetreatBoundsX(" in src:
            helper_fn = extract_block(src, r"static inline void getRetreatBoundsX\([^)]*\)")
            self.assertIn("GameLayer::isSingleScreenMode()", helper_fn)
            self.assertIn("GameLayer::getArenaBoundsX", helper_fn)

    def test_character_base_retreat_and_base_checks_disabled_in_single_screen(self):
        src = CHAR_BASE_H.read_text()

        for sig in (
            r"bool isInBaseXRange\([^)]*\)",
            r"bool aiShouldBackOff\(\)",
            r"bool needBackToTowerToRestoreHP\([^)]*\)",
            r"bool needBackToDefendTower\([^)]*\)",
        ):
            fn = extract_block(src, sig)
            self.assertIn("GameLayer::isSingleScreenMode()", fn)
            self.assertNotIn("isTrainingMode()", fn)

    def test_musou_flog_tracks_invincible_player_while_accept_attack_stays_protected(self):
        cpp = CHAR_BASE_CPP.read_text()
        find_enemy_fn = extract_block(cpp, r"CharacterBase::findEnemyBy\([^)]*\)")
        self.assertIn("GameMode::Musou", find_enemy_fn)
        self.assertIn("isFlog()", find_enemy_fn)

        accept_fn = extract_block(cpp, r"void CharacterBase::acceptAttack\(Ref \*object\)")
        self.assertIn("(!_isInvincible || isCannotMiss)", accept_fn)
        self.assertIn("_isVisable", accept_fn)

        flog_src = FLOG_HPP.read_text()
        set_ai_fn = extract_block(flog_src, r"void setAI\(float dt\)")
        self.assertIn("GameLayer::isSingleScreenMode()", set_ai_fn)
        self.assertIn("notFindHero(GameLayer::isSingleScreenMode() ? 1200 : 64)", set_ai_fn)
        # Retaining _mainTarget in Musou must not drop on _isInvincible / !_isVisable.
        self.assertIn("keepTarget", set_ai_fn)
        # No-target fallback in single-screen mode must return before blind Vec2(-1, 0) walk.
        no_target_idx = set_ai_fn.find("// no target then step on")
        self.assertGreater(no_target_idx, 0)
        pre_lane_walk = set_ai_fn[:no_target_idx]
        self.assertIn("kTrainingArenaCenterX", pre_lane_walk)
        self.assertIn("return;", pre_lane_walk[pre_lane_walk.find("kTrainingArenaCenterX") :])

    def test_generic_shinobi_and_find_enemy2_cover_full_single_screen_arena(self):
        shinobi_src = GENERIC_SHINOBI_HPP.read_text()
        sight_fn = extract_block(shinobi_src, r"virtual float aiSightRange\(\)")
        self.assertIn("GameLayer::isSingleScreenMode()", sight_fn)
        self.assertNotIn("isTrainingMode()", sight_fn)
        self.assertIn("640.0f", sight_fn)

        cpp = CHAR_BASE_CPP.read_text()
        find_enemy2_fn = extract_block(cpp, r"CharacterBase::findEnemy2By\([^)]*\)")
        self.assertIn("GameLayer::isSingleScreenMode()", find_enemy2_fn)
        self.assertIn("640.0f", find_enemy2_fn)

    def test_mode_1v1_spawns_player_and_com_facing_at_center(self):
        src = MODE_1V1_HPP.read_text()
        self.assertIn("kPlayerSpawnX = 1460.0f", src)
        self.assertIn("kComSpawnX = 1610.0f", src)
        init_fn = extract_block(src, r"void onCharacterInit\(CharacterBase \*c\) override")
        self.assertIn("c->setPosition(Vec2(kPlayerSpawnX, kSpawnY))", init_fn)
        self.assertIn("c->setPosition(Vec2(kComSpawnX, kSpawnY))", init_fn)
        self.assertIn("c->_isFlipped = true", init_fn)


if __name__ == "__main__":
    unittest.main()
