--
-- SelectLayer
--
local transformList = {
    ['NarutoKuramaLink'] = 'FinalNaruto',
    ['FinalNaruto'] = 'NarutoRikudou',
    ['Naruto'] = 'NarutoSage',
    ['NarutoSage'] = 'NarutoRikudo',
    ['SageNaruto'] = 'NarutoRikudo',
    ['Jiraiya'] = 'JiraiyaSage',
    ['SasukeImmortal'] = 'SasukeRinnegan',
    ['ImmortalSasuke'] = 'SasukeRinnegan',
    ['Pain'] = 'Nagato',
    ['MadaraUchiha'] = 'MadaraSixPaths',
    -- keep in sync with CharacterRegistry::getTransformTarget (C++)
    ['Minato'] = 'MinatoHokage',
    ['MinatoHokage'] = 'MinatoEdoKcm',
    ['Hashirama'] = 'SageHashirama',
    ['ObitoUnmask'] = 'ObitoRikudou',
    ['Danzo'] = 'DanzoAwakened'
}

local useFull2ImageList = {
    'Hinata', 'Sakura', 'Ino', 'Tsunade', 'Tenten', 'Konan', 'Karin'
}

SkillLayer = class('SkillLayer', function() return display.newLayer() end)

function SkillLayer:ctor(selectLayer)
    self._selectLayer = selectLayer
    self._skillExplain = nil

    self._buyLayer = nil
    self._buyType = SelectButton.Type.Menu
    self._fengSprite = nil
    self._fengSprite2 = nil
    self._autoMove = true

    self.coinLabel = nil
    self._heroFull = nil
    self.changemenu = nil
    self.skillGroup = nil
    self.bgSprite = nil
    self.bonds = nil

    self:init()
    self:initInterface()
end

function SkillLayer:create(selectLayer) return SkillLayer.new(selectLayer) end

function SkillLayer:init()
    log('Initial SkillLayer')
    nswos.overrideFrames() -- NSWOS rank cards (skill_bg1..6)
    nswos.playUiSfx('popup_open')

    -- NSWOS chrome: drifting fog, title text over the gold line, leaf back button
    nswos.addFogs(self, -3, -2)
    self:addChild(nswos.sprite('select/line', 0.465, display.cx, display.cy + nswos.u(136)), 3)
    local title = CCLabelBMFont:create('RECORD', nswos.FONT)
    title:setScale(0.62 * nswos.K)
    title:setPosition(display.cx, display.cy + nswos.u(156))
    self:addChild(title, 3)

    local back = ui.newMenu({nswos.imageItem('menu/back_btn', 0.12, handler(self, SkillLayer.onCancel))})
    back:setPosition(nswos.u(24), display.height - nswos.u(18))
    self:addChild(back, 5)

    self._activeSkillSlot = nil
    self._skillHighlight = nil
    self._skillTipTag = nil
    self._skillHintLabel = nil

    return true
end

