"""Local-only skill visuals (Dec 2026): full-screen ougi backdrops are drawn only on the
screen of the player who owns them; other players' screens keep the Mon alive (hitboxes and
timing unchanged) but invisible and without moving towers."""
import re
import unittest
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[2]
CLASSES = PROJECT / "Classes"
CHAR_H = CLASSES / "CharacterBase.h"
CHAR_CPP = CLASSES / "CharacterBase.cpp"
BACKDROP = CLASSES / "Core" / "Mon" / "ScreenBackdrop.hpp"


def function_body(src: str, signature_regex: str) -> str:
    m = re.search(signature_regex, src)
    assert m, signature_regex
    start = src.index("{", m.end() - 1) if src[m.end() - 1] == "{" else src.index("{", m.end())
    depth = 0
    for i in range(start, len(src)):
        if src[i] == "{":
            depth += 1
        elif src[i] == "}":
            depth -= 1
            if depth == 0:
                return src[start:i + 1]
    raise AssertionError("unbalanced braces")


class LocalBackdropTests(unittest.TestCase):
    def test_controlling_hero_walks_clone_and_summon(self):
        header = CHAR_H.read_text(encoding="utf-8")
        self.assertIn("CharacterBase *getControllingHero();", header)
        self.assertIn("bool isOwnedByLocalPlayer();", header)
        body = function_body(CHAR_CPP.read_text(encoding="utf-8"),
                             r"CharacterBase::getControllingHero\(\)")
        self.assertIn("getPersistentOwner()", body)
        self.assertIn("isClone()", body)
        self.assertIn("isSummon()", body)
        self.assertIn("isKugutsu()", body)
        own = function_body(CHAR_CPP.read_text(encoding="utf-8"),
                            r"CharacterBase::isOwnedByLocalPlayer\(\)")
        self.assertIn("currentPlayer", own)
        self.assertIn("getControllingHero()", own)

    def test_backdrop_hidden_for_other_players(self):
        body = function_body(BACKDROP.read_text(encoding="utf-8"),
                             r"void onSpawn\(CharacterBase \*caster\) override")
        self.assertIn("isOwnedByLocalPlayer()", body)
        self.assertIn("setVisible(false)", body)

    def test_hidden_backdrop_does_not_move_towers(self):
        src = BACKDROP.read_text(encoding="utf-8")
        body = function_body(src, r"void onSpawn\(CharacterBase \*caster\) override")
        # counting and moving towers happen only inside the local, non-foreground branch
        self.assertRegex(
            body,
            r"if\s*\(\s*local\s*&&\s*!isForeground\(\)\s*\)\s*\{[^}]*s_active\+\+[^}]*_counted\s*=\s*true")
        self.assertEqual(src.count("_counted = true"), 1)
        self.assertEqual(body.count("s_active++"), 1)
        self.assertEqual(body.count("setTowersBehind(true)"), 1)
        # the hidden (not-local) branch must neither count nor move towers
        hide = body.index("setVisible(false)")
        hide_branch = body[hide:body.index("}", hide)]
        self.assertNotIn("_counted", hide_branch)
        self.assertNotIn("setTowersBehind", hide_branch)
        self.assertNotIn("s_active", hide_branch)
        # onExit only undoes what onSpawn counted
        on_exit = function_body(src, r"void onExit\(\) override")
        self.assertRegex(on_exit, r"if\s*\(\s*_counted\s*\)")
        # hitboxes/timing stay: attack, addChild and the follow schedule are unconditional
        for token in ("addMonEntry(this)", "attack(NAttack)", "addChild(this", "schedule(schedule_selector"):
            self.assertIn(token, body)


TOBIRAMA_XML = PROJECT / "Resources" / "Unit" / "Ninja" / "TobiramaRoninSamurai" / "TobiramaRoninSamurai.xml"
BULLET_PROVIDER = CLASSES / "Core" / "Projectile" / "BulletProvider.hpp"


class TobiramaStanceWalkTests(unittest.TestCase):
    """User E2E (Dec 2026): no water trail while the skill01 stance is active, and the stance walk
    (skill11) must move as fast as the normal Walk (same setMove 5 per frame)."""

    def _action(self, name):
        src = TOBIRAMA_XML.read_text(encoding="utf-8")
        start = src.index(f'<action name="{name}">')
        return src[start:src.index("</action>", start)]

    def test_stance_walk_has_no_trail_and_walk_speed(self):
        walk = self._action("Walk")
        stance = self._action("skill11")
        self.assertNotIn("setBullet", stance)
        self.assertEqual(stance.count('<e type="setMove">5</e>'), walk.count('<e type="setMove">5</e>'))
        self.assertEqual(stance.count("<f>"), walk.count("<f>"))

    def test_trail_projectile_removed(self):
        self.assertFalse((PROJECT / "Resources" / "Unit" / "Projectile" / "TobiramaRoninSamuraishui.xml").exists())
        self.assertFalse((CLASSES / "Core" / "Projectile" / "GroundTrail.hpp").exists())
        self.assertNotIn("GroundTrail", BULLET_PROVIDER.read_text(encoding="utf-8"))


EYE_HPP = CLASSES / "Core" / "Mon" / "AmenotejikaraEye.hpp"
MON_PROVIDER = CLASSES / "Core" / "Mon" / "MonProvider.hpp"
EYE_XML = PROJECT / "Resources" / "Unit" / "Mon" / "SasukeRinneganRinneEye.xml"


