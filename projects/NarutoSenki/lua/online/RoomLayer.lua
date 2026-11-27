--
-- Online Battle room (lobby): ornate NSWOS player slots, mode selector,
-- and shared offline NswosStageSelect map picker for host stage selection.
-- Character select and START arrive in stage 2.
--
RoomLayer = class('RoomLayer', function() return display.newLayer() end)

local u = nswos.u
local SLOT_COLORS = {ccc3(230, 80, 70), ccc3(80, 150, 240), ccc3(90, 200, 110), ccc3(240, 200, 70), ccc3(190, 110, 230)}

function RoomLayer:ctor()
    self._rev = -1
    self._mapSelectLayer = nil
    self._title = OnlineUi.chrome(self, 'ROOM', function()
        if self._mapSelectLayer then
            self._mapSelectLayer:removeFromParentAndCleanup(true)
            self._mapSelectLayer = nil
            return
        end
        online_backToOnlineMenu()
    end)

    -- Share code + IP subtle NSWOS tip pill under header
    local hintBg = OnlineUi.panel('record/tip_bg', u(264), u(18))
    hintBg:setPosition(display.cx, display.height - u(54))
    self:addChild(hintBg, 4)
    self._hint = OnlineUi.label('', nswos.TYPE.caption, nswos.COLORS.muted)
    self._hint:setPosition(display.cx, display.height - u(54))
    self:addChild(self._hint, 5)

    -- Left column: 1P..5P roster using ornate NSWOS record/stat_bg bars
    local listX, topY, pitch = display.cx - u(142), u(224), u(35)
    local rosterCap = OnlineUi.label('PLAYERS', nswos.TYPE.caption, nswos.COLORS.gold)
    rosterCap:setPosition(listX, u(248))
    self:addChild(rosterCap, 5)

    self._rows = {}
    for i = 1, 5 do
        local y = topY - (i - 1) * pitch
        local bg = OnlineUi.panel('record/stat_bg', u(242), u(31))
        bg:setPosition(listX, y)
        self:addChild(bg, 4)

        local tag = OnlineUi.label(i .. 'P', nswos.TYPE.body, SLOT_COLORS[i])
        tag:setAnchorPoint(0, 0.5)
        tag:setPosition(listX - u(94), y)
        self:addChild(tag, 5)

        local name = OnlineUi.label('-', nswos.TYPE.body, nswos.COLORS.muted)
        name:setAnchorPoint(0, 0.5)
        name:setPosition(listX - u(68), y)
        self:addChild(name, 5)

        local badge = OnlineUi.label('', nswos.TYPE.caption, nswos.COLORS.gold)
        badge:setAnchorPoint(1, 0.5)
        badge:setPosition(listX + u(92), y)
        self:addChild(badge, 5)

        self._rows[i] = {name = name, badge = badge, bg = bg}
    end

    -- Right column: ornate NSWOS card_bg holding MODE + STAGE
    local rightX = display.cx + u(142)
    local panel = OnlineUi.panel('record/card_bg', u(238), u(208))
    panel:setPosition(rightX, u(154))
    self:addChild(panel, 3)

    local modeCaption = OnlineUi.label('MODE', nswos.TYPE.caption, nswos.COLORS.gold)
    modeCaption:setPosition(rightX, u(228))
    self:addChild(modeCaption, 5)

    -- 4 mode options (1v1 / 2v2 / 3v3 / 4v4): crimson-gold `buttons/primary` highlight badge over active tab
    self._modeItems = {}
    self._modeActiveBadges = {}
    local modeMenuItems = {}
    local modeCount = #OnlineUi.MODES
    local btnW, btnPitch = 50, 52
    for idx, m in ipairs(OnlineUi.MODES) do
        local mx = rightX + (idx - (modeCount + 1) / 2) * btnPitch
        local my = u(204)

        local item = OnlineUi.button(m.caption, btnW, function() self:pickMode(m.id) end, 'secondary', 24)
        item:setPosition(mx, my)
        self._modeItems[m.id] = item
        modeMenuItems[#modeMenuItems + 1] = item

        local activeNode = display.newNode()
        activeNode:setPosition(mx, my)
        activeNode:addChild(OnlineUi.panel('buttons/primary', btnW + 2, 25), 1)
        local activeLbl = CCLabelBMFont:create(m.caption, nswos.FONT)
        local lw = math.max(1, activeLbl:getContentSize().width)
        activeLbl:setScale(math.min(nswos.textScale(nswos.FONT, nswos.TYPE.button * 0.9), (btnW * 0.78) / lw))
        activeLbl:setColor(ccc3(255, 244, 210))
        activeNode:addChild(activeLbl, 2)
        activeNode:setVisible(false)
        self:addChild(activeNode, 6)
        self._modeActiveBadges[m.id] = activeNode
    end
    self._modeMenu = ui.newMenu(modeMenuItems)
    self._modeMenu:setPosition(0, 0)
    self:addChild(self._modeMenu, 5)

    -- STAGE preview inside right panel, clickable by host -> opens shared offline NswosStageSelect
    local mapCaption = OnlineUi.label('STAGE', nswos.TYPE.caption, nswos.COLORS.gold)
    mapCaption:setPosition(rightX, u(178))
    self:addChild(mapCaption, 5)

    -- Gold bezel framing stage thumbnail
    local stageBezel = CCLayerColor:create(nswos.COLORS.rim, u(152), u(66))
    stageBezel:setPosition(rightX - u(76), u(140) - u(33))
    self:addChild(stageBezel, 4)

    self._mapHolder = display.newNode()
    self._mapHolder:setPosition(rightX, u(140))
    self:addChild(self._mapHolder, 5)

    local mapNameBg = OnlineUi.panel('record/tip_bg', u(198), u(18))
    mapNameBg:setPosition(rightX, u(98))
    self:addChild(mapNameBg, 4)
    self._mapName = OnlineUi.label('', nswos.TYPE.caption * 1.05, nswos.COLORS.text)
    self._mapName:setPosition(rightX, u(98))
    self:addChild(self._mapName, 5)

    local chooseStage = OnlineUi.button('CHOOSE STAGE', 132, function() self:openStagePicker() end, 'primary', 24)
    self._stageMenu = ui.newMenu({chooseStage})
    self._stageMenu:setPosition(rightX, u(73))
    self:addChild(self._stageMenu, 6)

    self._guestStageNote = OnlineUi.label('Host chooses the stage', nswos.TYPE.caption, nswos.COLORS.muted)
    self._guestStageNote:setPosition(rightX, u(73))
    self._guestStageNote:setVisible(false)
    self:addChild(self._guestStageNote, 5)

    -- Bottom action bar (START comes in stage 2)
    local start = OnlineUi.button('START', 146, function() end, 'primary', 28)
    start:setEnabled(false)
    local leave = OnlineUi.button('LEAVE', 112, function() online_backToOnlineMenu() end, 'danger', 28)
    local bottom = ui.newMenu({leave, start})
    bottom:alignItemsHorizontallyWithPadding(u(18))
    bottom:setPosition(display.cx, u(24))
    self:addChild(bottom, 5)

    local soon = OnlineUi.label('Character select comes in the next update', nswos.TYPE.caption, nswos.COLORS.muted)
    soon:setPosition(display.cx, u(46))
    self:addChild(soon, 5)

    self:refresh()
    self:scheduleUpdateWithPriorityLua(function() self:poll() end, 0)
end

function RoomLayer:openStagePicker()
    if self._mapSelectLayer then return end
    local lobby = online.lobby()
    if not lobby or not lobby.isHost then return end

    nswos.playUiSfx('popup_open')
    self._mapSelectLayer = NswosStageSelect.create({
        parent = self,
        initialMapId = lobby.map or 1,
        showBack = true,
        zOrder = 1000,
        onCancel = function(modal)
            if self._mapSelectLayer then
                self._mapSelectLayer:removeFromParentAndCleanup(true)
                self._mapSelectLayer = nil
            end
        end,
        onConfirm = function(mapId, modal)
            local latest = online.lobby()
            if latest and latest.isHost then
                online.setMode(latest.mode, mapId)
            end
            if self._mapSelectLayer then
                self._mapSelectLayer:removeFromParentAndCleanup(true)
                self._mapSelectLayer = nil
            end
            self:refresh()
        end,
    })
end

function RoomLayer:pickMode(mode)
    local lobby = online.lobby()
    if not lobby or not lobby.isHost then return end
    if not OnlineUi.modeAllowed(mode, #lobby.slots) then
        nswos.playUiSfx('error')
        return
    end
    nswos.playUiSfx('mode')
    online.setMode(mode, lobby.map)
end

function RoomLayer:refresh()
    local lobby = online.lobby()
    if not lobby or lobby.rev == self._rev then return end
    self._rev = lobby.rev

    if lobby.isHost then
        self._title:setString('ROOM  ' .. lobby.code)
        local ip = online.localIp()
        self._hint:setString('Share this code' .. (ip ~= '' and ('  -  IP ' .. ip) or ''))
    else
        self._title:setString('ROOM  ' .. (lobby.code or ''))
        self._hint:setString('Waiting for the host to start')
    end

    for i = 1, 5 do
        local row, slot = self._rows[i], lobby.slots[i]
        if slot then
            local me = slot.id == lobby.myId
            row.name:setString(slot.name .. (me and '  (YOU)' or ''))
            row.name:setColor(me and nswos.COLORS.gold or nswos.COLORS.text)
            row.badge:setString(slot.isHost and 'HOST' or '')
            row.bg:setColor(me and ccc3(255, 240, 210) or ccc3(255, 255, 255))
        else
            row.name:setString('- waiting -')
            row.name:setColor(nswos.COLORS.muted)
            row.badge:setString('')
            row.bg:setColor(ccc3(210, 210, 210))
        end
    end

    for _, m in ipairs(OnlineUi.MODES) do
        local item = self._modeItems[m.id]
        local active = (m.id == lobby.mode)
        item:setEnabled(lobby.isHost and OnlineUi.modeAllowed(m.id, #lobby.slots))
        self._modeActiveBadges[m.id]:setVisible(active)
        item:setOpacity(active and 0 or 205)
    end
    self._stageMenu:setVisible(lobby.isHost)
    self._guestStageNote:setVisible(not lobby.isHost)

    self._mapHolder:removeAllChildrenWithCleanup(true)
    local key = (lobby.map == 0) and 'map/icon_1' or string.format('map/icon_%d', lobby.map)
    local icon = nswos.sprite(key, 0.25)
    local iconW, iconH = u(146), u(60)
    icon:setScaleX(iconW / icon:getContentSize().width)
    icon:setScaleY(iconH / icon:getContentSize().height)
    if lobby.map == 0 then
        icon:setColor(ccc3(90, 90, 90))
        local q = OnlineUi.label('RANDOM', nswos.TYPE.body, nswos.COLORS.gold)
        q:setPosition(icon:getContentSize().width / 2, icon:getContentSize().height / 2)
        icon:addChild(q)
    end
    self._mapHolder:addChild(icon)
    self._mapName:setString(OnlineUi.formatMapName(lobby.map))
end

function RoomLayer:poll()
    for _, ev in ipairs(online.poll()) do
        if ev.type == 'hostLost' then
            if self._mapSelectLayer then
                self._mapSelectLayer:removeFromParentAndCleanup(true)
                self._mapSelectLayer = nil
            end
            online_backToOnlineMenu('Connection to the room was lost.')
            return
        elseif ev.type == 'playerJoined' then
            nswos.playUiSfx('confirm')
        elseif ev.type == 'playerLeft' then
            nswos.playUiSfx('cancel')
        end
    end
    self:refresh()
end
