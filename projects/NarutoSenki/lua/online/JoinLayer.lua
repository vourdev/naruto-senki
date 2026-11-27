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
    local codeField = OnlineUi.editBox(150, 'Tap to type', 4, function(text, box)
        local upper = string.upper(string.gsub(text or '', '[%s%-]', ''))
        if upper ~= text then box:setText(upper) end
        self._code = upper
    end)
    codeField:setPosition(display.cx, u(212))
    self:addChild(codeField, 5)
    self._codeBox = codeField.box
    self._codeBox:setInputFlag(kEditBoxInputFlagInitialCapsAllCharacters)

    local search = OnlineUi.button('SEARCH', 150, function() self:startSearch() end)
    local searchMenu = ui.newMenu({search})
    searchMenu:setPosition(display.cx, u(166))
    self:addChild(searchMenu, 5)
    self._searchMenu = searchMenu

    self._status = OnlineUi.label('Enter the code shown on the host phone', nswos.TYPE.body, nswos.COLORS.text)
    self._status:setPosition(display.cx, u(128))
    self:addChild(self._status, 5)

    -- manual IP, shown once discovery fails (hotspots that drop broadcasts)
    local ipField = OnlineUi.editBox(170, 'Host IP', 15, nil)
    ipField:setPosition(display.cx - u(50), u(84))
    ipField:setVisible(false)
    self:addChild(ipField, 5)
    self._ipField = ipField
    self._ipBox = ipField.box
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
            director.replaceSceneWithFade(OnlineUi.newScene(RoomLayer.new()), 0.4)
            return
        elseif ev.type == 'notFound' then
            nswos.playUiSfx('error')
            self._status:setString('Room not found. Same Wi-Fi? Try the host IP:')
            self._ipField:setVisible(true)
            self._ipMenu:setVisible(true)
            self._searchMenu:setEnabled(true)
        elseif ev.type == 'rejected' then
            nswos.playUiSfx('error')
            self._status:setString(OnlineUi.rejectText(ev.reason))
            self._searchMenu:setEnabled(true)
        end
    end
end