function SkillLayer:initInterface()
    if self._selectLayer then self.selectHero = self._selectLayer.selectHero end
    log(string.format('[SkillLayer] initInterface: selectHero=%s', tostring(self.selectHero)))

    local bgSprite = nswos.cover('menu/menu_bg')
    self:addChild(bgSprite, -5)

    local winNum = tools.readWinNumFromSQL(self.selectHero)

    local rankKey
    local isBlink = false
    local skillbg_src
    if winNum >= 300 then
        skillbg_src = 'skill_bg6.png'
        rankKey = 'SSS'
        isBlink = true
    elseif winNum >= 200 then
        skillbg_src = 'skill_bg5.png'
        rankKey = 'SS'
        isBlink = true
    elseif winNum >= 100 then
        skillbg_src = 'skill_bg4.png'
        rankKey = 'S'
        isBlink = true
    elseif winNum >= 50 then
        skillbg_src = 'skill_bg3.png'
        rankKey = 'A'
    elseif winNum >= 25 then
        skillbg_src = 'skill_bg2.png'
        rankKey = 'B'
    else
        skillbg_src = 'skill_bg1.png'
        rankKey = 'C'
    end

    local cardW, cardH = 234, 252
    local skill_bg = nswos.sprite('record/card_bg', 0.215, display.cx, display.cy)
    if skill_bg then
        local sz = skill_bg:getContentSize()
        skill_bg:setScaleX(cardW / sz.width)
        skill_bg:setScaleY(cardH / sz.height)
    else
        skill_bg = display.newSprite('#' .. skillbg_src, display.cx, display.cy)
    end
    self:addChild(skill_bg, 2)
    self.bgSprite = skill_bg

    local cardLeft = display.cx - cardW / 2
    local cardRight = display.cx + cardW / 2
    local cardBot = display.cy - cardH / 2
    local cardTop = display.cy + cardH / 2

    self:trySetCharacterChangeButton(self.selectHero)

    -- Top-left header: crisp NSWOS RANK label + Rank emblem closely grouped
    local headerY = cardTop - 16
    local rankCaption = CCLabelBMFont:create('RANK', nswos.FONT)
    rankCaption:setColor(nswos.COLORS.text)
    rankCaption:setScale(0.30 * nswos.K)
    rankCaption:setAnchorPoint(0, 0.5)
    rankCaption:setPosition(cardLeft + 24, headerY)
    self:addChild(rankCaption, 11)

    local rankBadge = display.newSprite(nswos.path('result/rank_' .. rankKey))
    if rankBadge and rankBadge:getContentSize().height > 0 then
        rankBadge:setAnchorPoint(0, 0.5)
        rankBadge:setScale(22 / rankBadge:getContentSize().height)
        rankBadge:setPosition(cardLeft + 62, headerY)
        self:addChild(rankBadge, 11)
    end

    -- Top-right header: clean borderless Gold coin emblem + right-aligned serif/brush numeral
    local coinsNum = tools.readCoinFromSQL()
    self.coinLabel = CCLabelBMFont:create(tostring(coinsNum), nswos.FONT)
    self.coinLabel:setColor(nswos.COLORS.gold)
    self.coinLabel:setScale(0.28 * nswos.K)
    self.coinLabel:setAnchorPoint(1, 0.5)
    self.coinLabel:setPosition(cardRight - 22, headerY)
    self:addChild(self.coinLabel, 11)

    local coinW = self.coinLabel:getContentSize().width * (0.28 * nswos.K)
    local coinIcon = display.newSprite(nswos.path('record/icon_coin'))
    if coinIcon and coinIcon:getContentSize().width > 0 then
        coinIcon:setScale(14 / coinIcon:getContentSize().width)
        coinIcon:setPosition(cardRight - 22 - coinW - 11, headerY)
        self:addChild(coinIcon, 11)
    end

    local imgPath
    if table.has(useFull2ImageList, self.selectHero) and winNum >= 100 then
        imgPath = '#' .. self.selectHero .. '_full2.png'
    else
        imgPath = '#' .. self.selectHero .. '_full.png'
    end
    self._heroFull = display.newSprite(imgPath)
    self._heroFull:setAnchorPoint(0.5, 0)
    self._heroFull:setPosition(display.cx, cardBot + 46)

    -- Clip portrait cleanly inside the crimson center between top bar and bottom skill dock + soft bottom vignette
    local clipH = cardH - 76
    local clipStencil = CCLayerColor:create(ccc4(255, 255, 255, 255), cardW - 6, clipH)
    clipStencil:setAnchorPoint(0, 0)
    clipStencil:setPosition(cardLeft + 3, cardBot + 46)
    local portraitClipper = CCClippingNode:create()
    portraitClipper:setStencil(clipStencil)
    portraitClipper:addChild(self._heroFull)
    local portFade = CCLayerGradient:create(ccc4(18, 12, 16, 225), ccc4(18, 12, 16, 0), CCPoint(0, 1))
    portFade:setContentSize(CCSize(cardW - 6, 36))
    portFade:setPosition(cardLeft + 3, cardBot + 46)
    portraitClipper:addChild(portFade, 3)
    self:addChild(portraitClipper, 4)

    if isBlink then
        local blink = display.newSprite('#skill_blink6.png', display.cx, display.cy)
        self:addChild(blink, 9)

        local tempArray = CCArray:create()

        for i = 1, 6 do
            local frame = display.newSpriteFrame('skill_blink' .. i .. '.png')
            tempArray:addObject(frame)
        end

        local tempAnimation = CCAnimation:createWithSpriteFrames(tempArray, 0.1)

        blink:runAction(CCRepeatForever:create(
                            transition.sequence({
                CCAnimate:create(tempAnimation), CCDelayTime:create(2.0)
            })))
    end

    -- Character Info Plaques (Play Time & Bonds) using ChatGPT-generated ninja banner plate
    local plaqueW, plaqueH = 110, 23
    local plaqueY = cardBot + 50
    local function makeStatPlaque(xPos, iconKey, heading, valueText)
        local card = display.newSprite()
        card:setContentSize(CCSize(plaqueW, plaqueH))
        card:setAnchorPoint(CCPoint(0, 0))
        card:setPosition(xPos, plaqueY)
        self:addChild(card, 6)

        local bg = display.newSprite(nswos.path('record/stat_bg'))
        if bg and bg:getContentSize().width > 0 then
            local bsz = bg:getContentSize()
            bg:setScaleX(plaqueW / bsz.width)
            bg:setScaleY(plaqueH / bsz.height)
            bg:setPosition(plaqueW / 2, plaqueH / 2)
            card:addChild(bg, 0)
        end

        local ic = display.newSprite(nswos.path(iconKey))
        if ic and ic:getContentSize().width > 0 then
            ic:setScale(12 / ic:getContentSize().width)
            ic:setPosition(22, plaqueH / 2)
            card:addChild(ic, 2)
        end
        local hdr = CCLabelBMFont:create(heading, nswos.FONT)
        hdr:setColor(nswos.COLORS.gold)
        hdr:setScale(0.155 * nswos.K)
        hdr:setAnchorPoint(0, 0.5)
        hdr:setPosition(32, plaqueH - 7)
        card:addChild(hdr, 2)

        local val = CCLabelBMFont:create(valueText, nswos.FONT)
        val:setColor(nswos.COLORS.text)
        val:setScale(0.195 * nswos.K)
        val:setAnchorPoint(0, 0.5)
        val:setPosition(32, 7.5)
        card:addChild(val, 2)
    end

    local recordTime = tools.readRecordTimeFromSQL(self.selectHero)
    makeStatPlaque(cardLeft + 5, 'record/icon_time', 'BEST TIME', recordTime == '' and '00:00:00' or recordTime)
    makeStatPlaque(cardRight - 5 - plaqueW, 'record/icon_bonds', 'BONDS', tostring(winNum) .. ' WINS')

    -- Bottom skill tooltip strip below card (ChatGPT ninja info plate)
    local tipBarW, tipBarH = cardW, 20
    local tipBar = display.newSprite(nswos.path('record/tip_bg'))
    if tipBar and tipBar:getContentSize().width > 0 then
        local tsz = tipBar:getContentSize()
        tipBar:setScaleX(tipBarW / tsz.width)
        tipBar:setScaleY(tipBarH / tsz.height)
        tipBar:setPosition(display.cx, cardBot - 13)
        self:addChild(tipBar, 10)
    end
    self._skillHintLabel = CCLabelBMFont:create('Tap a skill icon to inspect', nswos.FONT)
    self._skillHintLabel:setColor(nswos.COLORS.muted)
    self._skillHintLabel:setScale(0.20 * nswos.K)
    self._skillHintLabel:setPosition(display.cx, cardBot - 13)
    self:addChild(self._skillHintLabel, 12)

    self:updateSkillGroup()
    self:scheduleUpdateWithPriorityLua(handler(self, SkillLayer.update), 0)
