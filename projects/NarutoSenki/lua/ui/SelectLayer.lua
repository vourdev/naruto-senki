--
-- SelectLayer
--
function SelectLayer:init()
    log('Initial SelectLayer...')

    self.mode = _G.mode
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

    local bg_src = (self.enableCustomSelect or self.mode == GameMode.Training or self.isMusouMode) and 'red_bg.png' or 'blue_bg.png'
    local bgSprite = display.newSprite(bg_src, 0, 0)
    bgSprite:setAnchorPoint(0, 0)
    bgSprite:fullScreen()
    self:addChild(bgSprite, -5)

    -- produce groud
    local gold_left = display.newSprite('#gold_left.png', 0, 20)
    gold_left:setAnchorPoint(0, 0)
    self:addChild(gold_left, 1)

    local gold_right = display.newSprite('#gold_right.png')
    gold_right:setAnchorPoint(0, 1)
    gold_right:setPosition(width - gold_right:getContentSize().width - 20,
                           height - 20)
    self:addChild(gold_right, 1)

    -- produce the cloud
    local cloud_left = display.newSprite('#cloud.png', 0, 15)
    cloud_left:setAnchorPoint(0, 0)
    cloud_left:setFlipX(true)
    cloud_left:setFlipY(true)
    self:addChild(cloud_left, 2)

    local cmv1 = CCMoveBy:create(1, CCPoint(-15, 0))
    local cseq1 = CCRepeatForever:create(
                      transition.sequence({cmv1, cmv1:reverse()}))
    cloud_left:runAction(cseq1)

    local cloud_right = display.newSprite('#cloud.png')
    cloud_right:setAnchorPoint(0, 0)
    cloud_right:setPosition(width - cloud_right:getContentSize().width, 15)
    cloud_right:setFlipY(true)
    self:addChild(cloud_right, 2)

    local cmv2 = CCMoveBy:create(1, CCPoint(15, 0))
    local cseq2 = CCRepeatForever:create(
                      transition.sequence({cmv2, cmv2:reverse()}))
    cloud_right:runAction(cseq2)

    local cloud_top = display.newSprite('#cloud_top.png')
    cloud_top:setAnchorPoint(0.5, 0)
    cloud_top:setPosition(width / 2,
                          height - (cloud_top:getContentSize().height + 12))
    self:addChild(cloud_top, 1)

    -- produce the menu_bar
    local menu_bar_b = display.newSprite('menu_bar2.png')
    menu_bar_b:setAnchorPoint(0, 0)
    menu_bar_b:fullScreen()
    self:addChild(menu_bar_b, 2)

    local menu_bar_t = display.newSprite('menu_bar3.png')
    menu_bar_t:setAnchorPoint(0, 0)
    menu_bar_t:setPosition(0, height - menu_bar_t:getContentSize().height)
    menu_bar_t:fullScreen()
    self:addChild(menu_bar_t, 2)

    local modeTitles = {
        [GameMode.Classic] = '3 VS 3',
        [GameMode.FourVsFour] = '4 VS 4',
        [GameMode.OneVsOne] = '1 VS 1',
        [GameMode.Clone] = 'CLONE',
        [GameMode.Deathmatch] = 'SHOGI 2V2',
        [GameMode.RandomDeathmatch] = 'RANDOM 3V3',
        [GameMode.Boss] = 'BOSS',
        [GameMode.Training] = 'TRAINING',
        [GameMode.HardCore_4Vs4] = 'HARDCORE 4V4',
        [GameMode.Musou] = 'MUSOU',
    }
    local titleStr = modeTitles[self.mode] or 'SELECT'
    local select_title = CCLabelBMFont:create(titleStr, 'Fonts/1.fnt')
    select_title:setAnchorPoint(0, 0.5)
    select_title:setScale(0.46)
    select_title:setPosition(8, height - 12)
    self:addChild(select_title, 5)

    self.currentPage = 1
    local selectNameList = {}
    local selectButtons = {}

    local charactersList = ns.CharactersLayout

    local gridWidth = 7 * 27 + 8 + 35
    local rightBound = width - 110
    local leftBound = math.min(220, math.max(175, rightBound - gridWidth - 28))
    local gridStartX = leftBound + math.max(0, (rightBound - leftBound - gridWidth) / 2)

    local rowPitch = 73
    local gridHeight = 2 * rowPitch + 65
    local bottomBound = 48
    local topBound = height - 32
    local gridBottomY = bottomBound + (topBound - bottomBound - gridHeight) / 2 - 4
    local row0Y = gridBottomY + 2 * rowPitch

    -- Page category title centered in the top bar over the roster grid
    local initialTitle = (ns.RosterPages and ns.RosterPages[1] and ns.RosterPages[1].title) or ''
    local pageTitleLabel = CCLabelBMFont:create(initialTitle, 'Fonts/1.fnt')
    pageTitleLabel:setAnchorPoint(0.5, 0.5)
    pageTitleLabel:setScale(0.36)
    pageTitleLabel:setPosition(gridStartX + gridWidth / 2, height - 12)
    self:addChild(pageTitleLabel, 5)
    self._pageTitleLabel = pageTitleLabel

    -- All pages sit side by side on one horizontal strip inside a clipping window around the grid.
    -- Dragging the strip shows the neighbouring page sliding in; releasing snaps to the nearest page.
    self.pageSpacing = gridWidth + 60
    self._gridRect = {x = gridStartX - 8, y = gridBottomY - 6, w = gridWidth + 16, h = gridHeight + 22}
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

    for i = 1, self.pageNum * 24 do
        local charName = charactersList[i] or SelectButton.Char_None

        selectNameList[#selectNameList + 1] = charName

        local idx = i - 1
        local Column = idx % 8
        local Row = toint((idx % 24) / 8)
        local Page = toint(idx / 24)

        local select_btn = SelectButton:create(charName .. '_select.png')
        select_btn._selectLayer = self
        select_btn._charName = charName
        --           -- LAYOUT --
        -- --- LEFT (4) ---    --- RIGHT (4) ---
        -- 0, 1, 2, 3       gap       4, 5, 6, 7
        local groupPadding = toint(Column / 4) * 8
        select_btn:setPosition(CCPoint(gridStartX + Column * 27 + groupPadding,
                                       row0Y - (rowPitch * Row)))

        select_btn._page = Page + 1
        self.pageLayers[Page + 1]:addWidget(select_btn)

        selectButtons[#selectButtons + 1] = select_btn
    end

    -- Section category labels per page (Team 7, Team Guy, Akatsuki, Underrated/Rare, Extra, etc.)
    if ns.RosterPages then
        for pIdx, pageMeta in ipairs(ns.RosterPages) do
            local pageLayer = self.pageLayers[pIdx]
            if pageLayer and pageMeta.sections then
                for _, sec in ipairs(pageMeta.sections) do
                    local startCol = sec.col or 0
                    local endCol = startCol + (sec.cols or 4) - 1
                    local x0 = gridStartX + startCol * 27 + toint(startCol / 4) * 8
                    local x1 = gridStartX + endCol * 27 + toint(endCol / 4) * 8 + 35
                    local secW = math.max(35, x1 - x0)
                    local secY = row0Y - (rowPitch * (sec.row or 0)) + 65 + 1

                    local accent = CCLayerColor:create(
                        pageMeta.isExtra and ccc4(230, 178, 56, 170) or ccc4(255, 220, 140, 110),
                        secW, 1)
                    accent:setPosition(x0, secY)
                    pageLayer:addChild(accent, 4)

                    local lbl = CCLabelTTF:create(sec.label or '', 'Arial', 14)
                    lbl:setScale(0.5)
                    lbl:setAnchorPoint(0, 0)
                    lbl:setColor(pageMeta.isExtra and ccc3(255, 222, 120) or ccc3(248, 236, 200))

                    local pillW = math.min(secW, lbl:getContentSize().width * 0.5 + 6)
                    local pill = CCLayerColor:create(ccc4(18, 6, 6, 185), pillW, 9)
                    pill:setPosition(x0, secY + 1)
                    pageLayer:addChild(pill, 4)

                    lbl:setPosition(x0 + 3, secY + 1)
                    pageLayer:addChild(lbl, 5)
                end
            end
        end
    end

    -- Page tabs 1..N under the grid
    for i = 1, self.pageNum do
        local p = i
        local offName = (i == self.pageNum) and '#page_extra_off.png' or ('#page' .. i .. '_off.png')
        local onName = (i == self.pageNum) and '#page_extra_on.png' or ('#page' .. i .. '_on.png')
        local pageBtn = ui.newImageMenuItem({
            image = offName,
            imageSelected = onName,
            listener = function() self:onPageButtonClick(p) end
        })
        pageBtn:setScale(0.78)
        self.pageButtons[i] = pageBtn
    end
    local pageMenu = ui.newMenu(self.pageButtons)
    pageMenu:alignItemsHorizontallyWithPadding(4)
    pageMenu:setPosition(gridStartX + gridWidth / 2, gridBottomY - 22)
    self:addChild(pageMenu, 10)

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

    -- Unknown enemy/mystery character silhouette on bottom-right (Image 3)
    if display.newSpriteFrame('unknown_half.png') then
        local unknownHalf = display.newSprite('#unknown_half.png')
        unknownHalf:setAnchorPoint(1, 0)
        unknownHalf:setScale(0.26)
        unknownHalf:setPosition(width - 4, 14)
        self:addChild(unknownHalf, 1)
        self._unknownHalf = unknownHalf
    end

    local hero = selectNameList[1]
    if hero then
        local heroHalfImage
        if display.newSpriteFrame(hero .. '_half.png') then
            heroHalfImage = display.newSprite('#' .. hero .. '_half.png', 28, 12)
        else
            heroHalfImage = display.newSprite()
        end
        heroHalfImage:setAnchorPoint(0, 0)
        self:addChild(heroHalfImage, 1)

        self._heroHalfImage = heroHalfImage
        self:updatePreviewLabel(hero)
    end

    local selectBtn = selectButtons[1]
    self:moveCursor(selectBtn)
    self.selectHero = selectBtn._charName

    if self.enableCustomSelect then
        if self.is1v1Mode or self.is2v2Mode or self.is3v3Mode or self.is4v4Mode then
            self:initCustomSelectMode()
        end
    end

    local ranking_btn = ui.newImageMenuItem({
        image = '#ranking_btn.png',
        listener = handler(self, SelectLayer.onRankingButtonClick)
    })
    ranking_btn:setAnchorPoint(1, 0.5)
    local menu3 = ui.newMenu({ranking_btn})
    menu3:setPosition(width - 15, height - 34)
    self:addChild(menu3, 5)

    local undo_btn = ui.newImageMenuItem({
        image = '#undo.png',
        listener = function() self:onUndoSelect() end
    })
    undo_btn:setScale(0.9)
    local undoMenu = ui.newMenu({undo_btn})
    undoMenu:setPosition(width - 42, 174)
    self:addChild(undoMenu, 10)

    local return_btn = ui.newImageMenuItem({
        image = '#return_btn.png',
        listener = backToStartMenu
    })
    local returnMenu = ui.newMenu({return_btn})
    returnMenu:setPosition(width - 42, 134)
    self:addChild(returnMenu, 10)

    local skill_btn = ui.newImageMenuItem({
        image = '#skill_btn.png',
        listener = handler(self, SelectLayer.onSkillMenuButtonClick)
    })
    local menu2 = ui.newMenu({skill_btn})
    menu2:setAnchorPoint(0, 0)
    menu2:setPosition(width - 42, 92)
    self:addChild(menu2, 10)

    local start_btn = ui.newImageMenuItem({
        image = '#start_btn.png',
        -- open map selection after character selection
        listener = function() self:showMapSelect() end
    })
    local menu = ui.newMenu({start_btn})
    menu:setAnchorPoint(0, 0)
    menu:setPosition(width - 42, 38)
    self:addChild(menu, 10)

    if save.isBGM() then audio.playMusic(ns.music.SELECT_MUSIC, true) end
end

function SelectLayer:initCustomSelectMode()
    log('Initial Custom Select Mode...')
    local teamSelector = display.newLayer()
    -- local uiLayer = TouchGroup:create()
    -- teamSelector:addChild(uiLayer, 5)

    -- local hardcore_switch_btn = CheckBox:create()
    -- hardcore_switch_btn:loadTextures( -- load textures
    -- "check_bg.png", "check_bg.png", "check.png", "", "", ns.UITexType.Local)
    -- -- "", -- backGround
    -- -- "", -- backGroundSelected
    -- -- "", -- cross
    -- -- "", -- backGroundDisabled
    -- -- "", -- frontCrossDisabled
    -- -- ns.UITexType.Plist)
    -- hardcore_switch_btn:setPosition(
    --     CCPoint(text:getContentSize().width + 5, 260))
    -- hardcore_switch_btn:setScale(0.4)
    -- hardcore_switch_btn:addEventListenerCheckBox(
    --     function(_, event)
    --         self.enableHardCore = event == ns.CheckBoxEventType.selected
    --         -- log('Is enable hardcore [ %s ]', tostring(self.enableHardCore))
    --     end)
    -- uiLayer:addWidget(hardcore_switch_btn)

    local teamBg = display.newSprite('#team_bg.png', 0, 185)
    teamBg:setAnchorPoint(0, 0)
    teamSelector:addChild(teamBg)

    -- init com selector 1
    local comSelector1 = display.newSprite('#unknow_select.png', 2, 194)
    comSelector1:setAnchorPoint(0, 0)
    teamSelector:addChild(comSelector1)
    self._comSelector1 = comSelector1

    self._comLabel1 = display.newSprite('#com_label.png')
    self._comLabel1:setPosition(comSelector1:getPositionX() +
                                    comSelector1:getContentSize().width + 2 + 18,
                                comSelector1:getPositionY() +
                                    comSelector1:getContentSize().height / 2)
    teamSelector:addChild(self._comLabel1)

    -- init com selector 2
    if self.is3v3Mode or self.is4v4Mode then
        local comSelector2 = display.newSprite('#unknow_select.png')
        comSelector2:setAnchorPoint(0, 0)
        comSelector2:setPosition(comSelector1:getPositionX() +
                                     comSelector1:getContentSize().width + 40,
                                 comSelector1:getPositionY())
        teamSelector:addChild(comSelector2)

        self._comLabel2 = display.newSprite('#com_label.png')
        self._comLabel2:setPosition(comSelector2:getPositionX() +
                                        comSelector2:getContentSize().width + 2 + 18,
                                    comSelector2:getPositionY() +
                                        comSelector2:getContentSize().height / 2)
        teamSelector:addChild(self._comLabel2)
        self._comSelector2 = comSelector2
    end

    -- init com selector 3
    if self.is4v4Mode then
        local comSelector3 = display.newSprite('#unknow_select.png')
        comSelector3:setAnchorPoint(0, 0)
        local comSelector2 = self._comSelector2
        comSelector3:setPosition(comSelector2:getPositionX() +
                                     comSelector2:getContentSize().width + 40,
                                 comSelector2:getPositionY())
        teamSelector:addChild(comSelector3)

        self._comLabel3 = display.newSprite('#com_label.png')
        self._comLabel3:setPosition(comSelector3:getPositionX() +
                                        comSelector3:getContentSize().width + 3 +
                                        18, comSelector3:getPositionY() +
                                        comSelector3:getContentSize().height / 3)
        teamSelector:addChild(self._comLabel3)
        self._comSelector3 = comSelector3
    end

    self:addChild(teamSelector, 50)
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
    if not self._selectImg then
        local selectImg = display.newSprite('#1p.png')
        selectImg:setAnchorPoint(0, 0)
        selectImg:runAction(CCRepeatForever:create(CCBlink:create(0.6, 1)))
        page:addChild(selectImg, 500)
        self._selectImg = selectImg
    elseif self._selectImg:getParent() ~= page then
        self._selectImg:retain()
        self._selectImg:removeFromParentAndCleanup(false)
        page:addChild(self._selectImg, 500)
        self._selectImg:release()
    end
    self._selectImg:setPosition(CCPoint(btn:getPositionX() - 2, btn:getPositionY() - 2))
end

function SelectLayer:updatePreviewLabel(heroId)
    if self._heroName then
        self._heroName:removeFromParent()
        self._heroName = nil
    end
    local label = HeroPreviewLabel.create(heroId)
    label:setPosition(HeroPreviewLabel.Style.posX, HeroPreviewLabel.Style.posY)
    self:addChild(label, 5)
    self._heroName = label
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

        if self._heroHalfImage then self._heroHalfImage:removeFromParent() end
        local charName = '#' .. btn._charName

        if display.newSpriteFrame(btn._charName .. '_half.png') then
            self._heroHalfImage = display.newSprite(charName .. '_half.png', 28, 12)
        else
            self._heroHalfImage = display.newSprite()
        end
        self._heroHalfImage:setAnchorPoint(CCPoint(0, 0))
        self:addChild(self._heroHalfImage, 1)

        self:updatePreviewLabel(btn._charName)
    elseif not self._com1Select then
        if self._comSelector1 then
            self._comSelector1:setDisplayFrame(
                display.newSpriteFrame(self.selectHero .. '_small.png'))
        end

        if btn._clickTime >= 2 then
            self._com1Select = self.selectHero
            self:setCom1Select(self._com1Select)
            table.insert(self._pickStack, btn)

            if self._comLabel1 then
                self._comLabel1:stopAllActions()
                self._comLabel1:setOpacity(255)
                self._comLabel1:setDisplayFrame(
                    display.newSpriteFrame('com_label2.png'))
            end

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
        if self._comSelector2 then
            self._comSelector2:setDisplayFrame(
                display.newSpriteFrame(self.selectHero .. '_small.png'))
        end

        if btn._clickTime >= 2 then
            self._com2Select = self.selectHero
            self:setCom2Select(self._com2Select)
            table.insert(self._pickStack, btn)

            if self._comLabel2 then
                self._comLabel2:stopAllActions()
                self._comLabel2:setOpacity(255)
                self._comLabel2:setDisplayFrame(
                    display.newSpriteFrame('com_label2.png'))
            end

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
        if self._comSelector3 then
            self._comSelector3:setDisplayFrame(
                display.newSpriteFrame(self.selectHero .. '_small.png'))
        end

        if btn._clickTime >= 2 then
            self._com3Select = self.selectHero
            self:setCom3Select(self._com3Select)
            table.insert(self._pickStack, btn)

            if self._comLabel3 then
                self._comLabel3:stopAllActions()
                self._comLabel3:setOpacity(255)
                self._comLabel3:setDisplayFrame(
                    display.newSpriteFrame('com_label2.png'))
            end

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
        local selector, label = self['_comSelector' .. n], self['_comLabel' .. n]
        local picked = self['_com' .. n .. 'Select']
        if selector then
            selector:setDisplayFrame(display.newSpriteFrame(picked and (picked .. '_small.png') or 'unknow_select.png'))
        end
        if label then
            label:stopAllActions()
            label:setOpacity(255)
            label:setDisplayFrame(display.newSpriteFrame(picked and 'com_label2.png' or 'com_label.png'))
        end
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

local function createGoldStageFrame(w, h)
    local node = CCNode:create()
    node:setContentSize(CCSize(w, h))

    local fill = CCLayerColor:create(ccc4(34, 8, 8, 238), w, h)
    node:addChild(fill, 0)

    local gold = ccc4(230, 178, 56, 255)
    local b = 2.5
    local topB = CCLayerColor:create(gold, w, b)
    topB:setPosition(0, h - b)
    node:addChild(topB, 2)
    local botB = CCLayerColor:create(gold, w, b)
    botB:setPosition(0, 0)
    node:addChild(botB, 2)
    local leftB = CCLayerColor:create(gold, b, h)
    leftB:setPosition(0, 0)
    node:addChild(leftB, 2)
    local rightB = CCLayerColor:create(gold, b, h)
    rightB:setPosition(w - b, 0)
    node:addChild(rightB, 2)

    -- Signature corner square caps from NARSEN Stage UI
    local c = 6
    local corners = {
        {-2, -2}, {w - c + 2, -2},
        {-2, h - c + 2}, {w - c + 2, h - c + 2}
    }
    for _, pos in ipairs(corners) do
        local cap = CCLayerColor:create(gold, c, c)
        cap:setPosition(pos[1], pos[2])
        node:addChild(cap, 3)
    end
    return node
end

function SelectLayer:showMapSelect()
    if self._mapSelectLayer then return end

    if not self._playerSelect and self.selectHero then
        self:setSelectHero(self.selectHero)
        self._playerSelect = self.selectHero
    end

    audio.playSound(ns.menu.SELECT_SOUND)

    local width, height = display.width, display.height
    local layer = CCLayer:create()
    layer:setTouchEnabled(true)
    layer:registerScriptTouchHandler(function(event, x, y)
        return true -- swallow touches behind stage modal
    end, false, -190, true)
    self:addChild(layer, 1000)
    self._mapSelectLayer = layer

    -- Matching Red Stage Theme Chrome (Image 2)
    local bg = display.newSprite('red_bg.png', 0, 0)
    bg:setAnchorPoint(0, 0)
    bg:fullScreen()
    layer:addChild(bg, -5)

    local gold_top = display.newSprite('#gold_right.png')
    gold_top:setAnchorPoint(0, 1)
    gold_top:setPosition(width - gold_top:getContentSize().width - 20, height - 18)
    layer:addChild(gold_top, 1)

    local cloud_left = display.newSprite('#cloud.png', 0, 14)
    cloud_left:setAnchorPoint(0, 0)
    cloud_left:setFlipX(true)
    cloud_left:setFlipY(true)
    layer:addChild(cloud_left, 2)

    local cloud_right = display.newSprite('#cloud.png')
    cloud_right:setAnchorPoint(0, 0)
    cloud_right:setPosition(width - cloud_right:getContentSize().width, 14)
    cloud_right:setFlipY(true)
    layer:addChild(cloud_right, 2)

    local menu_bar_b = display.newSprite('menu_bar2.png')
    menu_bar_b:setAnchorPoint(0, 0)
    menu_bar_b:fullScreen()
    layer:addChild(menu_bar_b, 2)

    local menu_bar_t = display.newSprite('menu_bar3.png')
    menu_bar_t:setAnchorPoint(0, 0)
    menu_bar_t:setPosition(0, height - menu_bar_t:getContentSize().height)
    menu_bar_t:fullScreen()
    layer:addChild(menu_bar_t, 2)

    local stageTitle = CCLabelBMFont:create("STAGE", "Fonts/1.fnt")
    stageTitle:setAnchorPoint(0, 0.5)
    stageTitle:setScale(0.46)
    stageTitle:setPosition(8, height - 12)
    layer:addChild(stageTitle, 5)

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

    local selectedId = 1
    self:setSelectMap(selectedId)

    -- Left 2x4 Golden Thumbnail Frame
    local leftX = math.max(36, width * 0.065)
    local leftY = 56
    local leftW = math.min(206, width * 0.34)
    local leftH = 218
    local leftFrame = createGoldStageFrame(leftW, leftH)
    leftFrame:setPosition(leftX, leftY)
    layer:addChild(leftFrame, 4)

    -- Right Large Preview Frame
    local rightX = leftX + leftW + 20
    local maxRightW = width - rightX - 24
    local rightH = math.min(186, maxRightW * 128 / 246)
    local rightW = rightH * 246 / 128
    local rightY = 62
    local rightFrame = createGoldStageFrame(rightW, rightH)
    rightFrame:setPosition(rightX, rightY)
    layer:addChild(rightFrame, 4)

    -- Stage Name Label above Right Preview Frame
    local selectedLabel = CCLabelBMFont:create(mapNames[selectedId], "Fonts/1.fnt")
    selectedLabel:setAnchorPoint(0, 0)
    selectedLabel:setScale(0.42)
    selectedLabel:setPosition(rightX + 4, rightY + rightH + 10)
    layer:addChild(selectedLabel, 6)

    -- Large Preview Sprite inside Right Frame
    local previewPad = 3
    local bigPreview = display.newSprite('Maps/preview_bg1.png')
    bigPreview:setAnchorPoint(0.5, 0.5)
    bigPreview:setPosition(rightX + rightW / 2, rightY + rightH / 2)
    layer:addChild(bigPreview, 5)

    local function applyBigPreview(mapId)
        local path = (mapId == 0) and 'Maps/preview_bg1.png' or string.format('Maps/preview_bg%d.png', mapId)
        local tex = CCTextureCache:sharedTextureCache():addImage(path)
        if tex then
            local sz = tex:getContentSize()
            local rect = CCRect(0, 0, sz.width, sz.height)
            bigPreview:setDisplayFrame(CCSpriteFrame:createWithTexture(tex, rect))
            bigPreview:setScaleX((rightW - previewPad * 2) / sz.width)
            bigPreview:setScaleY((rightH - previewPad * 2) / sz.height)
        end
        selectedLabel:setString(mapNames[mapId] or string.format("STAGE %d", mapId))
    end
    applyBigPreview(selectedId)

    -- Paginated 2x4 grid pages (Pages 1-3: 1..8, 9..16, 17..23 + Random 0)
    local stagePages = {
        {1, 2, 3, 4, 5, 6, 7, 8},
        {9, 10, 11, 12, 13, 14, 15, 16},
        {17, 18, 19, 20, 21, 22, 23, 0}
    }

    -- Stage pages sit side by side on one strip inside a clipping window over the left frame.
    -- Dragging slides the neighbouring page in; release snaps to the nearest page (same feel as hero select).
    local stagePageNum = #stagePages
    local stagePageSpacing = leftW + 40
    local currentStagePage = 1
    local pageMenus = {}
    local pageMenuButtons = {}

    local stageClipper = CCClippingNode:create()
    local stageStencil = CCLayerColor:create(ccc4(255, 255, 255, 255), leftW, leftH)
    stageStencil:setPosition(leftX, leftY)
    stageClipper:setStencil(stageStencil)
    layer:addChild(stageClipper, 6)
    local stageStrip = CCNode:create()
    stageClipper:addChild(stageStrip)

    local selectorSprite = display.newSprite('#selector_map.png')
    selectorSprite:setVisible(false)
    stageStrip:addChild(selectorSprite, 8)

    local cellPad = 8
    local cellGapX = 6
    local cellGapY = 5
    local cellW = (leftW - cellPad * 2 - cellGapX) / 2
    local cellH = (leftH - cellPad * 2 - cellGapY * 3) / 4

    local selW = selectorSprite:getContentSize().width
    local selH = selectorSprite:getContentSize().height

    local cellPositions = {}
    local function moveSelectorTo(mapId)
        local info = cellPositions[mapId]
        if not info then
            selectorSprite:setVisible(false)
            return
        end
        selectorSprite:setVisible(true)
        selectorSprite:setPosition(info.x + (info.page - 1) * stagePageSpacing, info.y)
        if selW > 0 and selH > 0 then
            selectorSprite:setScaleX((cellW + 8) / selW)
            selectorSprite:setScaleY((cellH + 8) / selH)
        end
    end

    local stageSwipe = {consumed = false}
    for pIdx = 1, stagePageNum do
        local container = CCNode:create()
        container:setPosition((pIdx - 1) * stagePageSpacing, 0)
        stageStrip:addChild(container, 6)

        local pageMenu = CCMenu:create()
        pageMenu:setPosition(0, 0)
        pageMenu:setTouchPriority(-200)
        container:addChild(pageMenu, 2)
        pageMenus[pIdx] = pageMenu

        for slot = 1, 8 do
            local mapId = stagePages[pIdx][slot]
            local sIdx = slot - 1
            local col = sIdx % 2
            local row = math.floor(sIdx / 2)
            local cx = leftX + cellPad + col * (cellW + cellGapX) + cellW / 2
            local cy = leftY + leftH - cellPad - row * (cellH + cellGapY) - cellH / 2
            cellPositions[mapId] = {page = pIdx, x = cx, y = cy}

            local thumbPath = (mapId == 0) and 'Maps/preview_bg1.png' or string.format('Maps/preview_bg%d.png', mapId)
            local normSpr = display.newSprite(thumbPath)
            local nSz = normSpr:getContentSize()
            normSpr:setScaleX(cellW / math.max(1, nSz.width))
            normSpr:setScaleY(cellH / math.max(1, nSz.height))

            if mapId == 0 then
                local rndLbl = CCLabelBMFont:create("RANDOM", "Fonts/1.fnt")
                rndLbl:setScale(0.65)
                rndLbl:setPosition(nSz.width / 2, nSz.height / 2)
                normSpr:addChild(rndLbl, 5)
            end

            local item = CCMenuItemSprite:create(normSpr, normSpr)
            item:setContentSize(CCSize(cellW, cellH))
            normSpr:setAnchorPoint(0.5, 0.5)
            normSpr:setPosition(cellW / 2, cellH / 2)
            item:setPosition(cx, cy)
            item:registerScriptTapHandler(function()
                if stageSwipe.consumed then return end -- finger was dragging the pages
                audio.playSound(ns.menu.SELECT_SOUND)
                selectedId = mapId
                self:setSelectMap(selectedId)
                applyBigPreview(selectedId)
                moveSelectorTo(mapId)
            end)
            pageMenu:addChild(item)
        end
    end

    -- only the page in view takes taps: cells of other pages sit (clipped) under the big preview
    local function refreshStageMenus(sliding)
        for pIdx = 1, stagePageNum do
            pageMenus[pIdx]:setEnabled(pIdx == currentStagePage and not sliding)
        end
    end

    local function showStagePage(targetPage, animated)
        targetPage = math.max(1, math.min(stagePageNum, targetPage))
        currentStagePage = targetPage
        for pIdx = 1, stagePageNum do
            if pIdx == targetPage then pageMenuButtons[pIdx]:selected() else pageMenuButtons[pIdx]:unselected() end
        end
        local target = CCPoint(-(targetPage - 1) * stagePageSpacing, 0)
        stageStrip:stopAllActions()
        if animated then
            refreshStageMenus(true)
            stageStrip:runAction(transition.sequence({
                CCEaseSineOut:create(CCMoveTo:create(0.25, target)),
                CCCallFunc:create(function() refreshStageMenus(false) end)
            }))
        else
            stageStrip:setPosition(target)
            refreshStageMenus(false)
        end
    end

    for i = 1, stagePageNum do
        local p = i
        local pageBtn = ui.newImageMenuItem({
            image = '#page' .. tostring(i) .. '_off.png',
            imageSelected = '#page' .. tostring(i) .. '_on.png',
            listener = function()
                audio.playSound(ns.menu.SELECT_SOUND)
                showStagePage(p, true)
            end
        })
        pageMenuButtons[i] = pageBtn
    end
    local pageMenu = ui.newMenu(pageMenuButtons)
    pageMenu:alignItemsHorizontallyWithPadding(22)
    pageMenu:setPosition(leftX + leftW / 2, 32)
    pageMenu:setTouchPriority(-200)
    layer:addChild(pageMenu, 10)

    -- swipe: runs before the cell menus (-200) and never swallows, so plain taps still select
    local swipeLayer = CCLayer:create()
    swipeLayer:setTouchEnabled(true)
    swipeLayer:registerScriptTouchHandler(function(event, x, y)
        if event == 'began' then
            if x < leftX or x > leftX + leftW or y < leftY or y > leftY + leftH then return false end
            stageSwipe.startX = x
            stageSwipe.baseX = -(currentStagePage - 1) * stagePageSpacing
            stageSwipe.active = false
            stageSwipe.consumed = false
            return true
        end
        local dx = x - (stageSwipe.startX or x)
        if event == 'moved' then
            if not stageSwipe.active and math.abs(dx) > 10 then
                stageSwipe.active = true
                stageSwipe.consumed = true
                stageStrip:stopAllActions()
            end
            if stageSwipe.active then
                if (currentStagePage == 1 and dx > 0) or (currentStagePage == stagePageNum and dx < 0) then
                    dx = dx * 0.3 -- rubber band past the first / last page
                end
                stageStrip:setPositionX(stageSwipe.baseX + dx)
            end
        elseif stageSwipe.active then -- ended / cancelled
            stageSwipe.active = false
            local target = currentStagePage
            if dx < -stagePageSpacing * 0.2 then
                target = target + 1
            elseif dx > stagePageSpacing * 0.2 then
                target = target - 1
            end
            target = math.max(1, math.min(stagePageNum, target))
            if target ~= currentStagePage then audio.playSound(ns.menu.SELECT_SOUND) end
            showStagePage(target, true)
        end
        return true
    end, false, -210, false)
    layer:addChild(swipeLayer, 9)

    showStagePage(1, false)
    moveSelectorTo(selectedId)

    -- Return & Start buttons on bottom-right matching Image 2
    local actionMenu
    local returnBtn = ui.newImageMenuItem({
        image = '#return_btn.png',
        listener = function()
            audio.playSound('Audio/Menu/cancel.ogg')
            if self._mapSelectLayer then
                self._mapSelectLayer:removeFromParentAndCleanup(true)
                self._mapSelectLayer = nil
            end
        end
    })
    local startBtn = ui.newImageMenuItem({
        image = '#start_btn.png',
        listener = function()
            if self._isStartingGame then return end
            self._isStartingGame = true
            if actionMenu then actionMenu:setEnabled(false) end
            -- confirm.ogg is played by C++ SelectLayer::onGameStart
            if self._mapSelectLayer then
                self._mapSelectLayer:removeFromParentAndCleanup(true)
                self._mapSelectLayer = nil
            end
            self:onGameStart()
        end
    })
    returnBtn:setPosition(width - 44, 82)
    startBtn:setPosition(width - 44, 34)
    actionMenu = ui.newMenu({returnBtn, startBtn})
    actionMenu:setPosition(0, 0)
    actionMenu:setTouchPriority(-205)
    layer:addChild(actionMenu, 20)
end

function backToStartMenu()
    log('back to main menu')

    _G.mode = nil
    audio.playSound('Audio/Menu/cancel.ogg')
    local menuScene = CCScene:create()
    local menuLayer = StartMenu:create()

    hook.registerInitHandlerOnly(menuLayer)
    menuScene:addChild(menuLayer)
    director.replaceSceneWithFade(menuScene, 1)
end
