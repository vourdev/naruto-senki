--
-- GameScene: studio splash -> NSWOS-style title (blood moon, Rinnegan ring, drifting clouds,
-- falling leaves, logo bounce, pulsing START) -> loading spinner -> main menu.
-- Layout and timings follow NSWOS Ninja Legends lua/ui/GameScene.lua and LoadingLayer.lua.
--
local u = nswos.u

-- centre of the logo art on screen (NSWOS logo canvas centre + offset of its art)
local LOGO_X = 28.4
local LOGO_Y = 191.6
local LOGO_SCALE = 0.40
local CHEAT_TAPS = 7

function GameScene:init()
    log('Initial GameScene...')

    self.cheats = 0
    self.pushMenu = nil
    self.logo = nil
    self.startBtn = nil
    self.introLayer = nil
    self.pushed = false

    if not save.getBool('isHavingSave') then
        save.bool('isHavingSave', true)
        save.bool('isBGM', true)
        save.bool('isVoice', true)
        save.bool('hasExtOptionsV1', true)
        save.bool('isAntiAlias', true)
        save.bool('isEnemyGuardian', true)
        save.bool('isTeamGuardian', false)
        save.integer('fpsCap', 60)
        save.flush()
    elseif not save.getBool('hasExtOptionsV1') then
        save.bool('hasExtOptionsV1', true)
        save.bool('isAntiAlias', true)
        save.bool('isEnemyGuardian', true)
        save.bool('isTeamGuardian', false)
        save.integer('fpsCap', 60)
        save.flush()
    end

    self.introLayer = display.newLayer()

    -- studio splash (user art when present, else the old zakume.png)
    local studio
    if NswosAssets.ratio['title/studio'] then
        studio = nswos.sprite('title/studio', 320 / 939 / nswos.K, display.cx, display.cy)
    else
        studio = display.newSprite('zakume.png', display.cx, display.cy)
    end
    studio:setOpacity(0)
    studio:runAction(transition.sequence({
        CCFadeIn:create(2.0), CCDelayTime:create(1.5), CCFadeOut:create(1.5),
        CCCallFunc:create(handler(self, GameScene.onLogo))
    }))

    self.introLayer:addChild(studio)
    self:addChild(self.introLayer)

    _G.platform = GameScene:getPlatform()
    log('platform: ' .. _G.platform)
end

function GameScene:onLogo()
    if self._introLogoShown then return end
    self._introLogoShown = true
    local layer = self.introLayer
    local cx, top = display.cx, display.height

    if not save or not save.isVoice or save.isVoice() then
        audio.playSound(ns.menu.MENU_INTRO)
    end

    -- blood moon backdrop (not interactive: only taps on the logo count as cheat taps)
    layer:addChild(nswos.sprite('title/logo_bg1', 0.40, cx - u(8), u(180)))

    local function drift(key, scale, x, distance)
        local cloud = nswos.sprite(key, scale, cx + u(x), u(180))
        layer:addChild(cloud)
        local move = CCMoveBy:create(4, CCPoint(u(distance), 0))
        cloud:runAction(CCRepeatForever:create(transition.sequence({move, move:reverse()})))
    end
    drift('title/cloud_l', 0.40, -48, 50)
    drift('title/cloud_r', 0.39, 18, -50)

    local mugen = nswos.sprite('title/mugen', 0.23, cx + u(7), u(237))
    mugen:setOpacity(0)
    mugen:runAction(CCFadeIn:create(1.0))
    mugen:runAction(CCRepeatForever:create(CCRotateBy:create(1, 32)))
    layer:addChild(mugen)

    layer:addChild(nswos.sprite('title/logo_bg2', 0.40, cx - u(8), u(180)))

    local cy = display.cy
    nswos.leaf(layer, 'menu/leaf_1', 0.30, cx - u(500), cy + u(120), 0, 2, 920)
    nswos.leaf(layer, 'menu/leaf_2', 0.26, cx - u(500), cy + u(35), 0.8, 2, 950)
    nswos.leaf(layer, 'menu/leaf_1', 0.30, cx - u(500), cy - u(70), 1.2, 2, 950)
    nswos.leaf(layer, 'menu/leaf_3', 0.22, cx - u(680), cy - u(160), 0, 2.5, 1200)
    nswos.leaf(layer, 'menu/leaf_2', 0.14, cx - u(680), cy - u(160), 0.6, 2.5, 1200)
    nswos.leaf(layer, 'menu/leaf_6', 0.26, cx - u(500), cy + u(152), 0.8, 2.5, 920)

    local fog = nswos.sprite('menu/white_fog', 1.1, cx - u(1667), cy)
    fog:setOpacity(30)
    fog:runAction(CCMoveBy:create(25, CCPoint(u(3260), 0)))
    fog:runAction(CCFadeOut:create(2.3))
    layer:addChild(fog)

    local flash = CCLayerColor:create(ccc4(255, 255, 255, 255))
    flash:runAction(CCFadeOut:create(1.0))
    layer:addChild(flash)

    self:onFinish()
end

