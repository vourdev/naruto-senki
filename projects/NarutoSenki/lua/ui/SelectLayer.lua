--
-- SelectLayer
--
local u = nswos.u

function SelectLayer:init()
    log('Initial SelectLayer...')

    self.mode = _G.mode
    _G.currentSelectLayer = self
    self.enableCustomSelect = _G.enableCustomSelect

    self.is1v1Mode = (self.mode == GameMode.OneVsOne)
    self.is2v2Mode = (self.mode == GameMode.Deathmatch)
    self.is3v3Mode = (self.mode == GameMode.Classic or self.mode == GameMode.RandomDeathmatch)
    self.is4v4Mode = (self.mode == GameMode.FourVsFour or self.mode == GameMode.HardCore_4Vs4)
    self.isMusouMode = (self.mode == GameMode.Musou)

    if self.mode == GameMode.Clone or self.mode == GameMode.Training or self.mode == GameMode.Boss or self.isMusouMode then
        self.enableCustomSelect = false
    elseif self.is1v1Mode or self.is2v2Mode or self.is3v3Mode or self.is4v4Mode then
        self.enableCustomSelect = true
    end
    self.enableHardCore = false

    self.pageNum = (ns.RosterPages and #ns.RosterPages) or 5
    self._isStartingGame = false
    -- Per-screen state always starts clean (a reused Lua object once kept _isLeaving = true from
    -- the previous select screen, so Back did nothing, and a dangling cursor broke init)
    self._isLeaving = false
    self._mapSelectLayer = nil
    self._selectImg = nil
    self._comHalfImage = nil
    self._heroHalfImage = nil
    self._heroName = nil
    self._circleAnimating = false
    self._swiping = false
    self._pickStack = {} -- confirmed select buttons in pick order (player, com1, com2, com3), for undo

    self._comLabel1 = nil
    self._comLabel2 = nil
    self._comLabel3 = nil
    self._com1Select = nil
    self._com2Select = nil
    self._com3Select = nil
    self._comPreviewHero = nil
    self._comPreviewBtn = nil
    self._com1FromPreview = nil

    self._heroName = nil
    self._heroHalfImage = nil

    self.pageLayers = {}
    self.pageButtons = {}

    self._playerSelect = nil
    self.selectHero = nil
    self._skinSelection = {}

    tools.addSprites('UI/HUD.plist')
    tools.registerCustomHeroUISprites()

    -- if CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID then
    -- if not KTools:checkMD5() then
    -- 	SimpleAudioEngine:sharedEngine():stopBackgroundMusic()
    -- 	CCDirector:sharedDirector():end()
    -- 	return false
    -- end
    -- end

    local width, height = display.width, display.height
    self:buildNswosChrome()

    self.currentPage = 1
    local selectNameList = {}
    local selectButtons = {}

    -- 8x3 grid matching basic.lua (left 4 + right 4 squads per page, preserving None slots)
    local perPage = NswosSelect.COLS * NswosSelect.ROWS
    self.pageNum = math.max(1, math.ceil(#ns.CharactersLayout / perPage))

    local cellW, pitch = NswosSelect.cell()
    self._cardHalf = cellW / 2 -- half diagonal of a diamond card (touch area, see cardAt)
    local colX = NswosSelect.colX
    local row0Y = (self.enableCustomSelect and not self.is1v1Mode) and u(152) or u(188)
    local gridLeft, gridRight = colX(0) - cellW / 2, colX(NswosSelect.COLS - 1) + cellW / 2
    local gridTop, gridBottom = row0Y + cellW / 2 + 6, row0Y - 2 * pitch - cellW / 2 - 6
    local gridWidth = gridRight - gridLeft

    -- All pages sit side by side on one horizontal strip inside a clipping window around the grid.
    -- Dragging the strip shows the neighbouring page sliding in; releasing snaps to the nearest page.
    self.pageSpacing = gridWidth + 60
    self._gridRect = {x = gridLeft - u(18), y = gridBottom - u(8), w = gridWidth + u(36), h = gridTop - gridBottom + u(16)}
    local clipper = CCClippingNode:create()
    -- the clip window reaches one extra column past each side: cards there are faded to zero by
    -- updateEdgeFade before they touch the clip edge, so no hard box edge shows while dragging
    local clipW = gridWidth + 2 * pitch
    local stencil = CCLayerColor:create(ccc4(255, 255, 255, 255), clipW, self._gridRect.h)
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

    for i = 1, self.pageNum * perPage do
        local charName = ns.CharactersLayout[i] or SelectButton.Char_None
        if charName ~= SelectButton.Char_None then
            selectNameList[#selectNameList + 1] = charName
        end

        local idx = i - 1
        local Column = idx % NswosSelect.COLS
        local Row = toint((idx % perPage) / NswosSelect.COLS)
        local Page = toint(idx / perPage)

        local select_btn = NswosSelect.createButton(charName)
        select_btn._selectLayer = self
        select_btn._charName = charName
        select_btn:setPosition(CCPoint(colX(Column), row0Y - (pitch * Row)))
        if charName == SelectButton.Char_None then
            select_btn:setTouchEnabled(false)
            select_btn:setOpacity(170)
        end

        select_btn._page = Page + 1
        self.pageLayers[Page + 1]:addWidget(select_btn)

        selectButtons[#selectButtons + 1] = select_btn
    end

    -- Page arrows beside the grid, symmetric around display.cx
    self.pageButtons = {}
    local arrowOffset = (gridRight - display.cx) + u(16)
    self:buildPageArrows(display.cx - arrowOffset, display.cx + arrowOffset, row0Y - pitch)

    local swipeLayer = CCLayer:create()
    swipeLayer:setTouchEnabled(true)
    -- runs before the page TouchGroups and menus, never swallows: buttons still get their touches
    swipeLayer:registerScriptTouchHandler(function(event, x, y)
        return self:onSwipeTouch(event, x, y)
    end, false, -129, false)
    self:addChild(swipeLayer, 4)

    self:showPage(1, false)

    self.selectButtons = selectButtons
    self.selectNameList = selectNameList

    -- soft edges: cards fade out as they slide past the outer columns, so the clip window never
    -- shows a hard box edge while the list is dragged
    self._fadeLeft, self._fadeRight, self._fadeW = colX(0), colX(NswosSelect.COLS - 1), pitch
    self._lastStripX = nil
    self:scheduleUpdateWithPriorityLua(function() self:updateEdgeFade() end, 0)
    self:setSelectList(table.toCCArray(selectNameList))

    local hero = selectNameList[1]
    if hero then self:showPreview(hero, false) end

    local selectBtn = selectButtons[1]
    self:moveCursor(selectBtn)
    self.selectHero = self:effectiveHero(selectBtn._charName)

    if self.enableCustomSelect then
        if self.is1v1Mode or self.is2v2Mode or self.is3v3Mode or self.is4v4Mode then
            self:initCustomSelectMode()
        end
    end

    -- SKIN + DETAIL + UNDO stacked together in the right corner, low over the COM card, well above the
    -- START brush so it stays clear; then the START brush itself
    local skinBtn = NswosSelect.textButton('SKIN', function() self:onSkinToggle() end)
    self._skinMenu = ui.newMenu({skinBtn})
    self._skinMenu:setPosition(width - u(38), u(182))
    self:addChild(self._skinMenu, 10)
    self:updateSkinButton()

    local skillMenu = ui.newMenu({NswosSelect.textButton('DETAIL', handler(self, SelectLayer.onSkillMenuButtonClick))})
    skillMenu:setPosition(width - u(38), u(152))
    self:addChild(skillMenu, 10)

    local undoMenu = ui.newMenu({NswosSelect.textButton('UNDO', function() self:onUndoSelect() end)})
    undoMenu:setPosition(width - u(38), u(122))
    self:addChild(undoMenu, 10)

    local start = nswos.imageItem('select/start', 0.48, function() self:showMapSelect() end)
    local startMenu = ui.newMenu({start})
    	startMenu:setPosition(width - u(76), u(50))
    local slide = CCMoveBy:create(1, CCPoint(-u(16), 0))
    startMenu:runAction(CCRepeatForever:create(transition.sequence({slide, slide:reverse()})))
    self:addChild(startMenu, 10)

    if save.isBGM() then
        -- same tracks as the reference select screen: 1v1 -> select_onevsone, 4v4 -> select_clone, else select
        local bgm = ns.music.SELECT_MUSIC
        if self.is1v1Mode and ns.music.SELECT_ONEVSONE_MUSIC then
            bgm = ns.music.SELECT_ONEVSONE_MUSIC
        elseif self.is4v4Mode and ns.music.SELECT_CLONE_MUSIC then
            bgm = ns.music.SELECT_CLONE_MUSIC
        end
        audio.playMusic(bgm, true)
    end
end

function SelectLayer:initCustomSelectMode()
    log('Initial Custom Select Mode...')
    if self.is1v1Mode then
        -- 1v1 has no team mate: the COM pick is the opponent, shown on the COM side (no team bar,
        -- which drew a second diamond above the list)
        return
    end
    local slots = (self.is4v4Mode and 3) or (self.is3v3Mode and 2) or 1
    self:buildNswosTeamBar(slots)
end

function SelectLayer:onQuestBtn()
    -- not support
    self:setTip('ComingSoon')
end

function SelectLayer:onRankingButtonClick()
    -- not support
    self:setTip('ComingSoon')
end

function SelectLayer:onSkillMenuButtonClick()
    nswos.playUiSfx('click')
    local scene = CCScene:create()
    local skillLayer = SkillLayer:create(self)
    scene:addChild(skillLayer)

    director.pushScene(scene)
end

function SelectLayer:onPageButtonClick(index)
    if index == self.currentPage then return end
    nswos.playUiSfx('page')
    self:showPage(index, true)
end

-- Only the current page takes touches; while dragging (or sliding) its neighbours are drawn as previews.
-- Off-screen pages must not keep touch enabled: TouchGroup hit-tests ignore the clipping window.
function SelectLayer:refreshPages(sliding)
    for i, pageLayer in ipairs(self.pageLayers) do
        local near = math.abs(i - self.currentPage) <= 1
        pageLayer:setVisible(i == self.currentPage or (sliding and near))
        pageLayer:setTouchEnabled(i == self.currentPage and not sliding)
    end
end

function SelectLayer:showPage(index, animated)
    index = math.max(1, math.min(self.pageNum, index))
    local from = self.currentPage
    self.currentPage = index

    for i, pageBtn in ipairs(self.pageButtons) do
        if i == index then pageBtn:selected() else pageBtn:unselected() end
    end

    if self._pageTitleLabel and ns.RosterPages and ns.RosterPages[index] then
        self._pageTitleLabel:setString(ns.RosterPages[index].title or '')
    end

    local target = CCPoint(-(index - 1) * self.pageSpacing, 0)
    self._pageStrip:stopAllActions()
    if not animated then
        self._pageStrip:setPosition(target)
        self:refreshPages(false)
        return
    end

    -- show every page passed on the way (tab jumps can skip pages)
    for i, pageLayer in ipairs(self.pageLayers) do
        local lo, hi = math.min(from, index) - 1, math.max(from, index) + 1
        if i >= lo and i <= hi then pageLayer:setVisible(true) end
        pageLayer:setTouchEnabled(false)
    end
    self._pageStrip:runAction(transition.sequence({
        CCEaseSineOut:create(CCMoveTo:create(0.25, target)),
        CCCallFunc:create(function() self:refreshPages(false) end)
    }))
end

function SelectLayer:onSwipeTouch(event, x, y)
    local r = self._gridRect
    if event == 'began' then
        if self._mapSelectLayer or x < r.x or x > r.x + r.w or y < r.y or y > r.y + r.h then
            return false
        end
        self._swipeStartX = x
        self._swipeBaseX = -(self.currentPage - 1) * self.pageSpacing
        self._swiping = false
        self._swipeConsumed = false
        return true
    end

    local dx = x - (self._swipeStartX or x)
    if event == 'moved' then
        if not self._swiping and math.abs(dx) > u(6) then
            self._swiping = true
            self._swipeConsumed = true -- the card under the finger must not be clicked on release
            self._pageStrip:stopAllActions()
            self:refreshPages(true)
        end
        if self._swiping then
            -- rubber band past the first / last page
            if (self.currentPage == 1 and dx > 0) or (self.currentPage == self.pageNum and dx < 0) then
                dx = dx * 0.3
            end
            self._pageStrip:setPositionX(self._swipeBaseX + dx)
        end
    elseif self._swiping then -- ended / cancelled
        self._swiping = false
        local target = self.currentPage
        local threshold = math.min(u(36), self.pageSpacing * 0.12)
        if dx < -threshold then
            target = target + 1
        elseif dx > threshold then
            target = target - 1
        end
        target = math.max(1, math.min(self.pageNum, target))
        -- a swipe turns the page silently (user E2E, Dec 2026); only arrows / tabs play a sound
        self:showPage(target, true)
    end
    return true
end

-- Card of the current page whose diamond contains the world point `pt` (nil for empty space).
function SelectLayer:cardAt(pt)
    if not pt or not self.selectButtons then return nil end
    local half = self._cardHalf or 0
    for _, btn in ipairs(self.selectButtons) do
        if btn._page == self.currentPage and btn._charName ~= SelectButton.Char_None and btn:getParent() then
            local c = btn:getParent():convertToWorldSpace(CCPoint(btn:getPositionX(), btn:getPositionY()))
            if math.abs(pt.x - c.x) + math.abs(pt.y - c.y) <= half then return btn end
        end
    end
    return nil
end

function SelectLayer:updateEdgeFade()
    if not self._pageStrip or not self.selectButtons then return end
    local stripX = self._pageStrip:getPositionX()
    if stripX == self._lastStripX then return end
    self._lastStripX = stripX
    local function alphaAt(x)
        local excess = math.max(self._fadeLeft - x, x - self._fadeRight, 0)
        return math.floor(255 * math.max(0, 1 - excess / self._fadeW) + 0.5)
    end
    for _, btn in ipairs(self.selectButtons) do
        local x = stripX + (btn._page - 1) * self.pageSpacing + btn:getPositionX()
        btn:setOpacity(alphaAt(x))
    end
    -- the cursor blinks through its own fade actions: hide it once its card has mostly faded
    local cursor = self._selectImg
    if cursor and cursor:getParent() then
        local x = stripX + cursor:getParent():getPositionX() + cursor:getPositionX()
        cursor:setVisible(alphaAt(x) > 90)
    end
end

-- The blinking 1P cursor lives on the page of its card so it slides (and clips) with that page.
function SelectLayer:moveCursor(btn)
    if not btn then return end
    self._lastStripX = nil -- re-run the edge fade for the cursor's new card
    local page = self.pageLayers[btn._page or 1]
    local key = self:nswosCursorKey()
    if self._selectImg and self._selectImg._key ~= key then
        self._selectImg:removeFromParent()
        self._selectImg = nil
    end
    if not self._selectImg then
        self._selectImg = self:createCursor(key)
        page:addChild(self._selectImg, 500)
    elseif self._selectImg:getParent() ~= page then
        self._selectImg:retain()
        self._selectImg:removeFromParentAndCleanup(false)
        page:addChild(self._selectImg, 500)
        self._selectImg:release()
    end
    self._selectImg:setPosition(CCPoint(btn:getPositionX(), btn:getPositionY()))
end

function SelectLayer:effectiveHero(heroId)
    if not heroId or heroId == SelectButton.Char_None or heroId == SelectButton.Char_None2 then
        return heroId
    end
    local base = HeroSkins and HeroSkins.baseOf(heroId) or heroId
    return (self._skinSelection and self._skinSelection[base]) or heroId
end

function SelectLayer:updateSkinButton()
    if self._skinMenu then
        self._skinMenu:setVisible(HeroSkins ~= nil and HeroSkins.forHero(self.selectHero) ~= nil)
    end
end

function SelectLayer:setSkin(heroId, nextSkin, withSfx)
    if not HeroSkins or not heroId or not nextSkin then return end
    local base = HeroSkins.baseOf(heroId)
    if not base or not HeroSkins.forHero(base) then return end
    self._skinSelection[base] = nextSkin
    for _, btn in ipairs(self.selectButtons or {}) do
        if HeroSkins.baseOf(btn._charName) == base then
            NswosSelect.setButtonHero(btn, nextSkin)
            break
        end
    end
    if self.selectHero and HeroSkins.baseOf(self.selectHero) == base then
        self.selectHero = nextSkin
        if not self._playerSelect then
            self:showPreview(nextSkin, withSfx == true)
        elseif not self._com1Select then
            if self.is1v1Mode then
                self._comPreviewHero = nextSkin
                self:showComPreview(nextSkin)
            else
                NswosSelect.setSlotHero(self._comSelector1, nextSkin)
            end
        elseif not self._com2Select then
            NswosSelect.setSlotHero(self._comSelector2, nextSkin)
        elseif not self._com3Select then
            NswosSelect.setSlotHero(self._comSelector3, nextSkin)
        end
    end
    self:updateSkinButton()
end

function SelectLayer:onSkinToggle()
    if not HeroSkins or not self.selectHero then return end
    local base = HeroSkins.baseOf(self.selectHero)
    if not HeroSkins.forHero(base) then return end
    local current = self._skinSelection[base] or self.selectHero
    local nextSkin = HeroSkins.nextSkin(base, current)
    nswos.playUiSfx('click')
    self:setSkin(base, nextSkin, true)
end

function SelectLayer:updatePreviewLabel(heroId)
    self:showPreview(self:effectiveHero(heroId), false)
end

function SelectLayer:setSelected(btn)
    if self._selectImg then self:moveCursor(btn) end

    if not self.enableCustomSelect and self._playerSelect then return end
    if self:noComSelect() then return end

    local heroId = self:effectiveHero(btn._charName)
    self.selectHero = heroId
    self:updateSkinButton()

    local fd = CCFadeOut:create(1.0)
    local seq = CCRepeatForever:create(transition.sequence({fd, fd:reverse()}))

    if not self._playerSelect then
        local animated = btn._clickTime < 2
        if btn._clickTime >= 2 then
            self:setSelectHero(heroId)
            self._playerSelect = self.selectHero
            table.insert(self._pickStack, btn)
            btn._clickTime = 0
            self:moveCursor(btn) -- custom select: the cursor turns into the green COM brackets

            if not self.enableCustomSelect then
                if self._selectImg then
                    self._selectImg:removeFromParent()
                    self._selectImg = nil
                end
            else
                if self._comLabel1 then
                    self._comLabel1:runAction(seq)
                end
            end
        end

        self:showPreview(heroId, animated)
    elseif not self._com1Select then
        if self.is1v1Mode then
            self:showComPreview(self.selectHero)
        else
            NswosSelect.setSlotHero(self._comSelector1, self.selectHero)
        end

        if btn._clickTime >= 2 then
            self._com1Select = self.selectHero
            self._comPreviewHero = nil
            self._comPreviewBtn = nil
            self._com1FromPreview = nil
            self:setCom1Select(self._com1Select)
            table.insert(self._pickStack, btn)
            btn._clickTime = 0

            NswosSelect.setComLabel(self._comLabel1, true)

            if self.is1v1Mode or self.is2v2Mode then
                if self._selectImg then
                    self._selectImg:removeFromParent()
                    self._selectImg = nil
                end
            elseif (self.is3v3Mode or self.is4v4Mode) and self._comLabel2 then
                self._comLabel2:runAction(seq)
            end
        elseif self.is1v1Mode then
            self._comPreviewHero = self.selectHero
            self._comPreviewBtn = btn
        end
    elseif not self._com2Select then
        NswosSelect.setSlotHero(self._comSelector2, self.selectHero)

        if btn._clickTime >= 2 then
            self._com2Select = self.selectHero
            self:setCom2Select(self._com2Select)
            table.insert(self._pickStack, btn)
            btn._clickTime = 0

            NswosSelect.setComLabel(self._comLabel2, true)

            if self.is3v3Mode then
                if self._selectImg then
                    self._selectImg:removeFromParent()
                    self._selectImg = nil
                end
            elseif self.is4v4Mode and self._comLabel3 then
                self._comLabel3:runAction(seq)
            end
        end
    elseif not self._com3Select then
        NswosSelect.setSlotHero(self._comSelector3, self.selectHero)

        if btn._clickTime >= 2 then
            self._com3Select = self.selectHero
            self:setCom3Select(self._com3Select)
            table.insert(self._pickStack, btn)
            btn._clickTime = 0

            NswosSelect.setComLabel(self._comLabel3, true)

            if self._selectImg then
                self._selectImg:removeFromParent()
                self._selectImg = nil
            end
        end
    end
end

function SelectLayer:noComSelect()
    if not self.enableCustomSelect then
        return self._playerSelect
    end
    if self.is4v4Mode then
        return self._com3Select
    elseif self.is3v3Mode then
        return self._com2Select
    elseif self.is1v1Mode or self.is2v2Mode then
        return self._com1Select
    else
        return self._playerSelect
    end
end

function SelectLayer:onUndoSelect()
    -- Undo the latest confirmed pick: player first, then com1..com3 (latest first).
    local slot
    if self._com3Select then
        slot = 3
    elseif self._com2Select then
        slot = 2
    elseif self._com1Select then
        slot = 1
    elseif self._playerSelect then
        slot = 0
    else
        return
    end
    audio.stopAllSounds()
    nswos.playUiSfx('cancel')

    self._comPreviewHero = nil
    local previewBtn = self._comPreviewBtn
    self._comPreviewBtn = nil

    if slot == 0 then
        self._playerSelect = nil
        self:setSelectHero('')
    else
        self['_com' .. slot .. 'Select'] = nil
        self['setCom' .. slot .. 'Select'](self, '')
    end

    -- give the card back: drop the grey "selected" mask and make it pickable again
    -- (mirror-picked or preview-promoted cards keep 1P's lock intact)
    local btn
    for _, b in ipairs(self.selectButtons or {}) do b._clickTime = 0 end
    if slot == 1 and self._com1FromPreview then
        self._com1FromPreview = nil
        btn = previewBtn or self.selectButtons[1]
    else
        btn = table.remove(self._pickStack)
        if btn then
            local stillPicked = false
            for _, picked in ipairs(self._pickStack) do
                if picked == btn then
                    stillPicked = true
                    break
                end
            end
            btn:unpick(stillPicked)
        else
            btn = self.selectButtons[1] -- player pick made implicitly by Start
        end
    end

    self:refreshTeamSlots()
    self:moveCursor(btn)
    if btn._page and btn._page ~= self.currentPage then self:showPage(btn._page, true) end
    self.selectHero = self:effectiveHero(btn._charName)
    if not self._playerSelect then
        self:updatePreviewLabel(btn._charName)
    end
    self:updateSkinButton()
end

-- Team bar (custom 3v3 / 4v4): confirmed slots show their hero, every other slot goes back to "?"
-- (this also clears the hover preview of a slot that was never confirmed).
function SelectLayer:refreshTeamSlots()
    if self.is1v1Mode then self:showComPreview(self._com1Select) end
    for n = 1, 3 do
        local picked = self['_com' .. n .. 'Select']
        NswosSelect.setSlotHero(self['_comSelector' .. n], picked)
        NswosSelect.setComLabel(self['_comLabel' .. n], picked ~= nil)
    end
    -- blinking indicator on active waiting slot
    if self.enableCustomSelect and self._playerSelect then
        local fd = CCFadeOut:create(1.0)
        local seq = CCRepeatForever:create(transition.sequence({fd, fd:reverse()}))
        if not self._com1Select and self._comLabel1 then
            self._comLabel1:runAction(seq)
        elseif not self._com2Select and self._comLabel2 then
            self._comLabel2:runAction(seq)
        elseif not self._com3Select and self._comLabel3 then
            self._comLabel3:runAction(seq)
        end
    end
end

function SelectLayer:showMapSelect()
    if self._mapSelectLayer then return end

    if not self._playerSelect and self.selectHero then
        self:setSelectHero(self.selectHero)
        self._playerSelect = self.selectHero
    end

    if self.is1v1Mode and self._playerSelect and not self._com1Select and self._comPreviewHero then
        self._com1Select = self._comPreviewHero
        self:setCom1Select(self._comPreviewHero)
        self._comPreviewHero = nil
        self._com1FromPreview = true
    end

    nswos.playUiSfx('popup_open')

    -- Reuse the shared stage select overlay (NswosStageSelect.lua)
    self._mapSelectLayer = NswosStageSelect.create({
        parent = self,
        initialMapId = 1,
        showBack = true,
        zOrder = 1000,
        onSelect = function(mapId)
            self:setSelectMap(mapId)
        end,
        onCancel = function()
            audio.stopAllSounds()
            if self._mapSelectLayer then
                self._mapSelectLayer:removeFromParentAndCleanup(true)
                self._mapSelectLayer = nil
            end
            self:setKeypadEnabled(true)
        end,
        onConfirm = function(mapId, modal)
            if self._isStartingGame then return end
            self._isStartingGame = true
            SelectButton.clearIntroVoice()
            -- Keep the stage screen on top while the scene fades to the loading screen (removing
            -- it first flashed the character select); it only stops taking touches and goes away
            -- with this scene.
            if self._mapSelectLayer then
                self._mapSelectLayer:setTouchEnabled(false)
                self._mapSelectLayer = nil
            end
            self:onGameStart()
        end,
    })
end

function backToModeSelect()
    local layer = _G.currentSelectLayer
    if layer and not tolua.isnull(layer) then
        if layer._isStartingGame or layer._isLeaving then return end
        if layer._mapSelectLayer then
            if layer._mapSelectLayer.isConfirming and layer._mapSelectLayer.isConfirming() then
                layer:setKeypadEnabled(true)
                return
            end
            audio.stopAllSounds()
            nswos.playUiSfx('cancel')
            layer._mapSelectLayer:removeFromParentAndCleanup(true)
            layer._mapSelectLayer = nil
            layer:setKeypadEnabled(true) -- C++ keyBackClicked disabled it before calling us
            return
        end
        layer._isLeaving = true
        layer:setKeypadEnabled(false)
    end
    log('back to mode select')

    _G.mode = nil
    audio.stopAllSounds()
    audio.stopMusic()
    SelectButton.clearIntroVoice()
    nswos.playUiSfx('cancel')
    local modeScene = CCScene:create()
    local modeLayer = GameModeLayer:create()
    modeScene:addChild(modeLayer)
    director.replaceSceneWithFade(modeScene, 1)
end
