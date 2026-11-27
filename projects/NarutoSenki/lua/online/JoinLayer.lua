--
-- Online Battle: join a room by its 4-character code (manual IP when discovery fails).
--
JoinLayer = class('JoinLayer', function() return display.newLayer() end)

local u = nswos.u

function JoinLayer:ctor()
    OnlineUi.chrome(self, 'JOIN ROOM', function() online_backToOnlineMenu() end)
    self._code = ''

    local caption = OnlineUi.label('ROOM CODE', nswos.TYPE.caption, nswos.COLORS.muted)
    caption:setPosition(display.cx, u(236))
    self:addChild(caption, 5)
    local codeBox -- forward declaration: the listener normalizes its own text
    codeBox = OnlineUi.editBox(150, 'K7QX', 4, function(text)
        local upper = string.upper(string.gsub(text or '', '[%s%-]', ''))
        if upper ~= text then codeBox:setText(upper) end
        self._code = upper
    end)
    codeBox:setPosition(display.cx, u(212))
    self:addChild(codeBox, 5)
    self._codeBox = codeBox

    local search = OnlineUi.button('SEARCH', 150, function() self:startSearch() end)
    local searchMenu = ui.newMenu({search})
    searchMenu:setPosition(display.cx, u(166))
    self:addChild(searchMenu, 5)
    self._searchMenu = searchMenu

    self._status = OnlineUi.label('Enter the code shown on the host phone', nswos.TYPE.body, nswos.COLORS.text)
    self._status:setPosition(display.cx, u(128))
    self:addChild(self._status, 5)

    -- manual IP, shown once discovery fails (hotspots that drop broadcasts)
    self._ipBox = OnlineUi.editBox(170, 'Host IP e.g. 192.168.43.1', 15, nil)
    self._ipBox:setPosition(display.cx - u(50), u(84))
    self._ipBox:setVisible(false)
    self:addChild(self._ipBox, 5)
    local connect = OnlineUi.button('ENTER IP', 110, function() self:joinByIp() end, 'secondary')
    self._ipMenu = ui.newMenu({connect})
    self._ipMenu:setPosition(display.cx + u(110), u(84))
    self._ipMenu:setVisible(false)
    self:addChild(self._ipMenu, 5)

    self:scheduleUpdateWithPriorityLua(function() self:poll() end, 0)
end

function JoinLayer:currentCode()
    local text = self._codeBox:getText() or ''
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
    local ip = self._ipBox:getText() or ''
    if not online.joinIp(ip, self:currentCode(), online.playerName()) then
        nswos.playUiSfx('error')
        self._status:setString('Check the code and the IP address')
        return
    end
    self._status:setString('Connecting to ' .. ip .. '...')
end

function JoinLayer:poll()
    for _, ev in ipairs(online.poll()) do
        if ev.type == 'joined' then
            -- stop polling: events that arrive during the fade belong to RoomLayer (e.g. hostLost)
            self:unscheduleUpdate()
            director.replaceSceneWithFade(OnlineUi.newScene(RoomLayer.new()), 0.4)
            return
        elseif ev.type == 'notFound' then
            nswos.playUiSfx('error')
            self._status:setString('Room not found. Same Wi-Fi? Try the host IP:')
            self._ipBox:setVisible(true)
            self._ipMenu:setVisible(true)
            self._searchMenu:setEnabled(true)
        elseif ev.type == 'rejected' then
            nswos.playUiSfx('error')
            self._status:setString(OnlineUi.rejectText(ev.reason))
            self._searchMenu:setEnabled(true)
        end
    end
end
