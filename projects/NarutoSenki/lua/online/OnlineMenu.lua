--
-- Online Battle entry screen: mode selection between WI-FI BATTLE (active LAN multiplayer)
-- and CLASSIC (Coming Soon). Reached from the main menu (Classes/StartMenu.cpp -> enterOnlineMenu).
--
require 'online.OnlineUi'
require 'online.OnlineWifiLayer'

OnlineMenu = class('OnlineMenu', function() return display.newLayer() end)

local u = nswos.u

function OnlineMenu:ctor(message)
    -- Match offline Mode Select (GameModeLayer): mode/bg + fog, leaf back button top-left,
    -- clean tall illustrated cards centered with zero top header plaque or cluttered footer bars.
    self:addChild(nswos.cover('mode/bg'), -5)
    nswos.addFogs(self, -4, -3)

    self._leaving = false
    local back = ui.newMenu({nswos.imageItem('menu/back_btn', 0.12, function()
        if self._leaving then return end
        self._leaving = true
        self:enableKeypad(false)
        nswos.playUiSfx('cancel')
        online_backToStartMenu()
    end)})
    back:setPosition(u(24), display.height - u(18))
    self:addChild(back, 10)

    -- Same on-screen card height as the offline Mode Select (GameModeLayer.cpp: 194 * k points,
    -- k fits 4 cards); nswos.scale multiplies by K, so divide it back out.
    local k = math.min(1, (display.width - 80) / (3 * 143.6 + 194 * 328 / 496))
    local cardH = 194 * k
    local cardScale = cardH / (496 * nswos.K)
    local cardPad = u(46)
    local halfOffset = (328 * nswos.scale('online/card_wifi', cardScale) + cardPad) * 0.5
    local cardY = display.cy - 2

    OnlineUi.addCardGlow(self, 4, display.cx - halfOffset, cardY, cardScale)

    local wifiCard = OnlineUi.makeCard('online/card_wifi', nil, cardScale, function()
        if self._leaving then return end
        self._leaving = true
        self:enableKeypad(false)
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

    self._toastBg = OnlineUi.darkPanel(u(320), u(24), 232)
    self._toastBg:setPosition(display.cx, u(28))
    self._toastBg:setVisible(false)
    self:addChild(self._toastBg, 8)
    self._hint = OnlineUi.label('', nswos.TYPE.caption, nswos.COLORS.text)
    self._hint:setPosition(display.cx, u(28))
    self._hint:setVisible(false)
    self:addChild(self._hint, 9)

    if message and message ~= '' then self:showMessage(message) end

    self:onKeypad(function(event)
        local key = (type(event) == 'table' and (event.key or event.name)) or event
        if key == 'back' or key == 'backClicked' then
            if self._leaving then return end
            self._leaving = true
            self:enableKeypad(false)
            nswos.playUiSfx('cancel')
            online_backToStartMenu()
        end
    end)
    self:enableKeypad(true)
end

function OnlineMenu:showMessage(text)
    nswos.playUiSfx('error')
    self._toastBg:setVisible(true)
    self._toastBg:stopAllActions()
    self._toastBg:setOpacity(232)
    self._hint:setVisible(true)
    self._hint:setOpacity(255)
    self._hint:setColor(ccc3(246, 242, 232))
    self._hint:setString(text)
    self._hint:stopAllActions()
    self._toastBg:runAction(transition.sequence({
        CCDelayTime:create(2.2),
        CCFadeOut:create(0.35),
        CCHide:create(),
    }))
    self._hint:runAction(transition.sequence({
        CCDelayTime:create(2.2),
        CCFadeOut:create(0.35),
        CCHide:create(),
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

-- back from RoomLayer / OnlineSelectLayer -> Wi-Fi Battle lobby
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