end

function SkillLayer:onChangeBtn()
    if self.skillGroup then self.skillGroup:removeFromParent(); self.skillGroup = nil end
    if self._ringLayer then self._ringLayer:removeFromParent(); self._ringLayer = nil end
    if self._skillHighlight then self._skillHighlight:removeFromParent(); self._skillHighlight = nil end
    if self._skillExplain then self._skillExplain:removeFromParent(); self._skillExplain = nil end
    if self._clipper then self._clipper:removeFromParent(); self._clipper = nil end
    if self._skillTipTag then self._skillTipTag:removeFromParent(); self._skillTipTag = nil end
    if self._skillHintLabel then self._skillHintLabel:setVisible(true) end
    self._activeSkillSlot = nil
    if self.changemenu then self.changemenu:removeFromParent(); self.changemenu = nil end

    local selectedHeroName = transformList[self.selectHero]
    if selectedHeroName then self.selectHero = selectedHeroName end
    self:trySetCharacterChangeButton(selectedHeroName, 2)

    local fullFrame = display.newSpriteFrame(self.selectHero .. '_full.png')
    if not fullFrame then
        fullFrame = display.newSpriteFrame(self.selectHero .. '_full')
    end
    if fullFrame then
        self._heroFull:setDisplayFrame(fullFrame)
    end
    self:updateSkillGroup()
