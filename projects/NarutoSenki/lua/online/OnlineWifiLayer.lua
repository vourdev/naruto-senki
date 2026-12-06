--
-- Online Battle: Wi-Fi Battle lobby. One screen: ninja name on top, a CREATE ROOM panel (host)
-- and a JOIN ROOM panel (NSWOS dark charcoal-slate cards with silver double bevel) with the 4-character
-- room code typed into letter boxes; the manual host-IP row appears inside the join panel when
-- discovery finds nothing.
-- Reached from OnlineMenu ("WIFI BATTLE") or when returning from a room/match.
--
require 'online.RoomLayer'

OnlineWifiLayer = class('OnlineWifiLayer', function() return display.newLayer() end)

local u = nswos.u

-- room codes use A-Z / 2-9 without the look-alikes 0 O 1 I L (Classes/Online/Session/Lobby)
local CODE_LEN = 4
local function sanitizeCode(text)
    local up = string.upper(text or '')
    local out = {}
    local hadInvalid = false
    for ch in string.gmatch(up, '.') do
        if string.find(ch, '^[A-Z2-9]$') and ch ~= 'O' and ch ~= 'I' and ch ~= 'L' then
            out[#out + 1] = ch
            if #out == CODE_LEN then break end
        elseif ch ~= ' ' and ch ~= '-' then
            hadInvalid = true
        end
    end
    return table.concat(out), hadInvalid
end

-- Lobby panels: NSWOS popup-dialog slate double-bevel cards (online/panel_create|join,
-- 700x848 source). Everything inside is placed at fractions of the panel height from its top.
local PANEL_ASPECT = 700 / 848
local PANEL_TOP, PANEL_BOT = 246, 26
local PANEL_GAP = 22
local COLOR_ERR = ccc3(255, 145, 120)
local COLOR_OK = ccc3(150, 225, 170)

-- shrink a label so it never runs past `maxW` (keeps its type size when it fits)
local function fitWidth(label, baseScale, maxW)
    label:setScale(baseScale)
    local w = label:getContentSize().width * baseScale
    if w > maxW then label:setScale(baseScale * maxW / w) end
end

-- one lobby panel; returns a helper that maps a fraction of the panel height to a y
local function addPanel(parent, cx, key, title)
    local h = PANEL_TOP - PANEL_BOT
    local w = h * PANEL_ASPECT
    local sp = display.newSprite(nswos.path(key))
    local sz = sp:getContentSize()
    sp:setScale(h / sz.height)
    sp:setAnchorPoint(CCPoint(0.5, 1))
    sp:setPosition(cx, PANEL_TOP)
    parent:addChild(sp, 3)
    local function at(f) return PANEL_TOP - f * h end
    local t = OnlineUi.label(title, nswos.TYPE.heading, nswos.COLORS.text)
    fitWidth(t, t:getScale(), w * 0.8)
    t:setPosition(cx, at(0.24))
    parent:addChild(t, 6)
    local div = OnlineUi.divider(w * 0.78)
    div:setPosition(cx, at(0.32))
    parent:addChild(div, 6)
    return at, w * 0.84
end

function OnlineWifiLayer:ctor(message)
    OnlineUi.chrome(self, 'WI-FI BATTLE', function() online_backToModeMenu() end)
    self._code = ''

    local pw = (PANEL_TOP - PANEL_BOT) * PANEL_ASPECT
    local leftX, rightX = display.cx - (pw + PANEL_GAP) / 2, display.cx + (pw + PANEL_GAP) / 2

    -- ninja name row
    local nameCaption = OnlineUi.label('NINJA NAME', nswos.TYPE.caption, nswos.COLORS.muted)
    nameCaption:setAnchorPoint(1, 0.5)
    nameCaption:setPosition(display.cx - u(48), 263)
    self:addChild(nameCaption, 5)
    local nameField
    nameField = OnlineUi.addEditBox(self, 5, display.cx + u(42), 263, 144, 'Player', 12, function(text)
        online.setPlayerName(text)
        nameField.setText(online.playerName())
    end)
    nameField.setText(online.playerName())

    -- CREATE ROOM panel
    local atL, innerW = addPanel(self, leftX, 'online/panel_create', 'CREATE ROOM')
    self._innerW = innerW
    local hint1 = OnlineUi.label('Host a room on this phone', nswos.TYPE.caption, nswos.COLORS.text)
    fitWidth(hint1, hint1:getScale(), innerW)
    hint1:setPosition(leftX, atL(0.44))
    self:addChild(hint1, 6)
    local hint2 = OnlineUi.label('then share the room code', nswos.TYPE.caption, nswos.COLORS.muted)
    fitWidth(hint2, hint2:getScale(), innerW)
    hint2:setPosition(leftX, atL(0.51))
    self:addChild(hint2, 6)
    self._hostStatus = OnlineUi.label('', nswos.TYPE.caption * 0.95, COLOR_ERR)
    self._hostStatus:setPosition(leftX, atL(0.65))
    self._hostStatusScale = self._hostStatus:getScale()
    self:addChild(self._hostStatus, 6)
    local host = OnlineUi.button('HOST', math.min(130, innerW), function() self:hostRoom() end)
    local hostMenu = ui.newMenu({host})
    hostMenu:setPosition(leftX, atL(0.84))
    self:addChild(hostMenu, 6)

    -- JOIN ROOM panel
    local atR = addPanel(self, rightX, 'online/panel_join', 'JOIN ROOM')
    self:buildCodeBoxes(rightX, atR(0.45))
    self._status = OnlineUi.label('', nswos.TYPE.caption * 0.95, nswos.COLORS.muted)
    self._statusScale = self._status:getScale()
    self._status:setPosition(rightX, atR(0.57))
    self:addChild(self._status, 6)

    -- manual host IP row, shown when discovery finds nothing
    local ipInner = innerW - 20 - 4 - 46 - 20
    self._ipField = OnlineUi.addEditBox(self, 6, rightX - innerW / 2 + (ipInner + 20) / 2, atR(0.68), ipInner, 'Host IP', 15, nil)
    self._ipField.setVisible(false)
    local connect = OnlineUi.button('JOIN', 46, function() self:joinByIp() end, 'secondary', 24)
    self._ipMenu = ui.newMenu({connect})
    self._ipMenu:setPosition(rightX + innerW / 2 - 23, atR(0.68))
    self._ipMenu:setVisible(false)
    self:addChild(self._ipMenu, 7)

    local search = OnlineUi.button('SEARCH', math.min(130, innerW), function() self:startSearch() end)
    self._searchMenu = ui.newMenu({search})
    self._searchMenu:setPosition(rightX, atR(0.84))
    self:addChild(self._searchMenu, 6)

    local hint = OnlineUi.label('All phones must be on the same Wi-Fi or mobile hotspot', nswos.TYPE.caption * 0.9, nswos.COLORS.muted)
    hint:setPosition(display.cx, 13)
    self:addChild(hint, 5)

    self:setStatus('Type the code shown on the host', nswos.COLORS.muted)
    if message and message ~= '' then self:showMessage(message) end

    self._transitionDone = false
    self._elapsed = 0
    if self.setNodeEventEnabled then
        self:setNodeEventEnabled(true)
    end
    self:scheduleUpdateWithPriorityLua(function(dt) self:poll(dt) end, 0)
end

-- four letter boxes driven by one sensitive editbox aligned cleanly across the boxes
function OnlineWifiLayer:buildCodeBoxes(cx, y)
    local boxW, boxH, gap = 26, 28, 6
    local rowW = CODE_LEN * boxW + (CODE_LEN - 1) * gap
    local plate = display.newScale9Sprite(nswos.path('online/input_inset'))
    plate:setOpacity(0)
    local edit = CCEditBox:create(CCSize(rowW, boxH), plate)
    edit:setMaxLength(16)
    edit:setFontSize(4)
    edit:setFontColor(ccc3(20, 22, 26))
    edit:setInputMode(kEditBoxInputModeSingleLine)
    edit:setInputFlag(kEditBoxInputFlagSensitive)
    edit:setReturnType(kKeyboardReturnTypeSearch)
    edit:setPosition(cx, y)
    edit:registerScriptEditBoxHandler(function(event)
        if event == 'changed' or event == 'ended' or event == 'return' then
            local raw = edit:getText()
            local code, hadInvalid = sanitizeCode(raw)
            if code ~= raw then edit:setText(code) end
            self:setCode(code, hadInvalid)
            if event == 'return' and #code == CODE_LEN and not self._searching then
                self:startSearch()
            end
        end
    end)
    -- keep the editbox above visual sprites so tapping any box always opens the keyboard
    self:addChild(edit, 8)
    self._codeEdit = edit

    self._codeBoxes = {}
    for i = 1, CODE_LEN do
        local bx = cx - rowW / 2 + boxW / 2 + (i - 1) * (boxW + gap)
        local frame = OnlineUi.darkPanel(boxW, boxH, 235)
        frame:setPosition(bx, y)
        self:addChild(frame, 6)
        local inset = OnlineUi.surface(boxW - 6, boxH - 8, 215)
        inset:setPosition(bx, y)
        self:addChild(inset, 6)
        local ch = OnlineUi.label('', nswos.TYPE.heading * 1.05, nswos.COLORS.text)
        ch:setPosition(bx, y + 0.5)
        self:addChild(ch, 7)
        local under = CCLayerColor:create(ccc4(190, 198, 212, 90), boxW - 12, 2)
        under:setPosition(bx - (boxW - 12) / 2, y - boxH / 2 + 5)
        self:addChild(under, 7)
        self._codeBoxes[i] = {label = ch, line = under}
    end
    self:setCode('', false)
end

function OnlineWifiLayer:setCode(code, hadInvalid)
    local changed = code ~= self._code
    self._code = code
    if changed and self._searching then
        self._searching = false
        if self._searchMenu then self._searchMenu:setEnabled(true) end
    end
    for i, box in ipairs(self._codeBoxes) do
        box.label:setString(string.sub(code, i, i))
        local active = (i == #code + 1)
        box.line:setColor(active and nswos.COLORS.warmGold or ccc3(190, 198, 212))
        box.line:setOpacity(active and 230 or 90)
    end
    if self._status then
        if hadInvalid then
            self:setStatus('Skipped 0 O 1 I L (not used in room codes)', COLOR_ERR)
        elseif changed and #code < CODE_LEN then
            self:setStatus('Type the code shown on the host', nswos.COLORS.muted)
        elseif changed and #code == CODE_LEN then
            self:setStatus('Tap SEARCH to join room ' .. code, nswos.COLORS.text)
        end
    end
end

function OnlineWifiLayer:setStatus(text, color)
    self._status:setString(text)
    self._status:setColor(color or nswos.COLORS.text)
    fitWidth(self._status, self._statusScale, self._innerW)
end

function OnlineWifiLayer:showMessage(text)
    nswos.playUiSfx('error')
    self._hostStatus:setString(text)
    fitWidth(self._hostStatus, self._hostStatusScale, self._innerW)
end

function OnlineWifiLayer:hostRoom()
    self._hostStatus:setString('')
    if online.host(online.playerName()) then
        self:unscheduleUpdate()
        director.replaceSceneWithFade(OnlineUi.newScene(RoomLayer.new()), 0.4)
    else
        self:showMessage('No room opened. Check Wi-Fi/hotspot')
    end
end

function OnlineWifiLayer:startSearch()
    local code = self._code
    if #code < CODE_LEN or not online.join(code, online.playerName()) then
        nswos.playUiSfx('error')
        self:setStatus('4 letters/numbers, no 0 O 1 I L', COLOR_ERR)
        return
    end
    self._searching = true
    self:setStatus('Searching room ' .. code .. '...', COLOR_OK)
    self._searchMenu:setEnabled(false)
end

function OnlineWifiLayer:joinByIp()
    local ip = self._ipField.getText() or ''
    if not online.joinIp(ip, self._code, online.playerName()) then
        nswos.playUiSfx('error')
        self:setStatus('Check the code and the IP', COLOR_ERR)
        return
    end
    self._searching = true
    self:setStatus('Connecting to ' .. ip .. '...', COLOR_OK)
end

function OnlineWifiLayer:onEnterTransitionFinish()
    self._transitionDone = true
end

function OnlineWifiLayer:onExit()
    self:unscheduleUpdate()
end

function OnlineWifiLayer:poll(dt)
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
            self._searching = false
            self:setStatus('Room not found. Try the host IP:', COLOR_ERR)
            self._ipField.setVisible(true)
            self._ipMenu:setVisible(true)
            self._searchMenu:setEnabled(true)
        elseif ev.type == 'rejected' then
            nswos.playUiSfx('error')
            self._searching = false
            self:setStatus(OnlineUi.rejectText(ev.reason), COLOR_ERR)
            self._searchMenu:setEnabled(true)
        end
    end
end