function GameScene:onLogoClick()
    if self.pushed then return end
    self.cheats = self.cheats + 1

    if self.cheats == CHEAT_TAPS then
        audio.stopAllSounds()
        audio.playSound(ns.menu.LOGO_CLICK)
        -- cheat mode on: the logo turns blood red
        if self.logo then self.logo:setColor(ccc3(255, 90, 90)) end
    elseif self.cheats > CHEAT_TAPS then
        audio.stopAllSounds()
        audio.playSound(ns.menu.LOGO_CLICK)
    end
end

function GameScene:onFinish()
    if self.pushMenu then return end
    local layer = self.introLayer
    local cx, cy = display.cx, display.cy

    if not save or not save.isBGM or save.isBGM() then
        audio.playMusic(ns.music.LOGO_MUSIC or ns.music.INTRO_MUSIC, true)
    end

    self:performWithDelay(function()
        -- the logo is the cheat button (7 taps), as on the old BlackSoul title
        local logo = nswos.imageItem('title/logo', 0.86, handler(self, GameScene.onLogoClick), 'title/logo')
        logo:setOpacity(0)
        logo:runAction(CCFadeIn:create(0.8))
        local s = function(v) return nswos.scale('title/logo', v) end
        logo:runAction(transition.sequence({
            CCScaleTo:create(0.3, s(LOGO_SCALE)), CCScaleTo:create(0.1, s(0.43)),
            CCScaleTo:create(0.1, s(LOGO_SCALE))
        }))
        if self.cheats >= CHEAT_TAPS then logo:setColor(ccc3(255, 90, 90)) end
        self.logoMenu = ui.newMenu({logo})
        self.logoMenu:setPosition(cx + u(LOGO_X), u(LOGO_Y))
        layer:addChild(self.logoMenu)
        self.logo = logo
    end, 0.5)

    self:performWithDelay(function()
        local start = nswos.imageItem('title/start', 0.8, handler(self, GameScene.onPush), 'title/start')
        start:setOpacity(0)
        start:runAction(CCFadeIn:create(1.5))
        local s = function(v) return nswos.scale('title/start', v) end
        start:runAction(CCRepeatForever:create(transition.sequence({
            CCScaleTo:create(1.0, s(0.86)), CCScaleTo:create(1.0, s(0.8))
        })))
        self.pushMenu = ui.newMenu({start})
        self.pushMenu:setPosition(cx, cy - u(122))
        layer:addChild(self.pushMenu)
        self.startBtn = start
    end, 1.5)
end

function GameScene:onPush()
    if self.pushed then return end
    self.pushed = true

    tools.initSqliteDB()

    audio.stopAllSounds()
    audio.stopMusic(true)
    nswos.playUiSfx('confirm')

    local layer = self.introLayer
    local cx, cy = display.cx, display.cy

    self:performWithDelay(function()
        -- logo and START blur out while the loading screen fades in
        if self.logo then
            local blur = nswos.sprite('title/logo_blur', LOGO_SCALE, cx + u(LOGO_X), u(LOGO_Y))
            if self.cheats >= CHEAT_TAPS then blur:setColor(ccc3(255, 90, 90)) end
            self.logoMenu:removeFromParent()
            self.logoMenu = nil
            self.logo = blur
            layer:addChild(blur)
            blur:runAction(CCFadeOut:create(1.0))
            blur:runAction(CCScaleTo:create(0.8, nswos.scale('title/logo_blur', 0.56)))
        end
        if self.pushMenu then
            self.pushMenu:removeFromParent()
            self.pushMenu = nil
            local startBlur = nswos.sprite('title/start_blur', 0.8, cx, cy - u(122))
            layer:addChild(startBlur)
            startBlur:runAction(CCFadeOut:create(1.0))
            startBlur:runAction(CCScaleTo:create(0.8, nswos.scale('title/start_blur', 0.96)))
        end

        local loadingScene = CCScene:create()
        local loading = NswosLoadingLayer.new(self.cheats)
        loadingScene:addChild(loading)
        director.replaceSceneWithFade(loadingScene, 2.2)
    end, 0.2)
end

--
-- NSWOS loading screen between the title and the main menu (Tomoe spinner)
--
NswosLoadingLayer = class('NswosLoadingLayer', function() return display.newLayer() end)

function NswosLoadingLayer:ctor(cheats)
    local x, y = display.width - u(42), u(36)
    self:addChild(nswos.sprite('menu/loading_1', 0.13, x, y))

    local ring = nswos.sprite('menu/loading_2', 0.13, x, y)
    ring:runAction(CCRepeatForever:create(CCRotateBy:create(2.0, 196)))
    self:addChild(ring)

    local tomoe = nswos.sprite('menu/loading_3', 0.11, x, y)
    tomoe:runAction(CCRepeatForever:create(CCRotateBy:create(2.0, -196)))
    self:addChild(tomoe)

    self:performWithDelay(function()
        local menuScene = CCScene:create()
        local menuLayer = StartMenu:create()
        menuLayer:setCheats(cheats)
        menuScene:addChild(menuLayer)
        -- for auto call c++ layer StartMenu::init after lua called
        hook.registerInitHandlerOnly(menuLayer)
        director.replaceSceneWithFade(menuScene, 1.0)
    end, 6.5)
end
