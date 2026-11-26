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
    self._pickStack = {} -- confirmed select buttons in pick order (player, com1, com2, com3), for undo

    self._comLabel1 = nil
    self._comLabel2 = nil
    self._comLabel3 = nil
    self._com1Select = nil
    self._com2Select = nil
    self._com3Select = nil

    self._heroName = nil
    self._heroHalfImage = nil

    self.pageLayers = {}
    self.pageButtons = {}

    self._playerSelect = nil
    self.selectHero = nil

    tools.addSprites('Record.plist', 'Record2.plist', 'Select.plist',
                     'UI.plist', 'Report.plist', 'Ougis.plist', 'Ougis2.plist',
                     'Map.plist', 'Gears.plist')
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

    -- NSWOS grid (Ninja Legends SelectLayer.lua, 3v3 screen): heroes in roster order without
    -- empty slots or group labels, 7 columns x 3 rows per page, 46-unit pitch
    local charactersList = {}
    for _, name in ipairs(ns.CharactersLayout) do
        if name ~= SelectButton.Char_None then charactersList[#charactersList + 1] = name end
    end
    local perPage = 21
    self.pageNum = math.max(1, math.ceil(#charactersList / perPage))

    local cellW = NswosSelect.cell()
    local pitch = u(46)
    local function colX(col) return display.cx - u(161.5) + col * pitch end
    local row0Y = u(136)
    local gridLeft, gridRight = colX(0) - cellW / 2, colX(6) + cellW / 2
    local gridTop, gridBottom = row0Y + cellW / 2 + 6, row0Y - 2 * pitch - cellW / 2 - 6
    local gridWidth = gridRight - gridLeft

    -- All pages sit side by side on one horizontal strip inside a clipping window around the grid.
    -- Dragging the strip shows the neighbouring page sliding in; releasing snaps to the nearest page.
    self.pageSpacing = gridWidth + 60
    self._gridRect = {x = gridLeft - 10, y = gridBottom, w = gridWidth + 20, h = gridTop - gridBottom}
    local clipper = CCClippingNode:create()
    local stencil = CCLayerColor:create(ccc4(255, 255, 255, 255), self._gridRect.w, self._gridRect.h)
    stencil:setPosition(self._gridRect.x, self._gridRect.y)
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
        local charName = charactersList[i] or SelectButton.Char_None

        selectNameList[#selectNameList + 1] = charName

        local idx = i - 1
        local Column = idx % 7
        local Row = toint((idx % perPage) / 7)
        local Page = toint(idx / perPage)

        local select_btn = NswosSelect.createButton(charName)
        select_btn._selectLayer = self
        select_btn._charName = charName
        select_btn:setPosition(CCPoint(colX(Column), row0Y - (pitch * Row)))

        select_btn._page = Page + 1
        self.pageLayers[Page + 1]:addWidget(select_btn)

        selectButtons[#selectButtons + 1] = select_btn
    end

    -- NSWOS page arrows beside the grid (the old 1..4 / EXTRA tabs are gone)
    self.pageButtons = {}
    self:buildPageArrows(self._gridRect.x - 8, self._gridRect.x + self._gridRect.w + 8, row0Y - pitch)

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
    self:setSelectList(table.toCCArray(selectNameList))

    local hero = selectNameList[1]
    if hero then self:showPreview(hero, false) end

    local selectBtn = selectButtons[1]
    self:moveCursor(selectBtn)
    self.selectHero = selectBtn._charName

    if self.enableCustomSelect then
        if self.is1v1Mode or self.is2v2Mode or self.is3v3Mode or self.is4v4Mode then
            self:initCustomSelectMode()
        end
    end

    -- SKILL / UNDO (BlackSoul features, NSWOS text buttons) and the NSWOS START brush
    local sideMenu = ui.newMenu({
        NswosSelect.textButton('SKILL', handler(self, SelectLayer.onSkillMenuButtonClick)),
        NswosSelect.textButton('UNDO', function() self:onUndoSelect() end),
    })
    sideMenu:alignItemsVerticallyWithPadding(6)
    sideMenu:setPosition(width - 52, 150)
    self:addChild(sideMenu, 10)

    local start = nswos.imageItem('select/start', 0.48, function() self:showMapSelect() end)
    local startMenu = ui.newMenu({start})
    startMenu:setPosition(width - 86, 42)
    local slide = CCMoveBy:create(1, CCPoint(-u(20), 0))
    startMenu:runAction(CCRepeatForever:create(transition.sequence({slide, slide:reverse()})))
    self:addChild(startMenu, 10)

    if save.isBGM() then audio.playMusic(ns.music.SELECT_MUSIC, true) end
end

function SelectLayer:initCustomSelectMode()
    log('Initial Custom Select Mode...')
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
    local scene = CCScene:create()
    local skillLayer = SkillLayer:create(self)
    scene:addChild(skillLayer)

    director.pushScene(scene)
end

function SelectLayer:onPageButtonClick(index)
    if index == self.currentPage then return end
    audio.playSound(ns.menu.SELECT_SOUND)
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
        if not self._swiping and math.abs(dx) > 10 then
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
        if dx < -self.pageSpacing * 0.2 then
            target = target + 1
        elseif dx > self.pageSpacing * 0.2 then
            target = target - 1
        end
        target = math.max(1, math.min(self.pageNum, target))
        if target ~= self.currentPage then audio.playSound(ns.menu.SELECT_SOUND) end
        self:showPage(target, true)
    end
    return true
end

-- The blinking 1P cursor lives on the page of its card so it slides (and clips) with that page.
function SelectLayer:moveCursor(btn)
    if not btn then return end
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

function SelectLayer:updatePreviewLabel(heroId)
    self:showPreview(heroId, false)
end

function SelectLayer:setSelected(btn)
    if self._selectImg then self:moveCursor(btn) end

    if not self.enableCustomSelect and self._playerSelect then return end

    self.selectHero = btn._charName

    local fd = CCFadeOut:create(1.0)
    local seq = CCRepeatForever:create(transition.sequence({fd, fd:reverse()}))

    if not self._playerSelect then
        if btn._clickTime >= 2 then
            self:setSelectHero(btn._charName)
            self._playerSelect = self.selectHero
            table.insert(self._pickStack, btn)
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

        self:showPreview(btn._charName, btn._clickTime < 2)
    elseif not self._com1Select then
        NswosSelect.setSlotHero(self._comSelector1, self.selectHero)

        if btn._clickTime >= 2 then
            self._com1Select = self.selectHero
            self:setCom1Select(self._com1Select)
            table.insert(self._pickStack, btn)

            NswosSelect.setComLabel(self._comLabel1, true)

            if self.is1v1Mode or self.is2v2Mode then
                if self._selectImg then
                    self._selectImg:removeFromParent()
                    self._selectImg = nil
                end
            elseif (self.is3v3Mode or self.is4v4Mode) and self._comLabel2 then
                self._comLabel2:runAction(seq)
            end
        end
    elseif not self._com2Select then
        NswosSelect.setSlotHero(self._comSelector2, self.selectHero)

        if btn._clickTime >= 2 then
            self._com2Select = self.selectHero
            self:setCom2Select(self._com2Select)
            table.insert(self._pickStack, btn)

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
    audio.playSound('Audio/Menu/cancel.ogg')

    if slot == 0 then
        self._playerSelect = nil
        self:setSelectHero('')
    else
        self['_com' .. slot .. 'Select'] = nil
        self['setCom' .. slot .. 'Select'](self, '')
    end

    -- give the card back: drop the grey "selected" mask and make it pickable again
    local btn = table.remove(self._pickStack)
    for _, b in ipairs(self.selectButtons or {}) do b._clickTime = 0 end
    if btn then
        btn:unpick()
    else
        btn = self.selectButtons[1] -- player pick made implicitly by Start
    end

    self:refreshTeamSlots()
    self:moveCursor(btn)
    if btn._page and btn._page ~= self.currentPage then self:showPage(btn._page, true) end
    self.selectHero = btn._charName
    self:updatePreviewLabel(btn._charName)
end

-- Team bar (custom 3v3 / 4v4): confirmed slots show their hero, every other slot goes back to "?"
-- (this also clears the hover preview of a slot that was never confirmed).
function SelectLayer:refreshTeamSlots()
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

    audio.playSound(ns.menu.SELECT_SOUND)

    -- NSWOS stage select: big preview, name bar between two toad statues, 10 x 4 icon grid,
    -- "Select Stage" brush title, bamboo on both sides. Tap an icon to preview it, tap the
    -- previewed icon again to stamp the paw seal and start the battle.
    local width, height = display.width, display.height
    local layer = CCLayer:create()
    layer:setTouchEnabled(true)
    layer:registerScriptTouchHandler(function(event, x, y)
        return true -- swallow touches behind stage modal
    end, false, -190, true)
    self:addChild(layer, 1000)
    self._mapSelectLayer = layer

    local mapNames = {
        [0]  = "RANDOM STAGE",
        [1]  = "KONOHA FOREST",
        [2]  = "VALLEY OF END",
        [3]  = "RAIN VILLAGE",
        [4]  = "SAND DESERT",
        [5]  = "CHUUNIN ARENA",
        [6]  = "SHINOBI FOREST",
        [7]  = "MAGMA ROOTS",
        [8]  = "RUINED VILLAGE",
        [9]  = "SNOW COUNTRY",
        [10] = "MISTY BRIDGE",
        [11] = "LAVA CAVERN",
        [12] = "TENCHI BRIDGE",
        [13] = "CLOUD PEAK",
        [14] = "MOON NIGHT",
        [15] = "SACRED TREE",
        [16] = "DESTROYED LEAF",
        [17] = "MOONLIT FOREST",
        [18] = "LAVA FIELD",
        [19] = "HIDDEN FALLS",
        [20] = "LAND OF SNOW",
        [21] = "KAGUYA REALM",
        [22] = "STONE ARENA",
        [23] = "SHINOBI WAR"
    }

    layer:addChild(nswos.cover('map/bg'), -5)

    local leafL = nswos.sprite('map/leaf', 0.42)
    leafL:setAnchorPoint(0, 0.5)
    leafL:setPosition(0, height * 0.58)
    layer:addChild(leafL, 1)
    local leafR = nswos.sprite('map/leaf', 0.42)
    leafR:setFlipX(true)
    leafR:setAnchorPoint(1, 0.5)
    leafR:setPosition(width, height * 0.58)
    layer:addChild(leafR, 1)

    -- grid: 10 columns x 4 rows, scaled down on narrow screens
    local k = math.min(1, (width - 16) / 549)
    local cols, rows = 10, 4
    local pitchX, pitchY = 55 * k, 25 * k
    local iconW, iconH = 53.4 * k, 23.1 * k
    local gridW = pitchX * (cols - 1)
    local gridTopY = 125 * k + 12
    local function cellPos(i)
        local c, r = (i - 1) % cols, math.floor((i - 1) / cols)
        return display.cx - gridW / 2 + c * pitchX, gridTopY - r * pitchY
    end

    -- preview with name bar and toads
    local previewW, previewH = 420 * k, 139 * k
    local previewY = gridTopY + iconH / 2 + 14 * k + previewH / 2
    local nameBar = nswos.sprite('map/name_bg', 0.40)
    nameBar:setScale(nswos.scale('map/name_bg', 0.40) * k * 398 / 361)
    nameBar:setPosition(display.cx, gridTopY + iconH / 2 + 10 * k)
    layer:addChild(nameBar, 4)
    local frogL = nswos.sprite('map/frog1', 0.25)
    frogL:setScale(frogL:getScale() * k)
    frogL:setPosition(display.cx - 214 * k, nameBar:getPositionY() + 3 * k)
    layer:addChild(frogL, 5)
    local frogR = nswos.sprite('map/frog2', 0.25)
    frogR:setScale(frogR:getScale() * k)
    frogR:setPosition(display.cx + 224 * k, nameBar:getPositionY() + 1 * k)
    layer:addChild(frogR, 5)

    local selectedLabel = CCLabelBMFont:create('', 'Fonts/nswos_serif.fnt')
    selectedLabel:setScale(0.42 * nswos.K * k)
    selectedLabel:setPosition(display.cx, nameBar:getPositionY() - 1)
    layer:addChild(selectedLabel, 6)

    local bigPreview = display.newSprite('Maps/preview_bg1.png')
    bigPreview:setPosition(display.cx, previewY)
    layer:addChild(bigPreview, 3)
    -- soft dark edges like the NSWOS preview
    local edgeL = CCLayerGradient:create(ccc4(0, 0, 0, 150), ccc4(0, 0, 0, 0), CCPoint(1, 0))
    edgeL:setContentSize(CCSize(22 * k, previewH))
    edgeL:setPosition(display.cx - previewW / 2, previewY - previewH / 2)
    layer:addChild(edgeL, 3)
    local edgeR = CCLayerGradient:create(ccc4(0, 0, 0, 150), ccc4(0, 0, 0, 0), CCPoint(-1, 0))
    edgeR:setContentSize(CCSize(22 * k, previewH))
    edgeR:setPosition(display.cx + previewW / 2 - 22 * k, previewY - previewH / 2)
    layer:addChild(edgeR, 3)

    local title = nswos.sprite('map/title', 0.40)
    title:setScale(title:getScale() * k)
    title:setPosition(display.cx - 210 * k, previewY + previewH / 2 - 18 * k)
    layer:addChild(title, 6)

    -- centre crop of a map preview to the given aspect (no stretching)
    local function croppedFrame(path, aspect)
        local tex = CCTextureCache:sharedTextureCache():addImage(path)
        if not tex then return nil, 1 end
        local sz = tex:getContentSize()
        local w, h = sz.width, sz.width / aspect
        if h > sz.height then h, w = sz.height, sz.height * aspect end
        return CCSpriteFrame:createWithTexture(tex, CCRect((sz.width - w) / 2, (sz.height - h) / 2, w, h)), w
    end
    local function previewPath(mapId)
        return (mapId == 0) and 'Maps/preview_bg1.png' or string.format('Maps/preview_bg%d.png', mapId)
    end

    local selectedId = 1
    local function applyBigPreview(mapId)
        local frame, w = croppedFrame(previewPath(mapId), previewW / previewH)
        if frame then
            bigPreview:setDisplayFrame(frame)
            bigPreview:setScale(previewW / w)
            bigPreview:setColor(mapId == 0 and ccc3(90, 90, 90) or ccc3(255, 255, 255))
        end
        -- NSWOS shows stage names in title case ("Hidden Leaf Forest")
        local name = (mapNames[mapId] or string.format('STAGE %d', mapId)):lower()
        selectedLabel:setString((name:gsub("(%a)([%w']*)", function(a, b) return a:upper() .. b end)))
    end

    -- icons: maps 1..23, then RANDOM, then empty NSWOS slots
    local order = {}
    for id = 1, 23 do order[#order + 1] = id end
    order[#order + 1] = 0

    local selector = nswos.sprite('map/btn', 0.25)
    selector:setScale(selector:getScale() * k * 1.02)
    layer:addChild(selector, 8)
    selector:runAction(CCRepeatForever:create(transition.sequence({CCFadeTo:create(0.45, 140), CCFadeTo:create(0.45, 255)})))

    local actionMenu -- forward declaration: the item callbacks disable it while starting
    local function startGame()
        if self._isStartingGame then return end
        self._isStartingGame = true
        if actionMenu then actionMenu:setEnabled(false) end
        local seal = nswos.sprite('select/picked', 0.5, display.cx + previewW / 2 - 40 * k, previewY - 8 * k)
        local base = seal:getScale() * k
        seal:setScale(base * 2.2)
        seal:setOpacity(0)
        layer:addChild(seal, 9)
        seal:runAction(CCSpawn:createWithTwoActions(CCFadeIn:create(0.15), CCEaseBackOut:create(CCScaleTo:create(0.25, base))))
        audio.playSound('Audio/Menu/confirm2.ogg')
        self:performWithDelay(function()
            -- confirm.ogg is played by C++ SelectLayer::onGameStart
            if self._mapSelectLayer then
                self._mapSelectLayer:removeFromParentAndCleanup(true)
                self._mapSelectLayer = nil
            end
            self:onGameStart()
        end, 0.7)
    end

    local items = {}
    for i = 1, cols * rows do
        local x, y = cellPos(i)
        local mapId = order[i]
        local icon
        if mapId ~= nil then
            local frame, w = croppedFrame(previewPath(mapId), 2.2)
            icon = CCSprite:createWithSpriteFrame(frame)
            icon:setScale(iconW / w)
            if mapId == 0 then
                icon:setColor(ccc3(90, 90, 90))
                local q = CCLabelBMFont:create('RANDOM', nswos.FONT)
                q:setScale(0.6)
                q:setPosition(icon:getContentSize().width / 2, icon:getContentSize().height / 2)
                icon:addChild(q)
            end
            local border = CCLayerColor:create(ccc4(150, 150, 150, 255), icon:getContentSize().width + 3, icon:getContentSize().height + 3)
            border:setPosition(-1.5, -1.5)
            icon:addChild(border, -1)
        else
            icon = nswos.sprite('map/none', 0.25)
            icon:setScale(iconW / icon:getContentSize().width)
        end
        local item = CCMenuItemSprite:create(icon, icon)
        item:setContentSize(CCSize(iconW, iconH))
        icon:setAnchorPoint(0.5, 0.5)
        icon:setPosition(iconW / 2, iconH / 2)
        item:setPosition(x, y)
        if mapId ~= nil then
            item:registerScriptTapHandler(function()
                if mapId == selectedId then
                    startGame()
                    return
                end
                audio.playSound(ns.menu.SELECT_SOUND)
                selectedId = mapId
                self:setSelectMap(selectedId)
                applyBigPreview(selectedId)
                selector:setPosition(x, y)
            end)
        end
        items[#items + 1] = item
    end

    actionMenu = ui.newMenu(items)
    actionMenu:setPosition(0, 0)
    actionMenu:setTouchPriority(-205)
    layer:addChild(actionMenu, 7)

    self:setSelectMap(selectedId)
    applyBigPreview(selectedId)
    selector:setPosition(cellPos(1))
end

function backToStartMenu()
    -- hardware back while the stage select is open closes it (NSWOS has no back button there)
    local layer = _G.currentSelectLayer
    if layer and not tolua.isnull(layer) and layer._mapSelectLayer then
        audio.playSound('Audio/Menu/cancel.ogg')
        layer._mapSelectLayer:removeFromParentAndCleanup(true)
        layer._mapSelectLayer = nil
        layer:setKeypadEnabled(true) -- C++ keyBackClicked disabled it before calling us
        return
    end
    log('back to main menu')

    _G.mode = nil
    audio.playSound('Audio/Menu/cancel.ogg')
    local menuScene = CCScene:create()
    local menuLayer = StartMenu:create()

    hook.registerInitHandlerOnly(menuLayer)
    menuScene:addChild(menuLayer)
    director.replaceSceneWithFade(menuScene, 1)
end
