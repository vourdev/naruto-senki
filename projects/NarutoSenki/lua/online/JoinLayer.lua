--
-- Online Battle: join a room by its 4-character code (manual IP inside ornate NSWOS frame when discovery fails).
--
JoinLayer = class('JoinLayer', function() return display.newLayer() end)

local u = nswos.u

function JoinLayer:ctor()
    OnlineUi.chrome(self, 'JOIN ROOM', function() online_backToOnlineMenu() end)
    self._code = ''

    -- Ornate crimson/gold NSWOS container card (spacious width for manual IP fallback row)
    local panel = OnlineUi.panel('record/info_box', u(368), u(206))
    panel:setPosition(display.cx, u(136))
    self:addChild(panel, 3)

    local caption = OnlineUi.label('ROOM CODE', nswos.TYPE.caption * 1.05, nswos.COLORS.gold)
    caption:setPosition(display.cx, u(216))
    self:addChild(caption, 5)

    local codeField
    codeField = OnlineUi.addEditBox(self, 5, display.cx, u(190), 124, 'e.g. K7QX', 4, function(text)
        local upper = string.upper(string.gsub(text or '', '[%s%-]', ''))
        if upper ~= text then codeField.setText(upper) end
        self._code = upper
    end)
    self._codeField = codeField

    local search = OnlineUi.button('SEARCH', 148, function() self:startSearch() end)
    local searchMenu = ui.newMenu({search})
    searchMenu:setPosition(display.cx, u(145))
    self:addChild(searchMenu, 5)
    self._searchMenu = searchMenu

    local statusBg = OnlineUi.panel('record/tip_bg', u(312), u(18))
    statusBg:setOpacity(175)
    statusBg:setPosition(display.cx, u(106))
    self:addChild(statusBg, 4)

    self._status = OnlineUi.label('Enter the 4-letter code shown on the host phone', nswos.TYPE.caption * 0.98, nswos.COLORS.text)
    self._status:setPosition(display.cx, u(106))
    self:addChild(self._status, 5)

    -- manual IP, shown cleanly inside lower panel once discovery fails
    self._ipField = OnlineUi.addEditBox(self, 5, display.cx - u(54), u(64), 162, 'Host IP e.g. 192.168.43.1', 15, nil)
    self._ipField.setVisible(false)

    local connect = OnlineUi.button('CONNECT', 102, function() self:joinByIp() end, 'secondary', 30)
    self._ipMenu = ui.newMenu({connect})
    self._ipMenu:setPosition(display.cx + u(100), u(64))
    self._ipMenu:setVisible(false)
    self:addChild(self._ipMenu, 5)

    self._transitionDone = false
    self._elapsed = 0
    if self.setNodeEventEnabled then
        self:setNodeEventEnabled(true)
    end

    self:scheduleUpdateWithPriorityLua(function(dt) self:poll(dt) end, 0)
end

function JoinLayer:onEnterTransitionFinish()
    self._transitionDone = true
end

function JoinLayer:onExit()
    self:unscheduleUpdate()
end

function JoinLayer:currentCode()
    local text = self._codeField.getText() or ''
    return string.upper(string.gsub(text, '[%s%-]', ''))
end

function JoinLayer:startSearch()
    local code = self:currentCode()
    local ok = online.join(code, online.playerName())
    if not ok then
        nswos.playUiSfx('error')
        self._status:setString('Code must be 4 letters/numbers (no 0, O, 1, I, L)')
        return
    end
    self._status:setString('Searching room ' .. code .. '...')
    self._searchMenu:setEnabled(false)
end

function JoinLayer:joinByIp()
    local ip = self._ipField.getText() or ''
    if not online.joinIp(ip, self:currentCode(), online.playerName()) then
        nswos.playUiSfx('error')
        self._status:setString('Check the code and the IP address')
        return
    end
    self._status:setString('Connecting to ' .. ip .. '...')
end

function JoinLayer:poll(dt)
    self._elapsed = (self._elapsed or 0) + (dt or 0.016)
    if (not self._transitionDone and self._elapsed < 1.50) or (online.isTransitioning and online.isTransitioning()) then return end
    for _, ev in ipairs(online.poll()) do
        if ev.type == 'joined' then
            -- stop polling: events that arrive during the fade belong to RoomLayer (e.g. hostLost)
            self:unscheduleUpdate()
            director.replaceSceneWithFade(OnlineUi.newScene(RoomLayer.new()), 0.4)
            return
        elseif ev.type == 'notFound' then
            nswos.playUiSfx('error')
            self._status:setString('Room not found. Same Wi-Fi? Enter host IP:')
            self._ipField.setVisible(true)
            self._ipMenu:setVisible(true)
            self._searchMenu:setEnabled(true)
        elseif ev.type == 'rejected' then
            nswos.playUiSfx('error')
            self._status:setString(OnlineUi.rejectText(ev.reason))
            self._searchMenu:setEnabled(true)
        end
    end
end
