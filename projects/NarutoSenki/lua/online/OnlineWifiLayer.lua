--
-- Online Battle: Wi-Fi Battle sub-screen (player nameplate + CREATE ROOM / JOIN ROOM cards).
-- Reached from OnlineMenu ("WIFI BATTLE") or when returning from a room/match.
--
require 'online.JoinLayer'
require 'online.RoomLayer'

OnlineWifiLayer = class('OnlineWifiLayer', function() return display.newLayer() end)

local u = nswos.u

function OnlineWifiLayer:ctor(message)
    OnlineUi.chrome(self, 'WI-FI BATTLE', function() online_backToModeMenu() end)

    -- Clean dark NSWOS container for player identity (no ornate gold box)
    local nameCardBg = OnlineUi.darkPanel(u(276), u(48), 225)
    nameCardBg:setPosition(display.cx, u(262))
    self:addChild(nameCardBg, 3)

    local nameCaption = OnlineUi.label('NINJA NAME', nswos.TYPE.caption, nswos.COLORS.muted)
    nameCaption:setAnchorPoint(1, 0.5)
    nameCaption:setPosition(display.cx - u(52), u(262))
    self:addChild(nameCaption, 5)

    local nameField
    nameField = OnlineUi.addEditBox(self, 5, display.cx + u(38), u(262), 144, 'Player', 12, function(text)
        online.setPlayerName(text)
        nameField.setText(online.playerName())
    end)
    nameField.setText(online.playerName())

    -- Side-by-side tall illustrated cards
    local cardScale = 0.315
    local cardPad = u(42)
    local halfOffset = (328 * nswos.scale('online/card_create', cardScale) + cardPad) * 0.5
    local leftX, rightX = display.cx - halfOffset, display.cx + halfOffset
    local cardY = u(138)

    local createCard = OnlineUi.makeCard('online/card_create', nil, cardScale, function()
        if online.host(online.playerName()) then
            director.replaceSceneWithFade(OnlineUi.newScene(RoomLayer.new()), 0.4)
        else
            self:showMessage('Could not open a room. Check Wi-Fi or hotspot.')
        end
    end)
    local joinCard = OnlineUi.makeCard('online/card_join', nil, cardScale, function()
        director.replaceSceneWithFade(OnlineUi.newScene(JoinLayer.new()), 0.4)
    end)

    local cardsMenu = ui.newMenu({createCard, joinCard})
    cardsMenu:alignItemsHorizontallyWithPadding(cardPad)
    cardsMenu:setPosition(display.cx, cardY)
    self:addChild(cardsMenu, 5)

    -- Minimalist caption labels beneath cards (zero boxed tip frames)
    local subItems = {
        {x = leftX, text = 'Host LAN room & share code'},
        {x = rightX, text = 'Enter 4-letter host code'},
    }
    for _, sub in ipairs(subItems) do
        local subLbl = OnlineUi.label(sub.text, nswos.TYPE.caption * 0.9, nswos.COLORS.muted)
        subLbl:setPosition(sub.x, u(44))
        self:addChild(subLbl, 5)
    end

    local div = OnlineUi.divider(u(340))
    div:setPosition(display.cx, u(29))
    self:addChild(div, 4)

    local hint = OnlineUi.label('All phones must be on the same Wi-Fi or mobile hotspot', nswos.TYPE.caption * 0.9, nswos.COLORS.muted)
    hint:setPosition(display.cx, u(17))
    self:addChild(hint, 5)

    self._message = OnlineUi.label('', nswos.TYPE.body, ccc3(255, 145, 120))
    self._message:setPosition(display.cx, u(224))
    self:addChild(self._message, 6)
    if message and message ~= '' then self:showMessage(message) end
end

function OnlineWifiLayer:showMessage(text)
    nswos.playUiSfx('error')
    self._message:setString(text)
end
