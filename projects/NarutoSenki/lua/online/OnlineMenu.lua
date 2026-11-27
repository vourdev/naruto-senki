--
-- Online Battle entry screen: player name, CREATE ROOM, JOIN ROOM.
-- Reached from the main menu (Classes/StartMenu.cpp -> enterOnlineMenu).
--
require 'online.OnlineUi'
require 'online.JoinLayer'
require 'online.RoomLayer'

OnlineMenu = class('OnlineMenu', function() return display.newLayer() end)

local u = nswos.u

function OnlineMenu:ctor(message)
    OnlineUi.chrome(self, 'ONLINE BATTLE', function() online_backToStartMenu() end)

    local nameCaption = OnlineUi.label('YOUR NAME', nswos.TYPE.caption, nswos.COLORS.muted)
    nameCaption:setPosition(display.cx, u(236))
    self:addChild(nameCaption, 5)
    local nameField = OnlineUi.editBox(170, 'Your name', 12, function(text, box)
        online.setPlayerName(text)
        box:setText(online.playerName())
    end)
    nameField.box:setText(online.playerName())
    nameField:setPosition(display.cx, u(212))
    self:addChild(nameField, 5)

    local create = OnlineUi.button('CREATE ROOM', 170, function()
        if online.host(online.playerName()) then
            director.replaceSceneWithFade(OnlineUi.newScene(RoomLayer.new()), 0.4)
        else
            self:showMessage('Could not open a room. Check Wi-Fi or hotspot.')
        end
    end)
    local join = OnlineUi.button('JOIN ROOM', 170, function()
        director.replaceSceneWithFade(OnlineUi.newScene(JoinLayer.new()), 0.4)
    end, 'secondary')
    local menu = ui.newMenu({create, join})
    menu:alignItemsVerticallyWithPadding(u(14))
    menu:setPosition(display.cx, u(128))
    self:addChild(menu, 5)

    local hint = OnlineUi.label('All phones on the same Wi-Fi or hotspot', nswos.TYPE.caption, nswos.COLORS.muted)
    hint:setPosition(display.cx, u(52))
    self:addChild(hint, 5)

    self._message = OnlineUi.label('', nswos.TYPE.body, ccc3(255, 150, 120))
    self._message:setPosition(display.cx, u(28))
    self:addChild(self._message, 5)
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
