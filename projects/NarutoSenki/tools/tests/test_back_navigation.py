import shutil
import subprocess
import unittest
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[2]
ROOT = PROJECT.parents[1]
CLASSES = PROJECT / "Classes"
LUA = PROJECT / "lua"
TOLUA_PKG = ROOT / "tools" / "tolua++" / "game" / "NarutoSenki.pkg"
LUA_COCOS = ROOT / "scripting" / "lua" / "cocos2dx_support" / "LuaCocos2d.cpp"


class BackNavigationTest(unittest.TestCase):
    def test_select_layer_routes_back_to_mode_select(self):
        ui_flow = (CLASSES / "Constants" / "UiFlowKeys.hpp").read_text()
        self.assertIn('kBackToModeSelect = "backToModeSelect"', ui_flow)

        select_h = (CLASSES / "SelectLayer.h").read_text()
        self.assertIn("void backToModeSelect();", select_h)

        select_cpp = (CLASSES / "SelectLayer.cpp").read_text()
        self.assertIn("void SelectLayer::backToModeSelect()", select_cpp)
        self.assertIn("UiFlowKeys::kBackToModeSelect", select_cpp)
        kb_idx = select_cpp.find("void SelectLayer::keyBackClicked()")
        self.assertNotEqual(kb_idx, -1)
        kb_body = select_cpp[kb_idx : kb_idx + 200]
        self.assertIn("backToModeSelect()", kb_body)
        self.assertNotIn("kBackToStartMenu", kb_body)

        pkg = TOLUA_PKG.read_text()
        self.assertIn("GameModeLayer", pkg)
        lua_cocos = LUA_COCOS.read_text()
        self.assertIn("tolua_Cocos2d_GameModeLayer_create00", lua_cocos)
        self.assertIn('tolua_cclass(tolua_S,"GameModeLayer","GameModeLayer","CCLayer",NULL);', lua_cocos)

        nswos_select = (LUA / "ui" / "NswosSelect.lua").read_text()
        self.assertIn("backToModeSelect", nswos_select)
        self.assertNotIn("backToStartMenu", nswos_select)

        select_lua = (LUA / "ui" / "SelectLayer.lua").read_text()
        self.assertIn("function backToModeSelect()", select_lua)
        self.assertIn("GameModeLayer:create()", select_lua)

    def test_offline_stage_select_has_back_and_on_cancel(self):
        select_lua = (LUA / "ui" / "SelectLayer.lua").read_text()
        idx = select_lua.find("function SelectLayer:showMapSelect()")
        self.assertNotEqual(idx, -1)
        body = select_lua[idx : idx + 1600]
        self.assertIn("self.is1v1Mode and self._playerSelect and not self._com1Select and self._comPreviewHero", body)
        self.assertIn("showBack = true", body)
        self.assertIn("onCancel =", body)
        self.assertIn("self:setKeypadEnabled(true)", body)

    def test_cpp_interactive_layers_enable_keypad_and_handle_back(self):
        cases = [
            (
                CLASSES / "StartMenu.h",
                CLASSES / "StartMenu.cpp",
                ["setKeypadEnabled(true)", "setKeypadEnabled(false)", "void StartMenu::keyBackClicked()",
                 "closeOptions()", "nswos::createConfirmDialog", "onExitCallBack()"],
            ),
            (
                CLASSES / "UI" / "GameModeLayer.h",
                CLASSES / "UI" / "GameModeLayer.cpp",
                ["setKeypadEnabled(true)", "setKeypadEnabled(false)", "void GameModeLayer::keyBackClicked()",
                 "backToMenu(nullptr)"],
            ),
            (
                CLASSES / "GameLayer.h",
                CLASSES / "GameLayer.cpp",
                ["setKeypadEnabled(true)", "setKeypadEnabled(false)", "void GameLayer::keyBackClicked()",
                 "closeScoreboardModal()", "onPause()"],
            ),
            (
                CLASSES / "PauseLayer.h",
                CLASSES / "PauseLayer.cpp",
                ["setKeypadEnabled(true)", "setKeypadEnabled(false)", "void PauseLayer::keyBackClicked()",
                 "onCancel(nullptr)", "onHudCancel(nullptr)", "onResume(nullptr)"],
            ),
            (
                CLASSES / "GearLayer.h",
                CLASSES / "GearLayer.cpp",
                ["setKeypadEnabled(true)", "setKeypadEnabled(false)", "void GearLayer::keyBackClicked()",
                 "onResume(nullptr)"],
            ),
            (
                CLASSES / "GameOver.h",
                CLASSES / "GameOver.cpp",
                ["setKeypadEnabled(true)", "setKeypadEnabled(false)", "void GameOver::keyBackClicked()",
                 "onCancel(nullptr)", "onBackToMenu(nullptr)"],
            ),
        ]
        for hdr_path, cpp_path, snippets in cases:
            hdr = hdr_path.read_text()
            cpp = cpp_path.read_text()
            self.assertIn("keyBackClicked", hdr, f"{hdr_path.name} missing keyBackClicked declaration")
            for snip in snippets:
                self.assertIn(snip, cpp, f"{cpp_path.name} missing {snip!r}")

        opts_hpp = (CLASSES / "UI" / "NswosOptions.hpp").read_text()
        self.assertIn("keyBackClicked", opts_hpp)
        self.assertIn("setKeypadEnabled(true)", opts_hpp)

    def test_lua_interactive_layers_enable_on_keypad(self):
        lua_targets = [
            (LUA / "ui" / "SkillLayer.lua", ["onKeypad(", "enableKeypad(true)", "self:onCancel()"]),
            (LUA / "online" / "OnlineMenu.lua", ["onKeypad(", "enableKeypad(true)", "online_backToStartMenu()"]),
            (LUA / "online" / "OnlineWifiLayer.lua", ["onKeypad(", "enableKeypad(true)", "online_backToModeMenu()"]),
            (LUA / "online" / "RoomLayer.lua", ["onKeypad(", "enableKeypad(true)", "_mapSelectLayer", "online_backToOnlineMenu()"]),
            (LUA / "online" / "OnlineSelectLayer.lua", ["onKeypad(", "enableKeypad(true)", "online_backToOnlineMenu("]),
        ]
        for path, snippets in lua_targets:
            src = path.read_text()
            for snip in snippets:
                self.assertIn(snip, src, f"{path.name} missing {snip!r}")

        layer_ex = (LUA / "framework" / "cocos2dx" / "LayerEx.lua").read_text()
        self.assertIn("_nativeRegisterScriptKeypadHandler", layer_ex)
        shortcodes = (LUA / "framework" / "shortcodes.lua").read_text()
        self.assertIn("_nativeRegisterScriptKeypadHandler", shortcodes)

    def test_lua_back_navigation_runtime(self):
        lua_bin = shutil.which("lua")
        if not lua_bin:
            self.skipTest("lua interpreter not installed")

        harness = f"""
local calls = {{}}
local function logCall(name, arg)
    calls[#calls + 1] = {{ name = name, arg = arg }}
end

USE_DEPRECATED_EVENT_ARGUMENTS = false
PRINT_DEPRECATED = function() end
cc = {{
    PACKAGE_NAME = 'framework',
    KEYPAD_EVENT = 6,
    NODE_TOUCH_EVENT = 2,
    ACCELERATE_EVENT = 5,
    Node = {{}},
    Sprite = {{}},
}}
local nativeKeypadFn = nil
local BaseLayer = {{}}
function BaseLayer:registerScriptKeypadHandler(fn)
    nativeKeypadFn = fn
end
function BaseLayer:registerScriptHandler()
    error('CCNode:registerScriptHandler only accepts 1 LUA_FUNCTION arg')
end
cc.Layer = BaseLayer

assert(loadfile({str(LUA / "framework" / "cocos2dx" / "LayerEx.lua")!r}))()
assert(loadfile({str(LUA / "framework" / "shortcodes.lua")!r}))()

-- Verify Layer:onKeypad routes via native C++ keypad binding and translates backClicked -> back
do
    local fired = nil
    local testLayer = setmetatable({{
        setKeypadEnabled = function(self, v) self._kp = v end,
    }}, {{ __index = BaseLayer }})
    testLayer:onKeypad(function(ev)
        local key = (type(ev) == 'table' and (ev.key or ev.name)) or ev
        fired = key
    end)
    testLayer:enableKeypad(true)
    assert(testLayer._kp == true, 'enableKeypad(true) must call setKeypadEnabled(true)')
    assert(nativeKeypadFn ~= nil, 'onKeypad must bind nativeRegisterScriptKeypadHandler')
    nativeKeypadFn('backClicked')
    assert(fired == 'back', 'backClicked must translate to back, got ' .. tostring(fired))
end

local function mkNode()
    local node = {{ _children = {{}}, _kp = false, _touch = true, _vis = true }}
    function node:addChild(c) table.insert(self._children, c) end
    function node:removeFromParent() self._removed = true end
    function node:removeFromParentAndCleanup() self._removed = true end
    function node:setPosition() end
    function node:setAnchorPoint() end
    function node:setScale(s) self._scale = s end
    function node:getScale() return self._scale or 1 end
    function node:setScaleX(s) self._sx = s end
    function node:getScaleX() return self._sx or 1 end
    function node:setScaleY(s) self._sy = s end
    function node:getScaleY() return self._sy or 1 end
    function node:setOpacity() end
    function node:setColor() end
    function node:setString() end
    function node:setEnabled() end
    function node:setVisible(v) self._vis = v end
    function node:setTouchEnabled(v) self._touch = v end
    function node:setKeypadEnabled(v) self._kp = v end
    function node:ignoreAnchorPointForPosition() end
    function node:setContentSize() end
    function node:getPositionX() return 0 end
    function node:getPositionY() return 0 end
    function node:removeAllChildrenWithCleanup() end
    function node:runAction() end
    function node:stopAllActions() end
    function node:getContentSize() return {{ width = 100, height = 40 }} end
    function node:scheduleUpdateWithPriorityLua() end
    function node:unscheduleUpdate() end
    function node:setNodeEventEnabled() end
    function node:registerScriptHandler() end
    function node:addWidget() end
    function node:registerScriptTapHandler() end
    return node
end

local function makeLayerObj(cls)
    local layer = mkNode()
    layer.onKeypad = BaseLayer.onKeypad
    layer.enableKeypad = BaseLayer.enableKeypad
    layer._nativeRegisterScriptKeypadHandler = BaseLayer._nativeRegisterScriptKeypadHandler
    function layer:registerScriptKeypadHandler(fn)
        self._keypadCb = fn
    end
    -- Override onKeypad slightly only if _nativeRegisterScriptKeypadHandler uses global nativeKeypadFn:
    -- capture per-layer callback cleanly via BaseLayer._nativeRegisterScriptKeypadHandler
    return setmetatable(layer, {{ __index = cls }})
end

local function attachKeypadCapture(layer)
    layer._nativeRegisterScriptKeypadHandler = function(selfObj, fn)
        selfObj._triggerNativeKeypad = fn
    end
end

-- Stub globals needed by SelectLayer, SkillLayer, and online Lua files
log = function() end
tolua = {{ isnull = function(x) return x == nil end }}
display = {{
    width = 570, height = 320, cx = 285, cy = 160,
    newLayer = function() return mkNode() end,
    newSprite = function() return mkNode() end,
    newNode = function() return mkNode() end,
    newSpriteFrame = function() return {{}} end,
    newScale9Sprite = function() return mkNode() end,
}}
CCPoint = function(x, y) return {{ x = x, y = y }} end
CCSize = function(w, h) return {{ width = w, height = h }} end
CCScene = {{ create = function() return mkNode() end }}
CCLayer = {{ create = function() return mkNode() end }}
CCLayerColor = {{ create = function() return mkNode() end }}
CCNode = {{ create = function() return mkNode() end }}
CCClippingNode = {{ create = function() local n = mkNode(); function n:setStencil() end; return n end }}
TouchGroup = {{ create = function() return mkNode() end }}
CCEditBox = {{ create = function()
    local e = mkNode()
    function e:registerScriptEditBoxHandler() end
    function e:setPlaceHolder() end
    function e:setMaxLength() end
    function e:setFontSize() end
    function e:setPlaceholderFontSize() end
    function e:setFontColor() end
    function e:setPlaceholderFontColor() end
    function e:setInputMode() end
    function e:setInputFlag() end
    function e:setReturnType() end
    function e:getText() return '' end
    function e:setText() end
    return e
end }}
CCLabelBMFont = {{ create = function() return mkNode() end }}
CCMenuItemSprite = {{ create = function() local n = mkNode(); function n:registerScriptTapHandler() end; function n:setEnabled() end; return n end }}
CCRect = function(x, y, w, h) return {{ origin = {{ x = x, y = y }}, size = {{ width = w, height = h }} }} end
UI_TEX_TYPE_LOCAL = 0
kEditBoxInputModeSingleLine = 0
kEditBoxInputFlagSensitive = 0
kKeyboardReturnTypeDone = 0
kKeyboardReturnTypeSearch = 0
TOUCH_EVENT_ENDED = 2
CCDelayTime = {{ create = function() return {{}} end }}
CCFadeOut = {{ create = function() return {{ reverse = function() return {{}} end }} end }}
CCFadeTo = {{ create = function() return {{}} end }}
CCHide = {{ create = function() return {{}} end }}
CCRepeatForever = {{ create = function(x) return x end }}
transition = {{ sequence = function(t) return t end }}
ccc3 = function(r, g, b) return {{ r = r, g = g, b = b }} end
ccc4 = function(r, g, b, a) return {{ r = r, g = g, b = b, a = a }} end
toint = function(v) return math.floor(v) end
handler = function(obj, fn) return function(...) return fn(obj, ...) end end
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
audio = {{
    stopAllSounds = function() logCall('stopAllSounds') end,
    stopMusic = function() logCall('stopMusic') end,
}}
SelectButton = {{
    Char_None = 'None',
    Char_None2 = 'None2',
    Type = {{ Menu = 0 }},
    clearIntroVoice = function() logCall('clearIntroVoice') end,
}}
nswos = {{
    u = function(v) return v end,
    K = 1,
    FONT = 'Fonts/nswos_1.fnt',
    TYPE = {{ heading = 13.5, body = 11, caption = 9, button = 12 }},
    COLORS = {{ text = ccc3(255,255,255), muted = ccc3(180,180,180), gold = ccc3(240,200,80), warmGold = ccc3(240,200,80) }},
    playUiSfx = function(s) logCall('sfx', s) end,
    path = function(p) return p end,
    sprite = function() return mkNode() end,
    cover = function() return mkNode() end,
    addFogs = function() end,
    imageItem = function(_, _, cb)
        local n = mkNode()
        n._cb = cb
        return n
    end,
    makeButton = function(opts)
        local n = mkNode()
        n._cb = opts and opts.listener
        function n:setEnabled() end
        return n
    end,
    overrideFrames = function() end,
    textScale = function() return 1 end,
    scale = function() return 1 end,
}}
ui = {{
    newMenu = function(items)
        local m = mkNode()
        m._items = items
        function m:alignItemsHorizontallyWithPadding() end
        return m
    end,
}}
director = {{
    replaceSceneWithFade = function(sc) logCall('replaceSceneWithFade', sc) end,
    replaceSceneWithBrush = function(sc) logCall('replaceSceneWithBrush', sc) end,
    popScene = function() logCall('popScene') end,
}}
GameModeLayer = {{
    create = function()
        logCall('GameModeLayer.create')
        return mkNode()
    end,
}}
StartMenu = {{
    create = function()
        logCall('StartMenu.create')
        return mkNode()
    end,
}}
hook = {{ registerInitHandlerOnly = function() end }}
tools = {{
    addSprites = function() end,
    registerCustomHeroUISprites = function() end,
    readWinNumFromSQL = function() return 0 end,
    readCoinFromSQL = function() return 0 end,
    readRecordTimeFromSQL = function() return '' end,
}}
HeroDisplayConfig = {{ resolve = function(h) return h, h end }}
NswosAssets = {{ ratio = {{}} }}
NswosSelect = {{
    COLS = 8, ROWS = 3, CURSOR_SCALE = 0.3, SEL_SCALE = 0.275,
    cell = function() return 40, 46 end,
    colX = function(c) return 100 + c * 46 end,
    sideCenters = function() return 80, 490 end,
    createButton = function(name) local n = mkNode(); function n:addTouchEventListener() end; return n end,
    setSlotHero = function() end,
    setComLabel = function() end,
}}
local lastStageOpts = nil
NswosStageSelect = {{
    MAP_NAMES = {{ [0] = 'RANDOM', [1] = 'LEAF' }},
    formatName = function() return 'Leaf' end,
    create = function(opts)
        lastStageOpts = opts
        local m = mkNode()
        m.isConfirming = function() return false end
        return m
    end,
}}
ns = {{ CharactersLayout = {{ 'Naruto', 'Sasuke' }} }}
online = {{
    leave = function() logCall('online.leave') end,
    playerName = function() return 'P1' end,
    lobby = function() return {{ rev = 1, mode = 6, map = 1, myId = 1, isHost = true, code = 'ABCD', slots = {{ {{ id = 1, name = 'P1', isHost = true, connected = true }} }} }} end,
    selectState = function() return {{ rev = 1, remaining = 30, allReady = false, myId = 1, isHost = true, teamSize = 2, map = 1, slots = {{ {{ slot = 0, playerId = 1, group = 0, name = 'P1', hero = 'Naruto', ready = false, isCom = false, isMine = true }} }} }} end,
    poll = function() return {{}} end,
    active = function() return true end,
    hasGoBattle = function() return false end,
    localIp = function() return '127.0.0.1' end,
    exitMessage = function() return nil end,
}}
function require(mod)
    if mod == 'online.OnlineUi' then
        assert(loadfile({str(LUA / "online" / "OnlineUi.lua")!r}))()
    elseif mod == 'online.OnlineWifiLayer' then
        assert(loadfile({str(LUA / "online" / "OnlineWifiLayer.lua")!r}))()
    elseif mod == 'online.RoomLayer' then
        assert(loadfile({str(LUA / "online" / "RoomLayer.lua")!r}))()
    elseif mod == 'online.OnlineSelectLayer' then
        assert(loadfile({str(LUA / "online" / "OnlineSelectLayer.lua")!r}))()
    end
end

-- 1) Test SelectLayer:showMapSelect & backToModeSelect
SelectLayer = {{}}
SelectLayer.__index = SelectLayer
assert(loadfile({str(LUA / "ui" / "SelectLayer.lua")!r}))()
do
    calls = {{}}
    local sl = mkNode()
    setmetatable(sl, {{ __index = SelectLayer }})
    sl.is1v1Mode = true
    sl._playerSelect = 'Naruto'
    sl._comPreviewHero = 'Sasuke'
    sl._kp = true
    function sl:setSelectHero() end
    function sl:setCom1Select(v) self._com1Set = v end
    function sl:setSelectMap() end
    function sl:onGameStart() end
    _G.currentSelectLayer = sl

    sl:showMapSelect()
    assert(sl._com1Select == 'Sasuke' and sl._com1Set == 'Sasuke', '1v1 previewed COM must still promote')
    assert(lastStageOpts.showBack == true, 'SelectLayer stage select must pass showBack = true')
    assert(type(lastStageOpts.onCancel) == 'function', 'SelectLayer stage select must pass onCancel')

    -- Hardware Back closes only _mapSelectLayer and restores keypad without creating GameModeLayer
    backToModeSelect()
    assert(sl._mapSelectLayer == nil, 'backToModeSelect must close _mapSelectLayer first')
    assert(sl._kp == true, 'backToModeSelect must restore keypad after closing _mapSelectLayer')
    for _, c in ipairs(calls) do
        assert(c.name ~= 'GameModeLayer.create', 'Must NOT leave SelectLayer when _mapSelectLayer was open')
    end

    -- UI onCancel in stage select also closes _mapSelectLayer and restores keypad
    sl._kp = false
    sl:showMapSelect()
    lastStageOpts.onCancel(sl._mapSelectLayer)
    assert(sl._mapSelectLayer == nil, 'onCancel must clear _mapSelectLayer')
    assert(sl._kp == true, 'onCancel must restore keypad')

    -- Hardware Back when _mapSelectLayer is nil routes to GameModeLayer
    backToModeSelect()
    local sawMode = false
    for _, c in ipairs(calls) do
        if c.name == 'GameModeLayer.create' then sawMode = true end
    end
    assert(sawMode, 'backToModeSelect without modal must transition to GameModeLayer')
end

-- 2) Test SkillLayer onKeypad
assert(loadfile({str(LUA / "ui" / "SkillLayer.lua")!r}))()
do
    calls = {{}}
    local sk = mkNode()
    attachKeypadCapture(sk)
    sk.onKeypad = BaseLayer.onKeypad
    sk.enableKeypad = BaseLayer.enableKeypad
    setmetatable(sk, {{ __index = SkillLayer }})
    sk:init()
    assert(sk._kp == true and sk._triggerNativeKeypad ~= nil, 'SkillLayer must enable onKeypad')
    sk._triggerNativeKeypad('backClicked')
    local popped = false
    for _, c in ipairs(calls) do if c.name == 'popScene' then popped = true end end
    assert(popped, 'SkillLayer Back must call popScene')
end

-- 3) Test OnlineMenu, OnlineWifiLayer, RoomLayer, OnlineSelectLayer onKeypad
display.newLayer = function()
    local n = mkNode()
    attachKeypadCapture(n)
    n.onKeypad = BaseLayer.onKeypad
    n.enableKeypad = BaseLayer.enableKeypad
    return n
end
assert(loadfile({str(LUA / "online" / "OnlineMenu.lua")!r}))()

do
    calls = {{}}
    local om = OnlineMenu.new()
    assert(om._kp == true and om._triggerNativeKeypad ~= nil)
    om._triggerNativeKeypad('backClicked')
    local wentStart = false
    for _, c in ipairs(calls) do if c.name == 'StartMenu.create' then wentStart = true end end
    assert(wentStart, 'OnlineMenu Back must return to StartMenu')
end

do
    local ow = OnlineWifiLayer.new()
    assert(ow._kp == true and ow._triggerNativeKeypad ~= nil)
    -- With hotspot QR panel open, Back closes only the QR panel
    ow._qrPanel = mkNode()
    local origBackMode = online_backToModeMenu
    local backModeCalls = 0
    online_backToModeMenu = function() backModeCalls = backModeCalls + 1 end
    ow._triggerNativeKeypad('backClicked')
    assert(ow._qrPanel == nil, 'OnlineWifiLayer Back must close _qrPanel first')
    assert(backModeCalls == 0, 'OnlineWifiLayer Back must not exit screen when _qrPanel was open')
    ow._triggerNativeKeypad('backClicked')
    assert(backModeCalls == 1, 'OnlineWifiLayer Back must return to OnlineMenu when no modal')
    online_backToModeMenu = origBackMode
end

do
    local rm = RoomLayer.new()
    assert(rm._kp == true and rm._triggerNativeKeypad ~= nil)
    local origBackOnline = online_backToOnlineMenu
    local backOnlineCalls = 0
    online_backToOnlineMenu = function() backOnlineCalls = backOnlineCalls + 1 end
    rm:openStagePicker()
    assert(rm._mapSelectLayer ~= nil)
    rm._triggerNativeKeypad('backClicked')
    assert(rm._mapSelectLayer == nil, 'RoomLayer Back must close _mapSelectLayer first')
    assert(backOnlineCalls == 0, 'RoomLayer Back must not leave room when _mapSelectLayer was open')
    rm._triggerNativeKeypad('backClicked')
    assert(backOnlineCalls == 1, 'RoomLayer Back must leave room to OnlineWifiLayer')
    online_backToOnlineMenu = origBackOnline
end

do
    local osel = OnlineSelectLayer.new()
    assert(osel._kp == true and osel._triggerNativeKeypad ~= nil)
    local origBackOnline = online_backToOnlineMenu
    local backMsg = nil
    online_backToOnlineMenu = function(m) backMsg = m end
    osel._triggerNativeKeypad('backClicked')
    assert(backMsg == 'You left the match setup.', 'OnlineSelectLayer Back must leave to OnlineWifiLayer')
    online_backToOnlineMenu = origBackOnline
end
"""
        proc = subprocess.run([lua_bin, "-e", harness], capture_output=True, text=True)
        self.assertEqual(proc.returncode, 0, f"Lua test failed:\nSTDOUT:\n{proc.stdout}\nSTDERR:\n{proc.stderr}")


if __name__ == "__main__":
    unittest.main()
