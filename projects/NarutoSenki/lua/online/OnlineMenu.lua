--
-- Online Battle entry screen: mode selection between WI-FI BATTLE (active LAN multiplayer)
-- and CLASSIC (Coming Soon). Reached from the main menu (Classes/StartMenu.cpp -> enterOnlineMenu).
--
require 'online.OnlineUi'
require 'online.OnlineWifiLayer'

OnlineMenu = class('OnlineMenu', function() return display.newLayer() end)

local u = nswos.u

function OnlineMenu:ctor(message)
    OnlineUi.chrome(self, 'ONLINE BATTLE', function() online_backToStartMenu() end)

    -- Mode subtitle bar under ornate gold divider
    local subBar = OnlineUi.panel('record/tip_bg', u(260), u(18))
    subBar:setOpacity(205)
    subBar:setPosition(display.cx, display.height - u(58))
    self:addChild(subBar, 4)
    local subLbl = OnlineUi.label('SELECT ONLINE GAME MODE', nswos.TYPE.caption, nswos.COLORS.gold)
    subLbl:setPosition(display.cx, display.height - u(58))
    self:addChild(subLbl, 5)

    -- Mode cards side by side: WIFI BATTLE (left, highlighted) vs CLASSIC (right, Coming Soon)
    local cardScale = 0.36
    local cardPad = u(46)
    local halfOffset = (328 * nswos.scale('online/card_wifi', cardScale) + cardPad) * 0.5
    local cardY = u(156)

    OnlineUi.addCardGlow(self, 4, display.cx - halfOffset, cardY, cardScale)

    local wifiCard = OnlineUi.makeCard('online/card_wifi', nil, cardScale, function()
        nswos.playUiSfx('confirm')
        director.replaceSceneWithFade(OnlineUi.newScene(OnlineWifiLayer.new()), 0.35)
    end, { sfx = false })

    local classicCard = OnlineUi.makeCard('online/card_classic', nil, cardScale, function()
        self:showMessage('Classic Online mode is coming soon! Play Wi-Fi Battle for LAN PvP.')
    end, { disabled = true, badge = 'COMING SOON', sfx = false })

    local cardsMenu = ui.newMenu({wifiCard, classicCard})
    cardsMenu:alignItemsHorizontallyWithPadding(cardPad)
    cardsMenu:setPosition(display.cx, cardY)
    self:addChild(cardsMenu, 5)

    -- Clean descriptive caption pills beneath both mode cards
    local captions = {
        {x = display.cx - halfOffset, text = 'LAN / Hotspot PvP  (2v2 - 4v4)', col = nswos.COLORS.text},
        {x = display.cx + halfOffset, text = 'Global Matchmaking  -  Coming Soon', col = nswos.COLORS.muted},
    }
    for _, c in ipairs(captions) do
        local bg = OnlineUi.panel('record/tip_bg', u(168), u(17))
        bg:setOpacity(200)
        bg:setPosition(c.x, u(56))
        self:addChild(bg, 4)
        local lbl = OnlineUi.label(c.text, nswos.TYPE.caption * 0.88, c.col)
        lbl:setPosition(c.x, u(56))
        self:addChild(lbl, 5)
    end

    -- Feedback / Coming Soon notice bar at bottom
    local tipBg = OnlineUi.panel('record/tip_bg', u(380), u(20))
    tipBg:setPosition(display.cx, u(22))
    self:addChild(tipBg, 4)
    self._hint = OnlineUi.label('Choose Wi-Fi Battle to host or join a local room', nswos.TYPE.caption, nswos.COLORS.muted)
    self._hint:setPosition(display.cx, u(22))
    self:addChild(self._hint, 5)

    if message and message ~= '' then self:showMessage(message) end
end

function OnlineMenu:showMessage(text)
    nswos.playUiSfx('error')
    self._hint:setColor(ccc3(255, 195, 115))
    self._hint:setString(text)
    self._hint:stopAllActions()
    self._hint:runAction(transition.sequence({
        CCScaleTo:create(0.08, nswos.textScale(nswos.FONT, nswos.TYPE.caption) * 1.07),
        CCScaleTo:create(0.10, nswos.textScale(nswos.FONT, nswos.TYPE.caption)),
    }))
end

-- main menu -> Online Battle (called from C++ StartMenu; if returning from a match with a reason,
-- route back to the Wi-Fi hub so the player can see the notice and re-host or re-join immediately)
function enterOnlineMenu(message)
    online.leave()
    if message and message ~= '' then
        director.replaceSceneWithFade(OnlineUi.newScene(OnlineWifiLayer.new(message)), 0.4)
        return
    end
    director.replaceSceneWithBrush(OnlineUi.newScene(OnlineMenu.new()), 1.0)
end

-- back from RoomLayer / JoinLayer / OnlineSelectLayer -> Wi-Fi Battle hub
function online_backToOnlineMenu(message)
    online.leave()
    director.replaceSceneWithFade(OnlineUi.newScene(OnlineWifiLayer.new(message)), 0.4)
end

-- back from OnlineWifiLayer -> Online Battle mode selector
function online_backToModeMenu(message)
    online.leave()
    director.replaceSceneWithFade(OnlineUi.newScene(OnlineMenu.new(message)), 0.35)
end

function online_backToStartMenu()
    online.leave()
    local menuScene = CCScene:create()
    local menuLayer = StartMenu:create()
    hook.registerInitHandlerOnly(menuLayer)
    menuScene:addChild(menuLayer)
    director.replaceSceneWithFade(menuScene, 1)
end
