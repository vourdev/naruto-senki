--
-- Online Battle entry screen: ornate NSWOS player nameplate + illustrated CREATE ROOM / JOIN ROOM cards.
-- Reached from the main menu (Classes/StartMenu.cpp -> enterOnlineMenu).
--
require 'online.OnlineUi'
require 'online.JoinLayer'
require 'online.RoomLayer'

OnlineMenu = class('OnlineMenu', function() return display.newLayer() end)

local u = nswos.u

function OnlineMenu:ctor(message)
    OnlineUi.chrome(self, 'ONLINE BATTLE', function() online_backToStartMenu() end)

    -- Top player nameplate (clean clearance above mode cards)
    local nameCaption = OnlineUi.label('YOUR NAME', nswos.TYPE.caption, nswos.COLORS.gold)
    nameCaption:setPosition(display.cx, u(264))
    self:addChild(nameCaption, 5)

    local nameField
    nameField = OnlineUi.addEditBox(self, 5, display.cx, u(240), 132, 'Player', 12, function(text)
        online.setPlayerName(text)
        nameField.setText(online.playerName())
    end)
    nameField.setText(online.playerName())

    -- Side-by-side tall NSWOS illustrated cards (matching GameModeLayer card style)
    local createCard = OnlineUi.makeCard('online/card_create', 'CREATE ROOM', 0.31, function()
        if online.host(online.playerName()) then
            director.replaceSceneWithFade(OnlineUi.newScene(RoomLayer.new()), 0.4)
        else
            self:showMessage('Could not open a room. Check Wi-Fi or hotspot.')
        end
    end)
    local joinCard = OnlineUi.makeCard('online/card_join', 'JOIN ROOM', 0.31, function()
        director.replaceSceneWithFade(OnlineUi.newScene(JoinLayer.new()), 0.4)
    end)
    local cardsMenu = ui.newMenu({createCard, joinCard})
    cardsMenu:alignItemsHorizontallyWithPadding(u(40))
    cardsMenu:setPosition(display.cx, u(122))
    self:addChild(cardsMenu, 5)

    -- Subtle NSWOS footer tip bar
    local tipBg = OnlineUi.panel('record/tip_bg', u(340), u(20))
    tipBg:setPosition(display.cx, u(22))
    self:addChild(tipBg, 4)
    local hint = OnlineUi.label('All phones on the same Wi-Fi or hotspot', nswos.TYPE.caption, nswos.COLORS.muted)
    hint:setPosition(display.cx, u(22))
    self:addChild(hint, 5)

    self._message = OnlineUi.label('', nswos.TYPE.body, ccc3(255, 150, 120))
    self._message:setPosition(display.cx, u(40))
    self:addChild(self._message, 6)
    if message then self:showMessage(message) end
end

function OnlineMenu:showMessage(text)
    nswos.playUiSfx('error')
    self._message:setString(text)
end

-- main menu -> Online Battle (called from C++ StartMenu)
function enterOnlineMenu(message)
    online.leave()
    director.replaceSceneWithBrush(OnlineUi.newScene(OnlineMenu.new(message)), 1.0)
end

-- any online screen back to the Online Battle menu, optionally with a message
function online_backToOnlineMenu(message)
    online.leave()
    director.replaceSceneWithFade(OnlineUi.newScene(OnlineMenu.new(message)), 0.4)
end

function online_backToStartMenu()
    online.leave()
    local menuScene = CCScene:create()
    local menuLayer = StartMenu:create()
    hook.registerInitHandlerOnly(menuLayer)
    menuScene:addChild(menuLayer)
    director.replaceSceneWithFade(menuScene, 1)
end
