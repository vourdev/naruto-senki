--
-- Online Battle Character Select: reuses the offline diamond roster & preview style so every player
-- picks their own hero and (when players < teamSize*2) the Host picks heroes for all COM slots.
-- 30-second countdown; auto-assigns unpicked slots on timeout and launches LoadLayer on GoBattle.
--
OnlineSelectLayer = class('OnlineSelectLayer', function() return display.newLayer() end)
OnlineSelectLayer.MAX_SLOTS = 8 -- Classes/Online/Proto/Messages.h kMaxSlots (4 VS 4)

local u = nswos.u

function OnlineSelectLayer:ctor()
    self._rev = -1
    self._targetSlot = nil
    self._cursorHero = nil
    self._launching = false
    self._leaving = false
    self._transitionDone = false
    self._elapsed = 0
    if self.setNodeEventEnabled then
        self:setNodeEventEnabled(true)
    end
    self.currentPage = 1
    self.pageLayers = {}
    self.pageButtons = {}

    tools.addSprites('UI/HUD.plist')
    tools.registerCustomHeroUISprites()

    OnlineUi.chrome(self, 'ONLINE SELECT', function()
        if self._launching or self._leaving then return end
        self._leaving = true
        self:enableKeypad(false)
        online_backToOnlineMenu('You left the match setup.')
    end, { bg = 'select/bg', shadeAlpha = 64 })

    -- 30s countdown badge top-right
    self._timerLbl = OnlineUi.label('30s', nswos.TYPE.heading, nswos.COLORS.text)
    self._timerLbl:setAnchorPoint(1, 0.5)
    self._timerLbl:setPosition(display.width - u(22), display.height - u(18))
    self:addChild(self._timerLbl, 10)

    -- Target-slot prompt cleanly below divider (no gold tip frame)
    self._targetNote = OnlineUi.label('Picking your hero...', nswos.TYPE.caption, ccc3(130, 215, 240))
    self._targetNote:setPosition(display.cx, display.height - u(49))
    self:addChild(self._targetNote, 5)

    -- Left 1P preview container + Right Konoha/Akatsuki 2-team live assignment list
    local leftX, rightX = NswosSelect.sideCenters()
    self._leftX, self._rightX = leftX, rightX
    self._previewHolder = display.newNode()
    self:addChild(self._previewHolder, 2)
    self._heroName = nil

    -- Right-side live team list (single clean NSWOS dark panel enclosing matte row strips)
    local lineupBg = OnlineUi.darkPanel(u(144), u(204), 220)
    lineupBg:setPosition(rightX, u(168))
    self:addChild(lineupBg, 4)

    local listTitle = OnlineUi.label('LINEUP', nswos.TYPE.caption, nswos.COLORS.muted)
    listTitle:setPosition(rightX, u(259))
    self:addChild(listTitle, 6)
    local listDiv = OnlineUi.divider(u(122))
    listDiv:setPosition(rightX, u(250))
    self:addChild(listDiv, 5)

    self._slotRows = {}
    self._slotMenuItems = {}
    local function makeSlotPlate(alpha)
        local n = display.newNode()
        n:setContentSize(CCSize(u(130), u(14)))
        local sp = OnlineUi.surface(u(130), u(14), alpha)
        sp:setPosition(u(65), u(7))
        n:addChild(sp)
        return n
    end
    local rowMenuItems = {}
    for i = 1, OnlineSelectLayer.MAX_SLOTS do
        local y = u(238) - (i - 1) * u(16.5)
        local item = CCMenuItemSprite:create(
            makeSlotPlate(135),
            makeSlotPlate(205)
        )
        local rowIdx = i
        item:registerScriptTapHandler(function() self:onSlotRowClicked(rowIdx) end)
        item:setPosition(rightX, y)
        rowMenuItems[#rowMenuItems + 1] = item
        self._slotMenuItems[i] = item

        local lbl = OnlineUi.label('', nswos.TYPE.caption * 0.78, nswos.COLORS.text)
        lbl:setAnchorPoint(0, 0.5)
        lbl:setPosition(rightX - u(60), y)
        self:addChild(lbl, 7)

        local st = OnlineUi.label('', nswos.TYPE.caption * 0.72, nswos.COLORS.muted)
        st:setAnchorPoint(1, 0.5)
        st:setPosition(rightX + u(60), y)
        self:addChild(st, 7)

        self._slotRows[i] = {lbl = lbl, st = st, item = item}
    end
    local slotMenu = ui.newMenu(rowMenuItems)
    slotMenu:setPosition(0, 0)
    self:addChild(slotMenu, 5)

    -- Center 8x3 paged diamond hero grid matching basic.lua squads
    local perPage = NswosSelect.COLS * NswosSelect.ROWS
    self.pageNum = math.max(1, math.ceil(#ns.CharactersLayout / perPage))
    local cellW, pitch = NswosSelect.cell()
    local colX = NswosSelect.colX
    local row0Y = u(196)
    local gridLeft, gridRight = colX(0) - cellW / 2, colX(NswosSelect.COLS - 1) + cellW / 2
    local gridTop, gridBottom = row0Y + cellW / 2 + 6, row0Y - 2 * pitch - cellW / 2 - 6
    local gridWidth = gridRight - gridLeft
    self.pageSpacing = gridWidth + 60
    self._gridRect = {x = gridLeft - u(18), y = gridBottom - u(8), w = gridWidth + u(36), h = gridTop - gridBottom + u(16)}

    local clipper = CCClippingNode:create()
    local stencil = CCLayerColor:create(ccc4(255, 255, 255, 255), gridWidth + 2 * pitch, self._gridRect.h)
    stencil:setPosition(gridLeft - pitch, self._gridRect.y)
    clipper:setStencil(stencil)
    self:addChild(clipper, 5)
    self._pageStrip = CCNode:create()
    clipper:addChild(self._pageStrip)

    for i = 1, self.pageNum do
        local pageLayer = TouchGroup:create()
        pageLayer:setPosition((i - 1) * self.pageSpacing, 0)
        self._pageStrip:addChild(pageLayer)
        table.insert(self.pageLayers, pageLayer)
    end

    self._cardButtons = {}
    for i = 1, self.pageNum * perPage do
        local charName = ns.CharactersLayout[i] or SelectButton.Char_None
        local idx = i - 1
        local col = idx % NswosSelect.COLS
        local row = toint((idx % perPage) / NswosSelect.COLS)
        local page = toint(idx / perPage) + 1

        local btn = NswosSelect.createButton(charName)
        btn._charName = charName
        btn._page = page
        btn._clickTime = 0
        btn:setPosition(CCPoint(colX(col), row0Y - pitch * row))
        if charName == SelectButton.Char_None then
            btn:setTouchEnabled(false)
            btn:setOpacity(170)
        else
            btn:addTouchEventListener(function(_, evType)
                if evType == TOUCH_EVENT_ENDED then
                    self:onCardTapped(btn)
                end
            end)
        end
        self.pageLayers[page]:addWidget(btn)
        self._cardButtons[#self._cardButtons + 1] = btn
    end

    local arrowOffset = (gridRight - display.cx) + u(16)
    local arrowY = row0Y - pitch
    local arrowL = nswos.imageItem('select/arrow_l', 0.068, function()
        nswos.playUiSfx('page')
        local t = self.currentPage - 1
        if t < 1 then t = self.pageNum end
        self:showPage(t, true)
    end)
    local arrowR = nswos.imageItem('select/arrow_r', 0.068, function()
        nswos.playUiSfx('page')
        local t = self.currentPage + 1
        if t > self.pageNum then t = 1 end
        self:showPage(t, true)
    end)
    local arrows = ui.newMenu({arrowL, arrowR})
    arrowL:setPosition(display.cx - arrowOffset, arrowY)
    arrowR:setPosition(display.cx + arrowOffset, arrowY)
    arrows:setPosition(0, 0)
    self:addChild(arrows, 10)

    self._cursor = nswos.sprite('select/1p_select', NswosSelect.CURSOR_SCALE)
    self._cursor:setVisible(false)
    self.pageLayers[1]:addChild(self._cursor, 500)

    self:showPage(1, false)

    -- Bottom action buttons: PICK HERO + READY (plus RANDOM PICK when host has COM slots)
    self._pickBtn = OnlineUi.button('PICK HERO', 108, function()
        if self._cursorHero then self:assignHero(self._cursorHero) end
    end, 'secondary', 26)
    self._readyBtn = OnlineUi.button('', 112, function() self:onReadyClick() end, 'primary', 26)
    local rbSz = self._readyBtn:getContentSize()
    self._readyLbl = OnlineUi.label('READY', nswos.TYPE.button * 0.92, ccc3(252, 246, 232))
    self._readyLbl:setPosition(rbSz.width * 0.5, rbSz.height * 0.5 + 0.5)
    self._readyBtn:addChild(self._readyLbl, 5)
    self._randomPickBtn = OnlineUi.button('RANDOM PICK', 112, function() self:onRandomPickClick() end, 'secondary', 26)
    self._actionsMenu = ui.newMenu({self._pickBtn, self._readyBtn, self._randomPickBtn})
    self._actionsMenu:alignItemsHorizontallyWithPadding(u(10))
    self._actionsMenu:setPosition(display.cx, u(24))
    self:addChild(self._actionsMenu, 10)

    local defaultHero
    for _, name in ipairs(ns.CharactersLayout) do
        if name ~= SelectButton.Char_None and name ~= SelectButton.Char_None2 then
            defaultHero = name
            break
        end
    end
    self._skinSelection = {}
    self._skinBtn = OnlineUi.button('SKIN', 72, function() self:onSkinClick() end, 'secondary', 20)
    self._skinMenu = ui.newMenu({self._skinBtn})
    self._skinMenu:setPosition(self._leftX, u(42))
    self:addChild(self._skinMenu, 10)
    self._skinMenu:setVisible(false)

    if defaultHero then self:previewHero(self:effectiveHero(defaultHero)) end

    self:refresh()
    self:onKeypad(function(event)
        local key = (type(event) == 'table' and (event.key or event.name)) or event
        if key == 'back' or key == 'backClicked' then
            if self._launching or self._leaving then return end
            self._leaving = true
            self:enableKeypad(false)
            nswos.playUiSfx('cancel')
            online_backToOnlineMenu('You left the match setup.')
        end
    end)
    self:enableKeypad(true)
    self:scheduleUpdateWithPriorityLua(function(dt) self:poll(dt) end, 0)
end

function OnlineSelectLayer:onEnterTransitionFinish()
    self._transitionDone = true
end

function OnlineSelectLayer:onExit()
    self:unscheduleUpdate()
end

function OnlineSelectLayer:showPage(index, animated)
    index = math.max(1, math.min(self.pageNum, index))
    self.currentPage = index
    for i, layer in ipairs(self.pageLayers) do
        layer:setVisible(i == index or animated)
        layer:setTouchEnabled(i == index)
    end
    local target = CCPoint(-(index - 1) * self.pageSpacing, 0)
    self._pageStrip:stopAllActions()
    if not animated then
        self._pageStrip:setPosition(target)
        for i, layer in ipairs(self.pageLayers) do layer:setVisible(i == index) end
        return
    end
    self._pageStrip:runAction(transition.sequence({
        CCEaseSineOut:create(CCMoveTo:create(0.22, target)),
        CCCallFunc:create(function()
            for i, layer in ipairs(self.pageLayers) do layer:setVisible(i == self.currentPage) end
        end)
    }))
end

function OnlineSelectLayer:effectiveHero(heroId)
    if not heroId or heroId == SelectButton.Char_None or heroId == SelectButton.Char_None2 then
        return heroId
    end
    local base = HeroSkins and HeroSkins.baseOf(heroId) or heroId
    return (self._skinSelection and self._skinSelection[base]) or heroId
end

function OnlineSelectLayer:onSkinClick()
    if not HeroSkins or not self._cursorHero then return end
    local base = HeroSkins.baseOf(self._cursorHero)
    if not HeroSkins.forHero(base) then return end
    local current = self._skinSelection[base] or self._cursorHero
    local nextSkin = HeroSkins.nextSkin(base, current)
    self._skinSelection[base] = nextSkin
    for _, b in ipairs(self._cardButtons or {}) do
        if HeroSkins.baseOf(b._charName) == base then
            NswosSelect.setButtonHero(b, nextSkin)
            break
        end
    end
    nswos.playUiSfx('click')
    self:previewHero(nextSkin)
end

function OnlineSelectLayer:previewHero(hero)
    self._cursorHero = hero
    if self._skinMenu then
        self._skinMenu:setVisible(HeroSkins ~= nil and HeroSkins.forHero(hero) ~= nil)
    end
    self._previewHolder:removeAllChildrenWithCleanup(true)
    local key = 'hero/half/' .. tostring(hero)
    local sp
    if NswosAssets.ratio[key] then
        sp = nswos.sprite(key, 0.34)
        sp:setAnchorPoint(0.5, 0)
        sp:setPosition(self._leftX, -u(18))
    elseif NswosAssets.ratio['hero/half/Naruto'] then
        sp = nswos.sprite('hero/half/Naruto', 0.34)
        sp:setAnchorPoint(0.5, 0)
        sp:setPosition(self._leftX, -u(18))
    end
    if sp then self._previewHolder:addChild(sp) end

    local _, latin = HeroDisplayConfig.resolve(hero)
    latin = (latin or tostring(hero)):lower():gsub("(%a)([%w']*)", function(a, b) return a:upper() .. b end)
    local lbl = CCLabelBMFont:create(latin:gsub(' ', '\n', 1), 'Fonts/nswos_heroname.fnt', 600, 1)
    lbl:setPosition(self._leftX, u(72))
    local base = 0.27 * nswos.K
    local w = lbl:getContentSize().width * base
    if w > 110 then base = base * 110 / w end
    lbl:setScale(base)
    self._previewHolder:addChild(lbl, 6)
end

function OnlineSelectLayer:onCardTapped(btn)
    local charName = btn._charName
    if not charName or charName == SelectButton.Char_None then return end
    for _, b in ipairs(self._cardButtons) do
        if b ~= btn then b._clickTime = 0 end
    end
    btn._clickTime = (btn._clickTime or 0) + 1
    self._cursor:setVisible(true)
    if self._cursor:getParent() ~= self.pageLayers[btn._page] then
        self._cursor:retain()
        self._cursor:removeFromParentAndCleanup(false)
        self.pageLayers[btn._page]:addChild(self._cursor, 500)
        self._cursor:release()
    end
    self._cursor:setPosition(btn:getPositionX(), btn:getPositionY())
    local heroId = self:effectiveHero(charName)
    self:previewHero(heroId)
    nswos.playUiSfx('click')

    if btn._clickTime >= 2 then
        btn._clickTime = 0
        self:assignHero(heroId)
    end
end

function OnlineSelectLayer:onSlotRowClicked(rowIdx)
    local ss = online.selectState()
    if not ss then return end
    local slot = ss.slots[rowIdx]
    if not slot then return end
    if ss.isHost and (slot.isMine or slot.isCom) then
        self._targetSlot = slot.slot
        nswos.playUiSfx('click')
        self:refresh(true)
    end
end

function OnlineSelectLayer:assignHero(charName)
    local ss = online.selectState()
    if not ss then return end
    local target = self._targetSlot
    if target == nil then
        for _, s in ipairs(ss.slots) do
            if s.isMine then target = s.slot break end
        end
    end
    if target == nil then return end
    if online.pickHero(target, charName) then
        nswos.playUiSfx('confirm')
        self._targetSlot = nil -- auto-advance to next unpicked slot on next refresh
        self:refresh(true)
    else
        nswos.playUiSfx('error')
    end
end

function OnlineSelectLayer:onReadyClick()
    local ss = online.selectState()
    if not ss then return end
    local mine
    for _, s in ipairs(ss.slots) do
        if s.isMine then mine = s break end
    end
    if not mine or mine.hero == '' then
        nswos.playUiSfx('error')
        self._targetNote:setString('Pick your own hero first!')
        return
    end
    if ss.isHost then
        -- Warn host if any COM slot is still empty
        for _, s in ipairs(ss.slots) do
            if s.isCom and s.hero == '' then
                nswos.playUiSfx('error')
                self._targetSlot = s.slot
                self._targetNote:setString('Pick a hero for ' .. s.name .. ' (or tap RANDOM PICK)')
                self:refresh(true)
                return
            end
        end
    end
    nswos.playUiSfx('confirm')
    online.setReady(not mine.ready)
end

function OnlineSelectLayer:onRandomPickClick()
    local ss = online.selectState()
    if not ss or not ss.isHost then return end
    if not OnlineSelectLayer._rngSeeded then
        math.randomseed(os.time() + math.floor(os.clock() * 1000))
        OnlineSelectLayer._rngSeeded = true
    end

    local emptyComs = {}
    local allComs = {}
    local targetedCom
    for _, s in ipairs(ss.slots) do
        if s.isCom then
            allComs[#allComs + 1] = s
            if s.hero == '' then emptyComs[#emptyComs + 1] = s end
            if s.slot == self._targetSlot then targetedCom = s end
        end
    end
    if #allComs == 0 then return end

    local targets
    if #emptyComs > 0 then
        targets = emptyComs
    elseif targetedCom then
        targets = {targetedCom}
    else
        targets = allComs
    end

    local replacing = {}
    for _, s in ipairs(targets) do replacing[s.slot] = true end
    local used = {}
    for _, s in ipairs(ss.slots) do
        if s.hero ~= '' and not replacing[s.slot] then
            used[s.hero] = true
            if HeroSkins then used[HeroSkins.baseOf(s.hero)] = true end
        end
    end

    local pool = {}
    for _, name in ipairs(ns.CharactersLayout) do
        local base = HeroSkins and HeroSkins.baseOf(name) or name
        if name ~= SelectButton.Char_None and name ~= SelectButton.Char_None2 and not used[name] and not used[base] then
            pool[#pool + 1] = name
        end
    end
    for i = #pool, 2, -1 do
        local j = math.random(i)
        pool[i], pool[j] = pool[j], pool[i]
    end

    local lastHero
    for idx, s in ipairs(targets) do
        local h = pool[idx]
        if h and online.pickHero(s.slot, h) then
            lastHero = h
        end
    end
    if lastHero then
        self:previewHero(lastHero)
        if #emptyComs > 0 then self._targetSlot = nil end
        self:refresh(true)
        nswos.playUiSfx('confirm')
    else
        nswos.playUiSfx('error')
    end
end

function OnlineSelectLayer:refresh(force)
    local ss = online.selectState()
    if not ss then return end
    local rem = math.max(0, math.ceil(ss.remaining or 0))
    self._timerLbl:setString(string.format('%ds', rem))
    self._timerLbl:setColor(rem <= 5 and ccc3(255, 110, 90) or nswos.COLORS.gold)

    if not force and ss.rev == self._rev then return end
    self._rev = ss.rev

    -- Determine default target slot (own unpicked slot first; for host then next unpicked COM slot)
    if self._targetSlot == nil then
        for _, s in ipairs(ss.slots) do
            if s.isMine and s.hero == '' then self._targetSlot = s.slot break end
        end
        if self._targetSlot == nil and ss.isHost then
            for _, s in ipairs(ss.slots) do
                if s.isCom and s.hero == '' then self._targetSlot = s.slot break end
            end
        end
        if self._targetSlot == nil then
            for _, s in ipairs(ss.slots) do
                if s.isMine then self._targetSlot = s.slot break end
            end
        end
    end

    local used = {}
    local mine
    local hasComSlots = false
    for i = 1, OnlineSelectLayer.MAX_SLOTS do
        local row = self._slotRows[i]
        local slot = ss.slots[i]
        if slot then
            row.item:setVisible(true)
            row.lbl:setVisible(true)
            row.st:setVisible(true)
            if slot.hero ~= '' then
                used[slot.hero] = true
                if HeroSkins then used[HeroSkins.baseOf(slot.hero)] = true end
            end
            if slot.isMine then mine = slot end
            if slot.isCom then hasComSlots = true end

            local side = (slot.group == 0) and 'K' or 'A'
            local who = slot.isMine and 'YOU' or (slot.isCom and slot.name or slot.name)
            if #who > 7 then who = string.sub(who, 1, 7) end
            row.lbl:setString(string.format('[%s] %s', side, who))
            row.lbl:setColor(slot.group == 0 and ccc3(120, 220, 150) or ccc3(255, 130, 115))

            local htxt = (slot.hero ~= '') and slot.hero or '---'
            if #htxt > 10 then htxt = string.sub(htxt, 1, 9) .. '.' end
            if slot.ready and slot.hero ~= '' then htxt = htxt .. ' [R]' end
            row.st:setString(htxt)
            row.st:setColor((slot.slot == self._targetSlot) and ccc3(130, 215, 240) or ccc3(235, 230, 220))
            row.item:setColor((slot.slot == self._targetSlot) and ccc3(165, 225, 250) or ccc3(255, 255, 255))
        else
            row.item:setVisible(false)
            row.lbl:setVisible(false)
            row.st:setVisible(false)
        end
    end

    for _, b in ipairs(self._cardButtons) do
        local base = HeroSkins and HeroSkins.baseOf(b._charName) or b._charName
        local taken = (used[b._charName] == true) or (used[base] == true)
        b:setColor(taken and ccc3(110, 110, 110) or ccc3(255, 255, 255))
        b:setOpacity(taken and 160 or 255)
    end

    local showRandom = ss.isHost and hasComSlots
    self._randomPickBtn:setVisible(showRandom)
    if showRandom then
        self._actionsMenu:alignItemsHorizontallyWithPadding(u(10))
    else
        self._pickBtn:setPosition(-u(60), 0)
        self._readyBtn:setPosition(u(60), 0)
    end
    if mine and self._readyLbl then
        self._readyLbl:setString(mine.ready and 'UNREADY' or 'READY')
    end
    for _, s in ipairs(ss.slots) do
        if s.slot == self._targetSlot then
            if s.isCom then
                self._targetNote:setString('PICK COM: ' .. s.name .. ' (tap card or RANDOM PICK)')
            elseif s.isMine then
                self._targetNote:setString(s.hero == '' and 'Pick YOUR hero (double-tap card)' or 'Tap READY when set (or pick COM slots)')
            end
            break
        end
    end
end

function OnlineSelectLayer:poll(dt)
    self._elapsed = (self._elapsed or 0) + (dt or 0.016)
    self:refresh(false)
    if self._launching or (not self._transitionDone and self._elapsed < 1.50) or (online.isTransitioning and online.isTransitioning()) then return end
    -- handle the whole batch first: a goBattle must not swallow a hostLost/kicked behind it
    local lost = false
    local launch = false
    for _, ev in ipairs(online.poll()) do
        if ev.type == 'hostLost' or ev.type == 'kicked' then
            lost = true
        elseif ev.type == 'goBattle' then
            launch = true
        end
    end
    if lost then
        online_backToOnlineMenu(online.exitMessage() or 'Connection to the room was lost.')
        return
    end
    if launch or online.hasGoBattle() then
        self._launching = true
        self:enableKeypad(false)
        self:unscheduleUpdate()
        online.launchBattle()
        return
    end
    if not online.active() then
        online_backToOnlineMenu(online.exitMessage() or 'Connection to the room was lost.')
        return
    end
end