end

function SkillLayer:updateSkillGroup()
    if self._ringLayer then self._ringLayer:removeFromParent() end
    self._ringLayer = display.newLayer()
    self:addChild(self._ringLayer, 510)

    local trayY = display.cy - 126 + 27
    local menuItems = {}
    for i = 1, 5 do
        local slot = i
        local frameName = self.selectHero .. '_skill' .. i .. '.png'
        if not display.newSpriteFrame(frameName) then
            frameName = 'None_select.png'
        end
        local norm = display.newSprite('#' .. frameName)
        local sel = display.newSprite('#' .. frameName)
        sel:setColor(ccc3(210, 210, 210))
        local item = CCMenuItemSprite:create(norm, sel, nil)
        item:registerScriptTapHandler(function()
            self:setSkillExplain(slot + 2)
        end)
        local iw = math.max(1, norm:getContentSize().width)
        item:setScale(30 / iw)
        local ox = (i - 3) * 40
        item:setPosition(display.cx + ox, trayY)
        menuItems[#menuItems + 1] = item

        -- Subtle bezel distinguishing Skill 1-3 vs Ougi 1-2
        local ringKey = (i >= 4) and 'record/ougi_ring' or 'record/skill_ring'
        local ring = display.newSprite(nswos.path(ringKey))
        if ring and ring:getContentSize().width > 0 then
            ring:setScale(33 / ring:getContentSize().width)
            ring:setPosition(display.cx + ox, trayY)
            self._ringLayer:addChild(ring, 1)
        end
    end

    self.skillGroup = ui.newMenu(menuItems)
    self.skillGroup:setPosition(0, 0)
    self:addChild(self.skillGroup, 500)
end

function SkillLayer:setSkillExplain(buttonType)
    log(string.format('[SkillLayer] setSkillExplain: hero=%s, buttonType=%s', tostring(self.selectHero), tostring(buttonType)))
    nswos.playUiSfx('skill')
    if self._skillExplain then self._skillExplain:removeFromParent(); self._skillExplain = nil end
    if self._clipper then self._clipper:removeFromParent(); self._clipper = nil end
    if self._skillTipTag then self._skillTipTag:removeFromParent(); self._skillTipTag = nil end

    local slotIdx = math.max(1, math.min(5, (buttonType or 3) - 2))
    self._activeSkillSlot = slotIdx
    if self._skillHintLabel then self._skillHintLabel:setVisible(false) end

    -- Highlight ring over active tapped skill icon
    if not self._skillHighlight then
        self._skillHighlight = display.newSprite(nswos.path('record/skill_selected'))
        if self._skillHighlight then
            self._skillHighlight:setScale(38 / self._skillHighlight:getContentSize().width)
            local p = CCFadeTo:create(0.65, 165)
            self._skillHighlight:runAction(CCRepeatForever:create(transition.sequence({p, CCFadeTo:create(0.65, 255)})))
            self:addChild(self._skillHighlight, 520)
        end
    end
    if self._skillHighlight then
        self._skillHighlight:setPosition(display.cx + (slotIdx - 3) * 40, display.cy - 126 + 27)
    end

    -- Slot label tag ("SKILL 1..3" / "OUGI 1..2") inside bottom tooltip bar
    local tagStr = (slotIdx <= 3) and ('SKILL ' .. slotIdx) or ('OUGI ' .. (slotIdx - 3))
    local tagLbl = CCLabelBMFont:create(tagStr, nswos.FONT)
    tagLbl:setColor((slotIdx >= 4) and nswos.COLORS.gold or nswos.COLORS.text)
    tagLbl:setScale(0.20 * nswos.K)
    tagLbl:setAnchorPoint(0, 0.5)
    tagLbl:setPosition(display.cx - 117 + 8, display.cy - 126 - 13)
    self._skillTipTag = tagLbl
    self:addChild(tagLbl, 610)

    local imgPath
    if buttonType == SelectButton.Type.Unlock1 then
        imgPath = 'fenglabel.png'
    elseif buttonType == SelectButton.Type.Unlock2 then
        imgPath = 'fenglabel2.png'
    else
        local skillIdx = buttonType - 2
        imgPath = self.selectHero .. '_label' .. skillIdx .. '.png'
        if not display.newSpriteFrame(imgPath) then
            if self.selectHero == 'ETMadara' then
                imgPath = 'MadaraUchiha_label' .. skillIdx .. '.png'
            elseif self.selectHero == 'SasukeRinnegan' then
                local fallbackHero = (skillIdx == 5) and 'ETMadara' or 'SasukeImmortal'
                imgPath = fallbackHero .. '_label' .. skillIdx .. '.png'
                if not display.newSpriteFrame(imgPath) then
                    imgPath = 'SasukeImmortal_label' .. skillIdx .. '.png'
                end
            elseif self.selectHero == 'MadaraUchiha' then
                imgPath = 'Pain_label' .. skillIdx .. '.png'
            elseif self.selectHero == 'MadaraSixPaths' then
                imgPath = 'Nagato_label' .. skillIdx .. '.png'
            end
        end
    end

    local sprite
    if display.newSpriteFrame(imgPath) then
        sprite = display.newSprite('#' .. imgPath)
    elseif tools.fileExists('Record/' .. imgPath) then
        sprite = display.newSprite('Record/' .. imgPath)
    end

    if not sprite then
        local noDesc = CCLabelBMFont:create(self.selectHero .. ' - ' .. tagStr, nswos.FONT)
        noDesc:setColor(nswos.COLORS.text)
        noDesc:setScale(0.20 * nswos.K)
        noDesc:setAnchorPoint(0, 0.5)
        noDesc:setPosition(display.cx - 117 + 58, display.cy - 126 - 13)
        self._skillExplain = noDesc
        self:addChild(noDesc, 610)
        return
    end

    local clipper = CCClippingNode:create()
    local clipW = 172
    local stencil = CCLayerColor:create(ccc4(255, 255, 255, 255), clipW, 20)
    stencil:setAnchorPoint(0, 0)
    stencil:setPosition(0, 0)
    clipper:setStencil(stencil)

    self._skillExplain = sprite
    self._skillExplain:setAnchorPoint(0, 0.5)
    self._skillExplain:setPosition(4, 10)

    clipper:setPosition(display.cx - 117 + 54, display.cy - 126 - 23)
    clipper:addChild(self._skillExplain)

    self._clipper = clipper
    self:addChild(clipper, 600)
end

function SkillLayer:update(dt)
    if not self._skillExplain or not self._autoMove or self._clipper == nil then return end

    local lableX = self._skillExplain:getContentSize().width

    if self._skillExplain:getPositionX() >= -lableX then
        self._skillExplain:setPositionX(self._skillExplain:getPositionX() - 0.6)
    else
        self._skillExplain:setPositionX(176)
    end
end

function SkillLayer:onCancel()
    self._skillExplain = nil
    self._buyLayer = nil
    self._fengSprite = nil
    self._fengSprite2 = nil
    self._ringLayer = nil
    self._skillHighlight = nil
    self._skillTipTag = nil
    self._skillHintLabel = nil

    self:removeFromParent()
    nswos.playUiSfx('cancel')

    director.popScene()
end

function SkillLayer:trySetCharacterChangeButton(name, level)
    log(string.format('[SkillLayer:trySetCharacterChangeButton] name=%s, transformTarget=%s, level=%s', tostring(name), tostring(name and transformList[name]), tostring(level)))
    if not level then level = 1 end
    if not name or level < 1 then return end

    if transformList[name] ~= nil then
        local formItem = nswos.makeButton({
            caption = (level == 1) and 'FORM' or ('FORM ' .. level),
            variant = 'form',
            width = 66,
            height = 20,
            sfx = 'form',
            listener = handler(self, SkillLayer.onChangeBtn)
        })
        self.changemenu = ui.newMenu({formItem})
        self.changemenu:setPosition(display.cx + 117 - 42, display.cy + 126 - 42)
        self:addChild(self.changemenu, 15)
    end
end