def read_eye() -> str:
    assert EYE_HPP.exists(), "AmenotejikaraEye.hpp missing"
    return EYE_HPP.read_text(encoding="utf-8")


class AmenotejikaraTests(unittest.TestCase):
    def test_rinne_eye_uses_amenotejikara_behaviour(self):
        xml = EYE_XML.read_text(encoding="utf-8")
        self.assertIn('<p type="behaviour">AmenotejikaraEye</p>', xml)
        provider = MON_PROVIDER.read_text(encoding="utf-8")
        self.assertIn("AmenotejikaraEye::create()", provider)
        self.assertIn('#include "AmenotejikaraEye.hpp"', provider)

    def test_inversion_only_for_local_player(self):
        src = read_eye()
        self.assertIn("class AmenotejikaraEye : public CustomSpawnMonster", src)
        self.assertLess(src.index("isOwnedByLocalPlayer()"), src.index("GL_ONE_MINUS_DST_COLOR"))
        body = function_body(src, r"void onSpawn\(CharacterBase \*caster\) override")
        # the unconditional Effect-path spawn is kept
        for token in ("addMonEntry(this)", "attack(NAttack)", "addChild(this"):
            self.assertIn(token, body)

    def test_eye_retains_and_restores_target(self):
        src = read_eye()
        self.assertIn("retain()", src)
        self.assertGreaterEqual(src.count("setShaderProgram("), 2)
        self.assertIn("release()", src)
        on_exit = function_body(src, r"void endInversion\(float\)")
        self.assertIn("setShaderProgram(", on_exit)
        self.assertIn("reorderChild(", on_exit)
        self.assertIn("getParent()", on_exit)
        self.assertIn("release()", on_exit)
        self.assertIn("CCRemoveSelf::create()", on_exit)  # deferred, see test_overlay_removal_is_deferred_in_on_exit

    def test_overlay_is_game_layer_child_not_hud(self):
        src = read_eye()
        self.assertRegex(src, r"getGameLayer\(\)->addChild\(\s*_overlay")
        self.assertNotIn("_hudLayer", src)
        self.assertNotIn("HudLayer", src)

    def test_target_z_reasserted_and_eye_above_overlay(self):
        src = read_eye()
        follow = function_body(src, r"void follow\(float\)")
        self.assertRegex(follow, r"getZOrder\(\)\s*!=\s*kInvertOrder\s*\+\s*1")
        self.assertRegex(follow, r"reorderChild\(\s*_target\s*,\s*kInvertOrder\s*\+\s*1")
        spawn = function_body(src, r"void onSpawn\(CharacterBase \*caster\) override")
        self.assertRegex(spawn, r"reorderChild\(\s*this\s*,\s*kInvertOrder\s*\+\s*2")
        # the eye is raised only in the local branch (after the local early-return)
        self.assertLess(spawn.index("isOwnedByLocalPlayer()"), spawn.index("kInvertOrder + 2"))
        on_exit = function_body(src, r"void endInversion\(float\)")
        self.assertIn("-(int)_target->getPositionY()", on_exit)
        self.assertNotIn("_savedZ", src)
        self.assertIn("target != caster", src)
        self.assertRegex(src, r"kInvertOrder\s*=\s*150")

    def test_safety_net_dealloc_before_local_return(self):
        src = read_eye()
        spawn = function_body(src, r"void onSpawn\(CharacterBase \*caster\) override")
        self.assertRegex(spawn, r"DelayTime::create\(\s*3\.0f\s*\)")
        self.assertIn("dealloc();", spawn)
        self.assertLess(spawn.index("DelayTime::create"), spawn.index("isOwnedByLocalPlayer()"))

    def test_silhouette_output_is_premultiplied(self):
        self.assertIn("vec3(v) * c.a", read_eye())

    def test_overlay_removal_is_deferred_in_on_exit(self):
        src = read_eye()
        on_exit = function_body(src, r"void endInversion\(float\)")
        self.assertNotIn("_overlay->removeFromParent", on_exit)
        self.assertIn("_overlay->setVisible(false)", on_exit)
        self.assertRegex(on_exit, r"_overlay->getParent\(\)->isRunning\(\)")
        self.assertIn("CCRemoveSelf::create()", on_exit)
        self.assertLess(on_exit.index("isRunning()"), on_exit.index("CCRemoveSelf"))


class AmenotejikaraDurationTests(unittest.TestCase):
    """User E2E (Dec 2026): the inversion is a bit shorter than the eye (~0.9 s)."""

    def test_inversion_ends_on_timer_and_on_exit(self):
        src = read_eye()
        self.assertRegex(src, r"kInversionSeconds\s*=\s*0\.65f")
        body = function_body(src, r"void onSpawn\(CharacterBase \*caster\) override")
        self.assertIn("scheduleOnce(schedule_selector(AmenotejikaraEye::endInversion), kInversionSeconds)", body)
        on_exit = function_body(src, r"void onExit\(\) override")
        self.assertIn("endInversion(0)", on_exit)


class SelectSwipeSilentTests(unittest.TestCase):
    """User E2E (Dec 2026): sliding the character list turns the page without any sound."""

    def test_swipe_plays_no_sound(self):
        src = (PROJECT / "lua" / "ui" / "SelectLayer.lua").read_text(encoding="utf-8")
        start = src.index("function SelectLayer:onSwipeTouch")
        body = src[start:src.index("\nend\n", start)]
        self.assertNotIn("playUiSfx", body)
        self.assertNotIn("playSound", body)


if __name__ == "__main__":
    unittest.main()
