--
-- Online Battle room (lobby): code, players, mode and map (host edits, joiners follow).
-- Character select and START arrive in stage 2.
--
RoomLayer = class('RoomLayer', function() return display.newLayer() end)

local u = nswos.u
local SLOT_COLORS = {ccc3(230, 80, 70), ccc3(80, 150, 240), ccc3(90, 200, 110), ccc3(240, 200, 70), ccc3(190, 110, 230)}

function RoomLayer:ctor()
    self._rev = -1
    self._title = OnlineUi.chrome(self, 'ROOM', function() online_backToOnlineMenu() end)

    self._hint = OnlineUi.label('', nswos.TYPE.caption, nswos.COLORS.muted)
    self._hint:setPosition(display.cx, display.height - u(56))
    self:addChild(self._hint, 5)

    -- player list (left half)
    self._rows = {}
    local listX, topY, pitch = display.cx - u(150), u(226), u(33)
    for i = 1, 5 do
        local y = topY - (i - 1) * pitch
        local bg = CCLayerColor:create(ccc4(0, 0, 0, 120), u(230), u(28))
        bg:setPosition(listX - u(115), y - u(14))
        self:addChild(bg, 4)
        local tag = OnlineUi.label(i .. 'P', nswos.TYPE.body, SLOT_COLORS[i])
        tag:setAnchorPoint(0, 0.5)
        tag:setPosition(listX - u(104), y)
        self:addChild(tag, 5)
        local name = OnlineUi.label('-', nswos.TYPE.body, nswos.COLORS.muted)
        name:setAnchorPoint(0, 0.5)
        name:setPosition(listX - u(74), y)
        self:addChild(name, 5)
        local badge = OnlineUi.label('', nswos.TYPE.caption, nswos.COLORS.gold)
        badge:setAnchorPoint(1, 0.5)
        badge:setPosition(listX + u(106), y)
        self:addChild(badge, 5)
        self._rows[i] = {name = name, badge = badge}
    end

    -- mode + stage (right half), same top and bottom as the player list
    local rightX = display.cx + u(150)
    self._rightX = rightX
    local modeCaption = OnlineUi.label('MODE', nswos.TYPE.caption, nswos.COLORS.muted)
    modeCaption:setPosition(rightX, u(236))
    self:addChild(modeCaption, 5)
    -- mode buttons are rebuilt on every lobby change: the selected one uses the red primary plate

    local mapCaption = OnlineUi.label('STAGE', nswos.TYPE.caption, nswos.COLORS.muted)
    mapCaption:setPosition(rightX, u(180))
    self:addChild(mapCaption, 5)
    self._mapHolder = display.newNode()
    self._mapHolder:setPosition(rightX, u(132))
    self:addChild(self._mapHolder, 5)
    self._mapName = OnlineUi.label('', nswos.TYPE.body, nswos.COLORS.text)
    self._mapName:setPosition(rightX, u(88))
    self:addChild(self._mapName, 5)
    local prev = nswos.imageItem('select/arrow_l', 0.068, function() self:stepMap(-1) end)
    local nextItem = nswos.imageItem('select/arrow_r', 0.068, function() self:stepMap(1) end)
    prev:setPosition(-u(92), 0)
    nextItem:setPosition(u(92), 0)
    self._mapMenu = ui.newMenu({prev, nextItem})
    self._mapMenu:setPosition(rightX, u(132))
    self:addChild(self._mapMenu, 6)

    -- START comes with character select (stage 2)
    local start = OnlineUi.button('START', 150, function() end)
    start:setEnabled(false)
    local leave = OnlineUi.button('LEAVE', 110, function() online_backToOnlineMenu() end, 'danger')
    local bottom = ui.newMenu({leave, start})
    bottom:alignItemsHorizontallyWithPadding(u(24))
    bottom:setPosition(display.cx, u(36))
    self:addChild(bottom, 5)

    self:refresh()
    self:scheduleUpdateWithPriorityLua(function() self:poll() end, 0)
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

function RoomLayer:stepMap(step)
    local lobby = online.lobby()
    if not lobby or not lobby.isHost then return end
    local map = (lobby.map + step) % (OnlineUi.MAX_MAP + 1)
    nswos.playUiSfx('page')
    online.setMode(lobby.mode, map)
end

function RoomLayer:refresh()
    local lobby = online.lobby()
    if not lobby or lobby.rev == self._rev then return end
    self._rev = lobby.rev

    if lobby.isHost then
        self._title:setString('ROOM  ' .. lobby.code)
        local ip = online.localIp()
        self._hint:setString('Share this code' .. (ip ~= '' and ('   -   IP ' .. ip) or ''))
    else
        self._title:setString('ROOM')
        self._hint:setString('Waiting for the host')
    end

    for i = 1, 5 do
        local row, slot = self._rows[i], lobby.slots[i]
        if slot then
            local me = slot.id == lobby.myId
            row.name:setString(slot.name .. (me and '  (YOU)' or ''))
            row.name:setColor(me and nswos.COLORS.gold or nswos.COLORS.text)
            row.badge:setString(slot.isHost and 'HOST' or '')
        else
            row.name:setString('- waiting -')
            row.name:setColor(nswos.COLORS.muted)
            row.badge:setString('')
        end
    end

    if self._modeMenu then self._modeMenu:removeFromParentAndCleanup(true) end
    local items = {}
    for _, m in ipairs(OnlineUi.MODES) do
        local selected = m.id == lobby.mode
        local item = OnlineUi.button(m.caption, 70, function() self:pickMode(m.id) end,
                                     selected and 'primary' or 'secondary')
        item:setEnabled(selected or (lobby.isHost and OnlineUi.modeAllowed(m.id, #lobby.slots)))
        items[#items + 1] = item
    end
    self._modeMenu = ui.newMenu(items)
    self._modeMenu:alignItemsHorizontallyWithPadding(u(6))
    self._modeMenu:setPosition(self._rightX, u(212))
    self:addChild(self._modeMenu, 5)
    self._mapMenu:setVisible(lobby.isHost)

    self._mapHolder:removeAllChildrenWithCleanup(true)
    local key = (lobby.map == 0) and 'map/icon_1' or string.format('map/icon_%d', lobby.map)
    local icon = nswos.sprite(key, 0.25)
    icon:setScale(u(150) / icon:getContentSize().width)
    if lobby.map == 0 then icon:setColor(ccc3(90, 90, 90)) end
    self._mapHolder:addChild(icon)
    self._mapName:setString(OnlineUi.MAP_NAMES[lobby.map] or ('Stage ' .. lobby.map))
end

function RoomLayer:poll()
    for _, ev in ipairs(online.poll()) do
        if ev.type == 'hostLost' then
            online_backToOnlineMenu('The host left the room.')
            return
        elseif ev.type == 'playerJoined' then
            nswos.playUiSfx('confirm')
        elseif ev.type == 'playerLeft' then
            nswos.playUiSfx('cancel')
        end
    end
    self:refresh()
end
