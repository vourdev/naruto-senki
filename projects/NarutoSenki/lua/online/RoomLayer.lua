--
-- Online Battle room (lobby): 8-player roster (2x4 cards), 2v2..4v4 mode
-- selector, shared NswosStageSelect map picker, and START -> OnlineSelectLayer.
--
require 'online.OnlineSelectLayer'

RoomLayer = class('RoomLayer', function() return display.newLayer() end)

local u = nswos.u
local SLOT_COLORS = {
    ccc3(230, 80, 70), ccc3(80, 150, 240), ccc3(90, 200, 110), ccc3(240, 200, 70),
    ccc3(190, 110, 230), ccc3(70, 205, 210), ccc3(150, 220, 90), ccc3(235, 130, 195),
}
local MAX_PLAYERS = #SLOT_COLORS -- Classes/Online/Proto/Messages.h kMaxPlayers
local ROWS = MAX_PLAYERS / 2

function RoomLayer:ctor()
    self._rev = -1
    self._mapSelectLayer = nil
    self._enteringSelect = false
    self._leaving = false
    self._transitionDone = false
    self._elapsed = 0
    if self.setNodeEventEnabled then
        self:setNodeEventEnabled(true)
    end
    self._title = OnlineUi.chrome(self, 'ROOM', function()
        if self._enteringSelect or self._leaving then return end
        if self._mapSelectLayer then
            self._mapSelectLayer:removeFromParentAndCleanup(true)
            self._mapSelectLayer = nil
            self:enableKeypad(true)
            return
        end
        self._leaving = true
        self:enableKeypad(false)
        online_backToOnlineMenu()
    end)

    -- Share code + IP cleanly below divider
    self._hint = OnlineUi.label('', nswos.TYPE.caption, nswos.COLORS.muted)
    self._hint:setPosition(display.cx, display.height - u(52))
    self:addChild(self._hint, 5)

    -- Left column: 1P..8P compact 2x4 roster inside a single dark NSWOS panel
    local leftCx, topY, pitch = display.cx - u(138), u(204), u(32)
    local rosterPanel = OnlineUi.darkPanel(u(264), u(182), 232)
    rosterPanel:setPosition(leftCx, u(156))
    self:addChild(rosterPanel, 3)

    local rosterCap = OnlineUi.label('PLAYERS (MAX ' .. MAX_PLAYERS .. ')', nswos.TYPE.caption, nswos.COLORS.muted)
    rosterCap:setPosition(leftCx, u(232))
    self:addChild(rosterCap, 5)
    local rosterDiv = OnlineUi.divider(u(236))
    rosterDiv:setPosition(leftCx, u(221))
    self:addChild(rosterDiv, 4)

    self._rows = {}
    local colW = u(116)
    for i = 1, MAX_PLAYERS do
        local col = (i <= ROWS) and 0 or 1
        local rowIdx = (i <= ROWS) and (i - 1) or (i - ROWS - 1)
        local cx = leftCx + (col == 0 and -u(60) or u(60))
        local y = topY - rowIdx * pitch
        local bg = OnlineUi.surface(colW, u(26), 165)
        bg:setPosition(cx, y)
        self:addChild(bg, 4)

        local tag = OnlineUi.label(i .. 'P', nswos.TYPE.caption * 0.88, SLOT_COLORS[i])
        tag:setAnchorPoint(0, 0.5)
        tag:setPosition(cx - u(50), y)
        self:addChild(tag, 5)

        local name = OnlineUi.label('-', nswos.TYPE.caption * 0.92, nswos.COLORS.muted)
        name:setAnchorPoint(0, 0.5)
        name:setPosition(cx - u(26), y)
        self:addChild(name, 5)

        local badge = OnlineUi.label('', nswos.TYPE.caption * 0.78, ccc3(130, 215, 240))
        badge:setAnchorPoint(1, 0.5)
        badge:setPosition(cx + u(48), y)
        self:addChild(badge, 5)

        self._rows[i] = {name = name, badge = badge, bg = bg}
    end

    -- Right column: single clean NSWOS dark panel holding MODE (2v2..4v4) + STAGE
    local rightX = display.cx + u(140)
    local panel = OnlineUi.darkPanel(u(246), u(182), 232)
    panel:setPosition(rightX, u(156))
    self:addChild(panel, 3)

    local modeCaption = OnlineUi.label('MODE (MIN 2v2)', nswos.TYPE.caption, nswos.COLORS.muted)
    modeCaption:setPosition(rightX, u(232))
    self:addChild(modeCaption, 5)

    self._modeItems = {}
    self._modeActiveBadges = {}
    local modeMenuItems = {}
    local modeCount = #OnlineUi.MODES
    local btnW, btnPitch = 48, 52
    for idx, m in ipairs(OnlineUi.MODES) do
        local mx = rightX + (idx - (modeCount + 1) / 2) * btnPitch
        local my = u(207)

        local item = OnlineUi.button(m.caption, btnW, function() self:pickMode(m.id) end, 'secondary', 24)
        item:setPosition(mx, my)
        self._modeItems[m.id] = item
        modeMenuItems[#modeMenuItems + 1] = item

        local activeNode = display.newNode()
        activeNode:setPosition(mx, my)
        activeNode:addChild(OnlineUi.panel('buttons/primary', btnW + 2, 25), 1)
        local activeLbl = CCLabelBMFont:create(m.caption, nswos.FONT)
        local lw = math.max(1, activeLbl:getContentSize().width)
        activeLbl:setScale(math.min(nswos.textScale(nswos.FONT, nswos.TYPE.button * 0.85), (btnW * 0.78) / lw))
        activeLbl:setColor(ccc3(252, 246, 232))
        activeNode:addChild(activeLbl, 2)
        activeNode:setVisible(false)
        self:addChild(activeNode, 6)
        self._modeActiveBadges[m.id] = activeNode
    end
    self._modeMenu = ui.newMenu(modeMenuItems)
    self._modeMenu:setPosition(0, 0)
    self:addChild(self._modeMenu, 5)

    local modeDiv = OnlineUi.divider(u(214))
    modeDiv:setPosition(rightX, u(188))
    self:addChild(modeDiv, 4)

    local mapCaption = OnlineUi.label('STAGE', nswos.TYPE.caption, nswos.COLORS.muted)
    mapCaption:setPosition(rightX, u(177))
    self:addChild(mapCaption, 5)

    local stageBezel = CCLayerColor:create(ccc4(185, 195, 210, 75), u(150), u(64))
    stageBezel:setPosition(rightX - u(75), u(140) - u(32))
    self:addChild(stageBezel, 4)

    self._mapHolder = display.newNode()
    self._mapHolder:setPosition(rightX, u(140))
    self:addChild(self._mapHolder, 5)

    self._mapName = OnlineUi.label('', nswos.TYPE.caption * 1.02, nswos.COLORS.text)
    self._mapName:setPosition(rightX, u(99))
    self:addChild(self._mapName, 5)

    local chooseStage = OnlineUi.button('CHOOSE STAGE', 132, function() self:openStagePicker() end, 'secondary', 23)
    self._stageMenu = ui.newMenu({chooseStage})
    self._stageMenu:setPosition(rightX, u(77))
    self:addChild(self._stageMenu, 6)

    self._guestStageNote = OnlineUi.label('Host chooses the stage', nswos.TYPE.caption, nswos.COLORS.muted)
    self._guestStageNote:setPosition(rightX, u(77))
    self._guestStageNote:setVisible(false)
    self:addChild(self._guestStageNote, 5)

    -- Bottom action bar
    self._startBtn = OnlineUi.button('START', 146, function() self:onStartClick() end, 'primary', 28)
    self._startBtn:setEnabled(false)
    local leave = OnlineUi.button('LEAVE', 112, function()
        if self._enteringSelect or self._leaving then return end
        self._leaving = true
        self:enableKeypad(false)
        online_backToOnlineMenu()
    end, 'danger', 28)
    local bottom = ui.newMenu({leave, self._startBtn})
    bottom:alignItemsHorizontallyWithPadding(u(18))
    bottom:setPosition(display.cx, u(24))
    self:addChild(bottom, 5)

    self._statusNote = OnlineUi.label('Waiting for another player to join...', nswos.TYPE.caption, nswos.COLORS.muted)
    self._statusNote:setPosition(display.cx, u(44))
    self:addChild(self._statusNote, 5)

    self:refresh()
    self:onKeypad(function(event)
        local key = (type(event) == 'table' and (event.key or event.name)) or event
        if key == 'back' or key == 'backClicked' then
            if self._enteringSelect or self._leaving then return end
            if self._mapSelectLayer then
                if self._mapSelectLayer.isConfirming and self._mapSelectLayer.isConfirming() then
                    self:enableKeypad(true)
                    return
                end
                nswos.playUiSfx('cancel')
                self._mapSelectLayer:removeFromParentAndCleanup(true)
                self._mapSelectLayer = nil
                self:enableKeypad(true)
                return
            end
            self._leaving = true
            self:enableKeypad(false)
            nswos.playUiSfx('cancel')
            online_backToOnlineMenu()
        end
    end)
    self:enableKeypad(true)
    self:scheduleUpdateWithPriorityLua(function(dt) self:poll(dt) end, 0)
end

function RoomLayer:onEnterTransitionFinish()
    self._transitionDone = true
end

function RoomLayer:onExit()
    self:unscheduleUpdate()
end

function RoomLayer:onStartClick()
    if self._enteringSelect then return end
    local lobby = online.lobby()
    if not lobby or not lobby.isHost or #lobby.slots < 2 then
        nswos.playUiSfx('error')
        return
    end
    if online.startMatch() then
        nswos.playUiSfx('confirm')
        self:enterSelectScreen()
    else
        nswos.playUiSfx('error')
    end
end

function RoomLayer:enterSelectScreen()
    if self._enteringSelect then return end
    self._enteringSelect = true
    self:enableKeypad(false)
    if self._mapSelectLayer then
        self._mapSelectLayer:removeFromParentAndCleanup(true)
        self._mapSelectLayer = nil
    end
    self:unscheduleUpdate()
    director.replaceSceneWithFade(OnlineUi.newScene(OnlineSelectLayer.new()), 0.35)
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
        onCancel = function()
            if self._mapSelectLayer then
                self._mapSelectLayer:removeFromParentAndCleanup(true)
                self._mapSelectLayer = nil
            end
            self:enableKeypad(true)
        end,
        onConfirm = function(mapId)
            local latest = online.lobby()
            if latest and latest.isHost then
                online.setMode(latest.mode, mapId)
            end
            if self._mapSelectLayer then
                self._mapSelectLayer:removeFromParentAndCleanup(true)
                self._mapSelectLayer = nil
            end
            self:enableKeypad(true)
            self:refresh()
        end,
    })
