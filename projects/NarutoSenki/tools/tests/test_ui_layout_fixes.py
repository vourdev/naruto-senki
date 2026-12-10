import re
import shutil
import subprocess
import unittest
from pathlib import Path

import numpy as np
from PIL import Image

PROJECT = Path(__file__).resolve().parents[2]
HUD = PROJECT / "Classes" / "HudLayer.cpp"
PANEL = PROJECT / "Resources" / "UI" / "NSWOS" / "hud" / "panel.png"
SELECT = PROJECT / "lua" / "ui" / "SelectLayer.lua"
SELECT_BTN = PROJECT / "lua" / "ui" / "SelectButton.lua"
SELECT_H = PROJECT / "Classes" / "SelectLayer.h"
GAME_MODE_H = PROJECT / "Classes" / "GameMode" / "IGameModeHandler.hpp"


class UiLayoutFixesTest(unittest.TestCase):
    def test_panel_troughs_are_hollow(self):
        a = np.array(Image.open(PANEL).convert("RGBA"))
        # HP trough (y=82..95, x=275..718) and EXP trough (y=116..129, x=242..606) must be transparent.
        for y, x in ((88, 280), (88, 500), (84, 710), (122, 250), (122, 400), (118, 600)):
            self.assertEqual(a[y, x, 3], 0, f"panel.png trough pixel ({x},{y}) is still opaque")
        # Gold frame rows above/below and right edge shadow beyond troughs must stay opaque.
        for y, x in ((79, 500), (97, 500), (88, 728), (113, 400), (131, 400), (122, 622)):
            self.assertGreater(a[y, x, 3], 0, f"panel.png frame pixel ({x},{y}) was hollowed by mistake")

    def test_frame_draws_over_the_bars(self):
        src = HUD.read_text()
        self.assertIn("addChild(status_bar, 32);", src)
        self.assertIn("troughBack(274, 719, 88.5f, 15);", src)
        self.assertIn("troughBack(242, 607, 122.5f, 15);", src)
        self.assertIn("addChild(back, 29);", src)

    def test_scoreboard_stat_titles_have_their_own_line(self):
        src = HUD.read_text()
        self.assertIn("t->setPosition(Vec2(x, contentTop - 11.0f));", src)
        self.assertIn("const float rowsTop = contentTop - 22.0f;", src)

    def test_start_button_is_raised(self):
        src = SELECT.read_text()
        self.assertIn("startMenu:setPosition(width - u(76), u(50))", src)

    def test_musou_skull_splatter_badge_present(self):
        musou_skull = PROJECT / "Resources" / "UI" / "NSWOS" / "hud" / "musou_skull.png"
        self.assertTrue(musou_skull.exists(), "missing Resources/UI/NSWOS/hud/musou_skull.png")
        with Image.open(musou_skull) as im:
            w, h = im.size
        self.assertGreaterEqual(w, 100)
        self.assertGreaterEqual(h, 80)
        src = HUD.read_text()
        self.assertIn('nswos::path("hud/musou_skull")', src)

    def test_musou_hud_splatter_and_hide_coin_minimap(self):
        musou_skull = PROJECT / "Resources" / "UI" / "NSWOS" / "hud" / "musou_skull.png"
        self.assertTrue(musou_skull.exists(), "missing musou_skull.png")
        with Image.open(musou_skull) as im:
            rgba = np.array(im.convert("RGBA"))
            bbox = im.getbbox()
        self.assertIsNotNone(bbox)
        bbox_left, bbox_top, bbox_right, bbox_bottom = bbox
        h, w = rgba.shape[:2]
        self.assertLessEqual(bbox_left, 15, f"musou_skull.png has large left blank margin: {bbox_left}")
        self.assertLessEqual(bbox_top, 10, f"musou_skull.png has large top blank margin: {bbox_top}")
        self.assertGreaterEqual(bbox_right, w - 5, "musou_skull.png should sit flush against right edge")

        # Upper-right quadrant should be substantially filled by the ink splatter + crimson swirl + white skull
        upper_right = rgba[: h // 2, w // 2 :]
        ur_opaque_ratio = float((upper_right[:, :, 3] > 128).mean())
        self.assertGreaterEqual(ur_opaque_ratio, 0.45, f"upper-right splatter too sparse: {ur_opaque_ratio:.2f}")

        # White skull pixels and dark crimson swirl pixels must both be present
        white_mask = (rgba[:, :, 3] > 200) & (rgba[:, :, 0] > 210) & (rgba[:, :, 1] > 210) & (rgba[:, :, 2] > 210)
        self.assertGreaterEqual(int(white_mask.sum()), 250, "missing crisp white skull/crossbones")
        crimson_mask = (rgba[:, :, 3] > 180) & (rgba[:, :, 0] > 45) & (rgba[:, :, 0] < 150) & (rgba[:, :, 1] < 35) & (rgba[:, :, 2] < 35)
        self.assertGreaterEqual(int(crimson_mask.sum()), 200, "missing deep crimson inner swirl")

        src = HUD.read_text()
        # Generous badge sizing (~28% screen height)
        self.assertIn("winHeight * 0.28f", src)
        # Bold red kill label using Fonts::Red
        self.assertIn('_musouKillLabel = CCLabelBMFont::create("0", Fonts::Red)', src)
        # gameClock moved to top-center in Musou
        self.assertIn("gameClock->setAnchorPoint(Vec2(0.5f, 0.5f));", src)
        self.assertIn("gameClock->setPosition(Vec2(winWidth / 2, _killScoreY));", src)

        # coinLabel must be hidden at creation and guarded across layoutShopButton / setCoin / offCoin
        self.assertIn("coinLabel->setVisible(false);", src)
        for fn_name in ("HudLayer::layoutShopButton()", "HudLayer::setCoin(", "HudLayer::offCoin("):
            idx = src.find(fn_name)
            self.assertNotEqual(idx, -1, f"missing {fn_name}")
            body = src[idx : idx + 600]
            self.assertIn("GameMode::Musou", body, f"{fn_name} must guard coinLabel visibility in Musou")
            self.assertIn("coinLabel->setVisible(false)", body, f"{fn_name} must keep coinLabel hidden in Musou")

        # miniLayer must be skipped in GameMode::Musou
        mini_idx = src.find("miniLayer = Layer::create();")
        self.assertNotEqual(mini_idx, -1)
        mini_context = src[max(0, mini_idx - 200) : mini_idx + 120]
        self.assertIn("s_GameMode != GameMode::Musou", mini_context)

        # HPBar resolveKillCredit -> updateMusouKills wiring intact
        hpbar = (PROJECT / "Classes" / "HPBar.cpp").read_text()
        self.assertIn("CharacterBase *currentSlayer = resolveKillCredit(_slayer);", hpbar)
        self.assertIn("updateMusouKills(currentSlayer->_flogNum);", hpbar)

    def test_select_layer_empty_string_normalization(self):
        select_h = SELECT_H.read_text()
        self.assertIn("normalizeSelectArg(const char *var)", select_h)
        self.assertIn("(var && var[0] != '\\0') ? var : nullptr", select_h)
        for setter in (
            "void setSelectHero(const char *var) { _playerSelect = normalizeSelectArg(var); }",
            "void setCom1Select(const char *var) { _com1Select = normalizeSelectArg(var); }",
            "void setCom2Select(const char *var) { _com2Select = normalizeSelectArg(var); }",
            "void setCom3Select(const char *var) { _com3Select = normalizeSelectArg(var); }",
        ):
            self.assertIn(setter, select_h)

        gm_h = GAME_MODE_H.read_text()
        self.assertIn("selectLayer->_playerSelect[0] != '\\0'", gm_h)
        self.assertIn("selectLayer->_com1Select[0] != '\\0'", gm_h)
        self.assertIn("selectLayer->_com2Select[0] != '\\0'", gm_h)
        self.assertIn("selectLayer->_com3Select[0] != '\\0'", gm_h)

    def test_1v1_selection_undo_and_mirror_match_source(self):
        select_lua = SELECT.read_text()
        btn_lua = SELECT_BTN.read_text()

        # Reclaim skipped team bar height in 1v1
        self.assertIn("local row0Y = (self.enableCustomSelect and not self.is1v1Mode) and u(152) or u(188)", select_lua)
        # Track _comPreviewHero separately from self.selectHero
        self.assertIn("self._comPreviewHero = nil", select_lua)
        self.assertIn(
            "if self.is1v1Mode and self._playerSelect and not self._com1Select and self._comPreviewHero then",
            select_lua,
        )
        self.assertIn("self:setCom1Select(self._comPreviewHero)", select_lua)

        # SelectButton allows mirror pick in 1v1 COM phase and guards grey mask / unpick
        self.assertIn("is1v1Mode", btn_lua)
        self.assertIn("if self._greyMask then return end", btn_lua)

    def test_1v1_lua_runtime_flows(self):
        lua_bin = shutil.which("lua")
        if not lua_bin:
            self.skipTest("lua interpreter not installed")

        harness = f"""
local function mkNode()
    local node = {{ _children = {{}}, _opacity = 255 }}
    function node:addChild(c, z) table.insert(self._children, c) end
    function node:removeFromParent() self._removed = true end
    function node:removeFromParentAndCleanup() self._removed = true end
    function node:reorderChild() end
    function node:setPosition() end
    function node:getPositionX() return 0 end
    function node:getPositionY() return 0 end
    function node:runAction() end
    function node:stopAllActions() end
    function node:setOpacity(v) self._opacity = v end
    function node:setColor() end
    function node:setVisible() end
    function node:setAnchorPoint() end
    function node:setFlipX() end
    function node:setScale() end
    function node:setPressedActionEnabled() end
    function node:addTouchEventListener() end
    function node:loadTexture() end
    function node:getParent() return self._parent end
    return node
end

log = function() end
ns = {{ TouchEventType = {{ began = 0, moved = 1, ended = 2, canceled = 3 }} }}
audio = {{ stopAllSounds = function() end, unloadSound = function() end, playSound = function() end }}
save = {{ isVoice = function() return false end, isBGM = function() return false end }}
tools = {{ fileExists = function() return false end }}
CCPoint = function(x, y) return {{ x = x, y = y }} end
CCFadeOut = {{ create = function() return {{ reverse = function() return {{}} end }} end }}
CCRepeatForever = {{ create = function(x) return x end }}
transition = {{ sequence = function(t) return t end }}
ImageView = {{ create = function() return mkNode() end }}
Button = {{ create = function() return mkNode() end }}
NswosSelect = {{
    setSlotHero = function() end,
    setComLabel = function() end,
}}
NswosStageSelect = {{
    create = function(opts) return mkNode() end,
}}
nswos = {{
    u = function(v) return v end,
    playUiSfx = function() end,
    path = function(p) return p end,
}}
function class(name, ctor)
    local cls = {{}}
    cls.__index = cls
    function cls.new(...)
        local self = setmetatable(ctor and ctor() or {{}}, cls)
        if self.ctor then self:ctor(...) end
        return self
    end
    return cls
end

SelectLayer = {{}}
SelectLayer.__index = SelectLayer

assert(loadfile({str(SELECT_BTN)!r}))()
assert(loadfile({str(SELECT)!r}))()

local function makeLayer(mode)
    local layer = setmetatable({{}}, SelectLayer)
    layer.enableCustomSelect = true
    layer.is1v1Mode = (mode == '1v1')
    layer.is2v2Mode = (mode == '2v2')
    layer.is3v3Mode = false
    layer.is4v4Mode = false
    layer._pickStack = {{}}
    layer._comPreviewHero = nil
    layer._playerSelect = nil
    layer._com1Select = nil
    layer._com2Select = nil
    layer._com3Select = nil
    layer._skinSelection = {{}}
    layer._cpp = {{ player = nil, com1 = nil, com2 = nil, com3 = nil }}
    layer.currentPage = 1
    function layer:setSelectHero(v) self._cpp.player = (v ~= '' and v) or nil end
    function layer:setCom1Select(v) self._cpp.com1 = (v ~= '' and v) or nil end
    function layer:setCom2Select(v) self._cpp.com2 = (v ~= '' and v) or nil end
    function layer:setCom3Select(v) self._cpp.com3 = (v ~= '' and v) or nil end
    function layer:setSelectMap() end
    function layer:showPreview(hero, animated) self._previewCalls = (self._previewCalls or 0) + 1; self._lastPreviewAnimated = animated end
    function layer:showComPreview(h) self._shownCom = h end
    function layer:moveCursor() end
    function layer:showPage() end
    function layer:updateSkinButton() end

    local parent = mkNode()
    local function mkBtn(name)
        local b = SelectButton.new()
        b._nswos = true
        b._charName = name
        b._selectLayer = layer
        b._page = 1
        b._parent = parent
        return b
    end
    local naruto = mkBtn('Naruto')
    local sasuke = mkBtn('Sasuke')
    layer.selectButtons = {{ naruto, sasuke }}
    layer.selectHero = 'Naruto'
    return layer, naruto, sasuke
end

-- 1) Previewed COM in 1v1 is promoted on Start without overwriting when no COM previewed
do
    local L, naruto, sasuke = makeLayer('1v1')
    naruto:click()
    assert(L._lastPreviewAnimated == true, '1st tap must animate portrait preview')
    naruto:click()
    assert(L._playerSelect == 'Naruto')
    assert(L._lastPreviewAnimated == false, '2nd tap confirming 1P must NOT replay portrait slide-in')
    assert(L._comPreviewHero == nil, '1P confirm must not set _comPreviewHero')
    sasuke:click()
    assert(L._comPreviewHero == 'Sasuke')
    assert(L._com1Select == nil)
    L:showMapSelect()
    assert(L._com1Select == 'Sasuke', 'Start must confirm previewed COM')
    assert(L._cpp.com1 == 'Sasuke', 'Start must call setCom1Select with previewed COM')
    -- Backing out of stage select and undoing must clear COM1 without stripping 1P
    L._mapSelectLayer = nil
    L:onUndoSelect()
    assert(L._com1Select == nil and L._cpp.com1 == nil, 'Undo must clear COM1')
    assert(L._playerSelect == 'Naruto' and L._cpp.player == 'Naruto', 'Undo COM1 must keep 1P')
    assert(naruto._greyMask ~= nil and naruto._isAviable == false, '1P card must stay locked')
end

-- 2) Pressing Start right after 1P confirm leaves COM random (no previewed COM)
do
    local L, naruto, sasuke = makeLayer('1v1')
    naruto:click(); naruto:click()
    L:showMapSelect()
    assert(L._playerSelect == 'Naruto')
    assert(L._com1Select == nil, 'No COM preview should leave COM1 random/nil')
end

-- 3) 1v1 Mirror Match: tap picked 1P card twice for COM, then Undo COM keeps 1P locked, 2nd Undo unlocks 1P
do
    local L, naruto, sasuke = makeLayer('1v1')
    naruto:click(); naruto:click()
    assert(L._playerSelect == 'Naruto')
    assert(#L._pickStack == 1, '1P confirm must push once onto _pickStack')
    assert(naruto._greyMask ~= nil and naruto._isAviable == false)
    local firstMask = naruto._greyMask

    naruto:click() -- single tap mirror COM preview
    assert(L._comPreviewHero == 'Naruto', '1st mirror tap must preview COM')
    assert(L._com1Select == nil, '1st mirror tap must not immediately lock COM')
    assert(L._shownCom == 'Naruto')
    assert(#L._pickStack == 1, 'mirror COM preview must not modify _pickStack')

    naruto:click() -- 2nd tap confirms mirror COM
    assert(L._com1Select == 'Naruto' and L._cpp.com1 == 'Naruto')
    assert(L._comPreviewHero == nil)
    assert(#L._pickStack == 2, '2nd mirror tap must push COM onto _pickStack')
    assert(naruto._greyMask == firstMask, 'spriteToGrey must be idempotent on mirror pick')

    L:onUndoSelect() -- Undo COM1
    assert(L._com1Select == nil and L._cpp.com1 == nil)
    assert(L._playerSelect == 'Naruto' and L._cpp.player == 'Naruto')
    assert(#L._pickStack == 1, 'Undo COM must pop only COM from _pickStack')
    assert(naruto._greyMask == firstMask and naruto._isAviable == false, 'Undo mirror COM must keep 1P seal')
    assert(L._shownCom == nil)

    L:onUndoSelect() -- Undo 1P
    assert(L._playerSelect == nil and L._cpp.player == nil)
    assert(#L._pickStack == 0, 'Undo 1P must empty _pickStack')
    assert(naruto._greyMask == nil and naruto._isAviable == true, 'Undo 1P must unlock card')
end

-- 4) 2v2 must NOT allow clicking an already-picked 1P card
do
    local L, naruto, sasuke = makeLayer('2v2')
    naruto:click(); naruto:click()
    assert(L._playerSelect == 'Naruto')
    sasuke:click()
    assert(L._comPreviewHero == nil, '2v2 must not set _comPreviewHero on preview')
    naruto:click(); naruto:click()
    assert(L._com1Select == nil, '2v2 must not allow mirror COM pick')
end
"""
        proc = subprocess.run([lua_bin, "-e", harness], capture_output=True, text=True)
        self.assertEqual(proc.returncode, 0, f"Lua test failed:\nSTDOUT:\n{proc.stdout}\nSTDERR:\n{proc.stderr}")

    def test_menma_unmasked_skill05_no_rasengan_and_meteor_bullet(self):
        import xml.etree.ElementTree as ET

        menma_xml = PROJECT / "Resources" / "Unit" / "Ninja" / "MenmaUnmasked" / "MenmaUnmasked.xml"
        root = ET.parse(menma_xml).getroot()
        skill05 = root.find("./action[@name='skill05']")
        self.assertIsNotNone(skill05)
        mons = [e.text.strip() for e in skill05.findall("./frame/e[@type='setMon']") if e.text]
        self.assertNotIn("MenmaUnmaskedMenmaMaS4", mons, "skill05 must not spawn skill04 Rasengan")
        bullets = [e.text.strip() for e in skill05.findall("./frame/e[@type='setBullet']") if e.text]
        self.assertIn("MenmaUnmaskedMenmaEnd5", bullets)

        end5_xml = PROJECT / "Resources" / "Unit" / "Projectile" / "MenmaUnmaskedMenmaEnd5.xml"
        end5_root = ET.parse(end5_xml).getroot()
        nattack = end5_root.find("./action[@name='nAttack']")
        self.assertIsNotNone(nattack)
        frames = [f.text.strip() for f in nattack.findall("./frame/f") if f.text]
        self.assertEqual(frames, [f"MenmaUnmasked_BijuDama_{i:02d}" for i in range(1, 23)])
        moves = list(nattack.findall("./frame/e[@type='setMove']"))
        self.assertEqual(moves, [], "MenmaUnmaskedMenmaEnd5 must not have legacy setMove(-9.5) drift")
        det = nattack.findall("./frame/e[@type='setDetonation']")
        self.assertEqual([e.text.strip() for e in det], ["0"])

        provider_src = (PROJECT / "Classes" / "Core" / "Projectile" / "BulletProvider.hpp").read_text()
        self.assertIn('#include "MenmaMeteorBullet.hpp"', provider_src)
        self.assertIn('"MenmaUnmaskedMenmaEnd5"', provider_src)
        self.assertIn("MenmaMeteorBullet::create()", provider_src)

        meteor_hpp = PROJECT / "Classes" / "Core" / "Projectile" / "MenmaMeteorBullet.hpp"
        self.assertTrue(meteor_hpp.exists(), "missing MenmaMeteorBullet.hpp")
        meteor_src = meteor_hpp.read_text()
        self.assertIn("class MenmaMeteorBullet : public Bullet", meteor_src)
        self.assertIn("void onSpawn(CharacterBase *caster) override", meteor_src)
        self.assertNotIn("getContentSize().height / 2", meteor_src)
        self.assertNotIn("setMove(", meteor_src)
        self.assertIn("setAnchorPoint(Vec2(0.5f, 0))", meteor_src)
        dur_match = re.search(r"DelayTime::create\(\s*([\d.]+)f?\s*\)", meteor_src)
        if not dur_match:
            dur_match = re.search(r"kDuration\s*=\s*([\d.]+)f?", meteor_src)
        self.assertIsNotNone(dur_match, "MenmaMeteorBullet must schedule a post-22-frame cleanup delay")
        self.assertGreaterEqual(float(dur_match.group(1)), 2.25)


if __name__ == "__main__":
    unittest.main()
