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

    -- Player identity section inside a clean subtle top plaque
    local nameCardBg = OnlineUi.panel('record/stat_bg', u(220), u(54))
    nameCardBg:setOpacity(175)
    nameCardBg:setPosition(display.cx, u(256))
    self:addChild(nameCardBg, 3)

    local nameCaption = OnlineUi.label('YOUR NINJA NAME', nswos.TYPE.caption, nswos.COLORS.gold)
    nameCaption:setPosition(display.cx, u(273))
    self:addChild(nameCaption, 5)

    local nameField
    nameField = OnlineUi.addEditBox(self, 5, display.cx, u(250), 156, 'Player', 12, function(text)
        online.setPlayerName(text)
        nameField.setText(online.playerName())
    end)
    nameField.setText(online.playerName())

    -- Side-by-side tall NSWOS illustrated cards
    local cardScale = 0.315
    local cardPad = u(42)
    local halfOffset = (328 * nswos.scale('online/card_create', cardScale) + cardPad) * 0.5
    local leftX, rightX = display.cx - halfOffset, display.cx + halfOffset
    local cardY = u(132)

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

    -- Subtle descriptor pills directly under each card
    local subItems = {
        {x = leftX, text = 'Host LAN room & share code'},
        {x = rightX, text = 'Enter 4-letter host code'},
    }
    for _, sub in ipairs(subItems) do
        local subBg = OnlineUi.panel('record/tip_bg', u(150), u(16))
        subBg:setOpacity(195)
        subBg:setPosition(sub.x, u(44))
        self:addChild(subBg, 4)
        local subLbl = OnlineUi.label(sub.text, nswos.TYPE.caption * 0.88, nswos.COLORS.muted)
        subLbl:setPosition(sub.x, u(44))
        self:addChild(subLbl, 5)
    end

    -- Footer tip bar
    local tipBg = OnlineUi.panel('record/tip_bg', u(356), u(19))
    tipBg:setPosition(display.cx, u(18))
    self:addChild(tipBg, 4)
    local hint = OnlineUi.label('All phones must be on the same Wi-Fi or mobile hotspot', nswos.TYPE.caption * 0.92, nswos.COLORS.muted)
    hint:setPosition(display.cx, u(18))
    self:addChild(hint, 5)

    self._message = OnlineUi.label('', nswos.TYPE.body, ccc3(255, 150, 120))
    self._message:setPosition(display.cx, u(218))
    self:addChild(self._message, 6)
    if message and message ~= '' then self:showMessage(message) end
end

function OnlineWifiLayer:showMessage(text)
    nswos.playUiSfx('error')
    self._message:setString(text)
end