end

function RoomLayer:pickMode(mode)
    local lobby = online.lobby()
    if not lobby or not lobby.isHost then return end
    if online.setMode(mode, lobby.map or 1) then
        nswos.playUiSfx('mode')
        self:refresh()
    else
        nswos.playUiSfx('error')
    end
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
        self._hint:setString('Waiting for host to press START')
    end

    for i = 1, MAX_PLAYERS do
        local row, slot = self._rows[i], lobby.slots[i]
        if slot then
            local me = slot.id == lobby.myId
            local disp = slot.name
            if #disp > 9 then disp = string.sub(disp, 1, 8) .. '.' end
            row.name:setString(disp)
            row.name:setColor(me and ccc3(130, 215, 240) or nswos.COLORS.text)
            if not slot.connected then
                row.badge:setString('LAG')
                row.badge:setColor(ccc3(255, 110, 90))
            elseif slot.isHost then
                row.badge:setString('HOST')
                row.badge:setColor(ccc3(180, 215, 235))
            elseif me then
                row.badge:setString('YOU')
                row.badge:setColor(ccc3(120, 230, 140))
            else
                row.badge:setString('')
            end
            row.bg:setColor(me and ccc3(24, 34, 48) or ccc3(16, 20, 28))
        else
            row.name:setString('- open -')
            row.name:setColor(nswos.COLORS.muted)
            row.badge:setString('')
            row.bg:setColor(ccc3(12, 15, 20))
        end
    end

    self._modeMenu:setEnabled(lobby.isHost)
    for _, m in ipairs(OnlineUi.MODES) do
        local item = self._modeItems[m.id]
        local active = (m.id == lobby.mode)
        local allowed = lobby.isHost and OnlineUi.modeAllowed(m.id, #lobby.slots)
        item:setEnabled(allowed and not active)
        self._modeActiveBadges[m.id]:setVisible(active)
        item:setOpacity(active and 0 or (allowed and 235 or 110))
    end
    self._stageMenu:setVisible(lobby.isHost)
    self._guestStageNote:setVisible(not lobby.isHost)

    local ts = OnlineUi.teamSize(lobby.mode)
    local comCount = math.max(0, ts * 2 - #lobby.slots)
    local canStart = lobby.isHost and #lobby.slots >= 2
    self._startBtn:setEnabled(canStart)
    self._startBtn:setOpacity(canStart and 255 or 140)
    if #lobby.slots < 2 then
        self._statusNote:setString('Need at least 2 players to start')
    elseif comCount > 0 then
        self._statusNote:setString(string.format('%d player(s) + %d COM (chosen by host)', #lobby.slots, comCount))
    else
        self._statusNote:setString(string.format('Full %d vs %d room ready!', ts, ts))
    end

    self._mapHolder:removeAllChildrenWithCleanup(true)
    local key = (lobby.map == 0) and 'map/icon_1' or string.format('map/icon_%d', lobby.map)
    local icon = nswos.sprite(key, 0.25)
    local iconW, iconH = u(146), u(60)
    icon:setScaleX(iconW / icon:getContentSize().width)
    icon:setScaleY(iconH / icon:getContentSize().height)
    if lobby.map == 0 then
        icon:setColor(ccc3(90, 90, 90))
        local q = OnlineUi.label('RANDOM', nswos.TYPE.body, nswos.COLORS.text)
        q:setPosition(icon:getContentSize().width / 2, icon:getContentSize().height / 2)
        icon:addChild(q)
    end
    self._mapHolder:addChild(icon)
    self._mapName:setString(OnlineUi.formatMapName(lobby.map))
end

function RoomLayer:poll(dt)
    self._elapsed = (self._elapsed or 0) + (dt or 0.016)
    self:refresh()
    if (not self._transitionDone and self._elapsed < 1.50) or (online.isTransitioning and online.isTransitioning()) then return end
    for _, ev in ipairs(online.poll()) do
        if ev.type == 'hostLost' or ev.type == 'kicked' then
            if self._mapSelectLayer then
                self._mapSelectLayer:removeFromParentAndCleanup(true)
                self._mapSelectLayer = nil
            end
            online_backToOnlineMenu(online.exitMessage() or 'Connection to the room was lost.')
            return
        elseif ev.type == 'selectStarted' then
            self:enterSelectScreen()
            return
        elseif ev.type == 'playerJoined' then
            nswos.playUiSfx('confirm')
        elseif ev.type == 'playerLeft' then
            nswos.playUiSfx('cancel')
        end
    end
    if online.selectState() then
        self:enterSelectScreen()
        return
    end
    if not online.active() then
        if self._mapSelectLayer then
            self._mapSelectLayer:removeFromParentAndCleanup(true)
            self._mapSelectLayer = nil
        end
        online_backToOnlineMenu(online.exitMessage() or 'Connection to the room was lost.')
        return
    end
end
