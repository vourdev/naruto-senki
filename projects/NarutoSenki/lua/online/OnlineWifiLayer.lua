--
-- Online Battle: Wi-Fi Battle lobby. One screen: ninja name on top, a CREATE ROOM panel (host)
-- and a JOIN ROOM panel with the 4-character room code typed into letter boxes; the manual
-- host-IP row appears inside the join panel when discovery finds nothing.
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
    for ch in string.gmatch(up, '.') do
        if string.find(ch, '^[A-Z2-9]$') and ch ~= 'O' and ch ~= 'I' and ch ~= 'L' then
            out[#out + 1] = ch
            if #out == CODE_LEN then break end
        end
    end
    return table.concat(out)
end

local PANEL_W, PANEL_H = 214, 200
local PANEL_Y = 132
local STRIP_H = 70
local COLOR_ERR = ccc3(255, 145, 120)
local COLOR_OK = ccc3(150, 225, 170)

-- art strip cut from an online card (faces band), darkened towards the panel body
local function addArtStrip(parent, z, key, cx, topY, w, h)
    local tex = CCTextureCache:sharedTextureCache():addImage(nswos.path(key))
    if not tex then return end
    local sp = CCSprite:createWithTexture(tex, CCRect(16, 70, 296, 115))
    sp:setScaleX(w / 296)
    sp:setScaleY(h / 115)
    sp:setAnchorPoint(CCPoint(0.5, 1))
    sp:setPosition(cx, topY)
    parent:addChild(sp, z)
    local fade = CCLayerGradient:create(ccc4(20, 18, 20, 0), ccc4(20, 18, 20, 235))
    fade:setContentSize(CCSize(w, h * 0.55))
    fade:setPosition(cx - w / 2, topY - h)
    parent:addChild(fade, z + 1)
end

-- one lobby panel: dark body, art strip and its title; returns the panel's centre x
local function addPanel(parent, cx, key, title)
    local body = OnlineUi.darkPanel(u(PANEL_W), u(PANEL_H), 235)
    body:setPosition(cx, u(PANEL_Y))
    parent:addChild(body, 3)
    local top = u(PANEL_Y + PANEL_H / 2 - 6)
    addArtStrip(parent, 4, key, cx, top, u(PANEL_W - 14), u(STRIP_H))
    local t = OnlineUi.label(title, nswos.TYPE.heading * 0.86, nswos.COLORS.text, nswos.FONT_SERIF)
    t:setPosition(cx, top - u(STRIP_H) + u(9))
    parent:addChild(t, 6)
end

function OnlineWifiLayer:ctor(message)
    OnlineUi.chrome(self, 'WI-FI BATTLE', function() online_backToModeMenu() end)
    self._code = ''

    local leftX, rightX = display.cx - u(PANEL_W / 2 + 7), display.cx + u(PANEL_W / 2 + 7)

    -- ninja name row
    local nameCaption = OnlineUi.label('NINJA NAME', nswos.TYPE.caption, nswos.COLORS.muted)
    nameCaption:setAnchorPoint(1, 0.5)
    nameCaption:setPosition(display.cx - u(48), u(260))
    self:addChild(nameCaption, 5)
    local nameField
    nameField = OnlineUi.addEditBox(self, 5, display.cx + u(42), u(260), 144, 'Player', 12, function(text)
        online.setPlayerName(text)
        nameField.setText(online.playerName())
    end)
    nameField.setText(online.playerName())

    -- CREATE ROOM panel
    addPanel(self, leftX, 'online/card_create', 'CREATE ROOM')
    local hint1 = OnlineUi.label('Host a room on this phone', nswos.TYPE.caption, nswos.COLORS.text)
    hint1:setPosition(leftX, u(130))
    self:addChild(hint1, 6)
    local hint2 = OnlineUi.label('and share the room code', nswos.TYPE.caption, nswos.COLORS.muted)
    hint2:setPosition(leftX, u(114))
    self:addChild(hint2, 6)
    self._hostStatus = OnlineUi.label('', nswos.TYPE.caption * 0.95, COLOR_ERR)
    self._hostStatus:setPosition(leftX, u(88))
    self:addChild(self._hostStatus, 6)
    local host = OnlineUi.button('HOST', 150, function() self:hostRoom() end)
    local hostMenu = ui.newMenu({host})
    hostMenu:setPosition(leftX, u(54))
    self:addChild(hostMenu, 6)

    -- JOIN ROOM panel
    addPanel(self, rightX, 'online/card_join', 'JOIN ROOM')
    self:buildCodeBoxes(rightX, u(136))
    self._status = OnlineUi.label('Enter the code shown on the host phone', nswos.TYPE.caption * 0.95, nswos.COLORS.muted)
    self._status:setPosition(rightX, u(108))
    self:addChild(self._status, 6)

    self._ipField = OnlineUi.addEditBox(self, 6, rightX - u(34), u(84), 110, 'Host IP', 15, nil)
    self._ipField.setVisible(false)
    local connect = OnlineUi.button('CONNECT', 70, function() self:joinByIp() end, 'secondary', 26)
    self._ipMenu = ui.newMenu({connect})
    self._ipMenu:setPosition(rightX + u(66), u(84))
    self._ipMenu:setVisible(false)
    self:addChild(self._ipMenu, 7)

    local search = OnlineUi.button('SEARCH', 150, function() self:startSearch() end)
    self._searchMenu = ui.newMenu({search})
    self._searchMenu:setPosition(rightX, u(54))
    self:addChild(self._searchMenu, 6)

    local hint = OnlineUi.label('All phones must be on the same Wi-Fi or mobile hotspot', nswos.TYPE.caption * 0.9, nswos.COLORS.muted)
    hint:setPosition(display.cx, u(17))
    self:addChild(hint, 5)

    if message and message ~= '' then self:showMessage(message) end

    self._transitionDone = false
    self._elapsed = 0
    if self.setNodeEventEnabled then
        self:setNodeEventEnabled(true)
    end
    self:scheduleUpdateWithPriorityLua(function(dt) self:poll(dt) end, 0)
end

-- four letter boxes driven by one editbox placed under them (taps reach the editbox,
-- the boxes only draw the characters)
function OnlineWifiLayer:buildCodeBoxes(cx, y)
    local boxW, boxH, gap = u(32), u(34), u(8)
    local rowW = CODE_LEN * boxW + (CODE_LEN - 1) * gap
    local plate = display.newScale9Sprite(nswos.path('online/input_inset'))
    local edit = CCEditBox:create(CCSize(rowW, boxH), plate)
    edit:setMaxLength(12)
    edit:setFontSize(4)
    edit:setFontColor(ccc3(20, 18, 20))
    edit:setInputFlag(kEditBoxInputFlagInitialCapsAllCharacters)
    edit:setReturnType(kKeyboardReturnTypeSearch)
    edit:setPosition(cx, y)
    edit:registerScriptEditBoxHandler(function(event)
        if event == 'changed' or event == 'ended' or event == 'return' then
            local code = sanitizeCode(edit:getText())
            if code ~= edit:getText() then edit:setText(code) end
            self:setCode(code, event ~= 'changed')
        end
    end)
    self:addChild(edit, 5)
    self._codeEdit = edit

    self._codeBoxes = {}
    for i = 1, CODE_LEN do
        local bx = cx - rowW / 2 + boxW / 2 + (i - 1) * (boxW + gap)
        local frame = OnlineUi.darkPanel(boxW, boxH, 250)
        frame:setPosition(bx, y)
        self:addChild(frame, 6)
        local ch = OnlineUi.label('', nswos.TYPE.heading * 1.05, nswos.COLORS.gold or nswos.COLORS.text)
        ch:setPosition(bx, y)
        self:addChild(ch, 7)
        local under = CCLayerColor:create(ccc4(190, 198, 212, 90), boxW - u(10), 2)
        under:setPosition(bx - (boxW - u(10)) / 2, y - boxH / 2 + u(5))
        self:addChild(under, 7)
        self._codeBoxes[i] = {label = ch, line = under}
    end
    self:setCode('', false)
end

function OnlineWifiLayer:setCode(code, submitted)
    local changed = code ~= self._code
    self._code = code
    for i, box in ipairs(self._codeBoxes) do
        box.label:setString(string.sub(code, i, i))
        local active = (i == #code + 1)
        box.line:setColor(active and ccc3(255, 205, 120) or ccc3(190, 198, 212))
        box.line:setOpacity(active and 230 or 90)
    end
    if changed and #code < CODE_LEN then
        self:setStatus('Enter the code shown on the host phone', nswos.COLORS.muted)
    end
    if #code == CODE_LEN and (changed or submitted) and not self._searching then
        self:startSearch()
    end
end

function OnlineWifiLayer:setStatus(text, color)
    self._status:setString(text)
    self._status:setColor(color or nswos.COLORS.text)
end

function OnlineWifiLayer:showMessage(text)
    nswos.playUiSfx('error')
    self._hostStatus:setString(text)
end

function OnlineWifiLayer:hostRoom()
    self._hostStatus:setString('')
    if online.host(online.playerName()) then
        self:unscheduleUpdate()
        director.replaceSceneWithFade(OnlineUi.newScene(RoomLayer.new()), 0.4)
    else
        self:showMessage('Could not open a room. Check Wi-Fi or hotspot.')
    end
end

function OnlineWifiLayer:startSearch()
    local code = self._code
    if #code < CODE_LEN or not online.join(code, online.playerName()) then
        nswos.playUiSfx('error')
        self:setStatus('Code must be 4 letters/numbers (no 0, O, 1, I, L)', COLOR_ERR)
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
        self:setStatus('Check the code and the IP address', COLOR_ERR)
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
            self:setStatus('Room not found. Same Wi-Fi? Try the host IP:', COLOR_ERR)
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
