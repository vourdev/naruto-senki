--
-- SelectLayer
--
local transformList = {
    ['NarutoKuramaLink'] = 'FinalNaruto',
    ['FinalNaruto'] = 'NarutoRikudou',
    ['Naruto'] = 'NarutoSage',
    ['NarutoSage'] = 'NarutoRikudo',
    ['SageNaruto'] = 'NarutoRikudo',
    ['Jiraiya'] = 'SageJiraiya',
    ['SasukeImmortal'] = 'SasukeRinnegan',
    ['ImmortalSasuke'] = 'SasukeRinnegan',
    ['MadaraEMS'] = 'MadaraUchiha',
    ['MadaraUchiha'] = 'MadaraSixPaths',
    -- keep in sync with CharacterRegistry::getTransformTarget (C++)
    ['MinatoHokage'] = 'MinatoEdoKcm',
    ['Hashirama'] = 'SageHashirama',
    ['ObitoRikudou'] = 'ObitoZetsu',
    ['ObitoWar'] = 'ObitoUnmask',
    ['Danzo'] = 'DanzoAwakened',
    ['NarutoHokage'] = 'NarutoBaryon',
    ['Momoshiki'] = 'MomoshikiImmortal',
    ['Borushiki'] = 'BorutoTBV',
    ['Kawaki'] = 'KawakiAdult',
    ['Kabuto'] = 'KabutoSageMode',
    ['Pain'] = 'PainBreakArmor',
    ['Sarada'] = 'SaradaAdult',
    ['Mitsuki'] = 'MitsukiTBV',
    ['Menma'] = 'MenmaUnmasked',
    ['LeeBruceLee'] = 'RockLeeBruceLee'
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
    self._formLevel = 1
    self.skillGroup = nil
    self.bgSprite = nil
    self.bonds = nil

    self:init()
    self:initInterface()
end

function SkillLayer:create(selectLayer) return SkillLayer.new(selectLayer) end

-- Layout (design units): character card on the left, info column on the right.
local CARD_W, CARD_H = 224, 268
local INFO_W = 214
local GAP = 16
local SKILL_PITCH, SKILL_ICON = 42, 33

function SkillLayer:layout()
    local total = CARD_W + GAP + INFO_W
    local left = display.cx - total / 2
    local L = {}
    L.cardCX = left + CARD_W / 2
    L.cardCY = display.cy - 2
    L.cardLeft, L.cardRight = left, left + CARD_W
    L.cardBot, L.cardTop = L.cardCY - CARD_H / 2, L.cardCY + CARD_H / 2
    L.trayY = L.cardBot + 26
    L.infoLeft = left + CARD_W + GAP
    L.infoCX = L.infoLeft + INFO_W / 2
    return L
end

function SkillLayer:init()
    log('Initial SkillLayer')
    nswos.overrideFrames() -- rank cards (skill_bg1..6)
    nswos.playUiSfx('popup_open')

    -- Chrome: drifting fog and the leaf back button (no title)
    nswos.addFogs(self, -3, -2)

    local back = ui.newMenu({nswos.imageItem('menu/back_btn', 0.12, handler(self, SkillLayer.onCancel))})
    back:setPosition(nswos.u(24), display.height - nswos.u(18))
    self:addChild(back, 5)

    self._activeSkillSlot = nil
    self._skillHighlight = nil
    self._skillTipTag = nil
    self._skillHintLabel = nil
    self.L = self:layout()

    return true
end

local function label(text, font, height, color, anchorX)
    local l = CCLabelBMFont:create(text, font)
    l:setScale(nswos.textScale(font, height))
    if color then l:setColor(color) end
    l:setAnchorPoint(anchorX or 0.5, 0.5)
    return l
end

function SkillLayer:initInterface()
    if self._selectLayer then self.selectHero = self._selectLayer.selectHero end
    log(string.format('[SkillLayer] initInterface: selectHero=%s', tostring(self.selectHero)))
    local L = self.L
    local T = nswos.TYPE

    self:addChild(nswos.cover('menu/menu_bg'), -5)

    local winNum = tools.readWinNumFromSQL(self.selectHero)

    local rankKey, isBlink, skillbg_src
    if winNum >= 300 then skillbg_src, rankKey, isBlink = 'skill_bg6.png', 'SSS', true
    elseif winNum >= 200 then skillbg_src, rankKey, isBlink = 'skill_bg5.png', 'SS', true
    elseif winNum >= 100 then skillbg_src, rankKey, isBlink = 'skill_bg4.png', 'S', true
    elseif winNum >= 50 then skillbg_src, rankKey = 'skill_bg3.png', 'A'
    elseif winNum >= 25 then skillbg_src, rankKey = 'skill_bg2.png', 'B'
    else skillbg_src, rankKey = 'skill_bg1.png', 'C' end

    -- ---- character card (left)
    local skill_bg = nswos.sprite('record/card_bg', 0.215, L.cardCX, L.cardCY)
    if skill_bg then
        local sz = skill_bg:getContentSize()
        skill_bg:setScaleX(CARD_W / sz.width)
        skill_bg:setScaleY(CARD_H / sz.height)
    else
        skill_bg = display.newSprite('#' .. skillbg_src, L.cardCX, L.cardCY)
    end
    self:addChild(skill_bg, 2)
    self.bgSprite = skill_bg

    self._baseHero = self.selectHero
    self._formLevel = 1
    self:trySetCharacterChangeButton(self.selectHero)
    self:trySetSkinButton()

    -- header band of the card art (top ~26 units): "RANK" + badge left, FORM button right
    -- centred in the header band (gold rim on top, divider line ~30 units down)
    local headerY = L.cardTop - 17.5
    local rankCaption = label('RANK', nswos.FONT, 11, nswos.COLORS.text, 0)
    rankCaption:setPosition(L.cardLeft + 24, headerY)
    self:addChild(rankCaption, 11)
    -- visible box of the rank letters inside their 260 x 112 art (left, right)
    local RANK_BOX = {C = {89, 174}, B = {65, 176}, A = {85, 177}, S = {65, 161}, SS = {49, 189}, SSS = {28, 211}}
    local rankBadge = display.newSprite(nswos.path('result/rank_' .. rankKey))
    if rankBadge and rankBadge:getContentSize().height > 0 then
        local box = RANK_BOX[rankKey] or {0, 260}
        local sz = rankBadge:getContentSize()
        local k = sz.width / 260
        -- letters occupy rows 20..102 of the 112 px art: anchor on their visual centre
        rankBadge:setAnchorPoint(box[1] * k / sz.width, 1 - 61 / 112)
        rankBadge:setScale(21 / sz.height)
        rankBadge:setPosition(L.cardLeft + 24 + rankCaption:getContentSize().width * rankCaption:getScale() + 5, headerY + 1.2) -- measured on device: the letter art sits ~1 unit low
        self:addChild(rankBadge, 11)
    end

    local portraitBot = L.trayY + SKILL_ICON / 2 + 6
    local portH = (L.cardTop - 30) - portraitBot
    local clipStencil = CCLayerColor:create(ccc4(255, 255, 255, 255), CARD_W - 8, portH)
    clipStencil:setPosition(L.cardLeft + 4, portraitBot)
    local portraitClipper = CCClippingNode:create()
    portraitClipper:setStencil(clipStencil)
    local portFade = CCLayerGradient:create(ccc4(18, 12, 16, 230), ccc4(18, 12, 16, 0), CCPoint(0, 1))
    portFade:setContentSize(CCSize(CARD_W - 8, 30))
    portFade:setPosition(L.cardLeft + 4, portraitBot)
    portraitClipper:addChild(portFade, 3)
    self:addChild(portraitClipper, 4)
    self._portraitClipper = portraitClipper

    local function applyCardPortrait(hero)
        if self._heroFull then
            self._heroFull:removeFromParent()
            self._heroFull = nil
        end
        local HALF_ALIAS = {
            NarutoSage = 'SageNaruto',
            NarutoRikudo = 'NarutoRikudou',
            JiraiyaSage = 'SageJiraiya',
            SasukeImmortal = 'ImmortalSasuke',
            HokageMinato = 'MinatoHokage',
        }
        local uiName = HALF_ALIAS[hero] or hero
        local key = 'hero/half/' .. tostring(uiName)
        if NswosAssets and NswosAssets.ratio and NswosAssets.ratio[key] then
            local sp = nswos.sprite(key, 1.0)
            if sp then
                local sz = sp:getContentSize()
                sp:setAnchorPoint(0.5, 1)
                sp:setPosition(L.cardCX, L.cardTop - 22)
                local targetH = portH * 1.48
                sp:setScale(math.min(targetH / math.max(1, sz.height), (CARD_W - 12) / math.max(1, sz.width * 0.72)))
                self._portraitClipper:addChild(sp, 1)
                self._heroFull = sp
                return
            end
        end
        local fallbackKey = 'hero/half/Naruto'
        if NswosAssets and NswosAssets.ratio and NswosAssets.ratio[fallbackKey] then
            local sp = nswos.sprite(fallbackKey, 1.0)
            if sp then
                local sz = sp:getContentSize()
                sp:setAnchorPoint(0.5, 1)
                sp:setPosition(L.cardCX, L.cardTop - 22)
                local targetH = portH * 1.48
                sp:setScale(math.min(targetH / math.max(1, sz.height), (CARD_W - 12) / math.max(1, sz.width * 0.72)))
                self._portraitClipper:addChild(sp, 1)
                self._heroFull = sp
            end
        end
    end
    self._applyCardPortrait = applyCardPortrait
    applyCardPortrait(self.selectHero)

    if isBlink then
        local blink = display.newSprite('#skill_blink6.png', L.cardCX, L.cardCY)
        blink:setScaleX(CARD_W / math.max(1, blink:getContentSize().width))
        blink:setScaleY(CARD_H / math.max(1, blink:getContentSize().height))
        self:addChild(blink, 9)
        local tempArray = CCArray:create()
        for i = 1, 6 do tempArray:addObject(display.newSpriteFrame('skill_blink' .. i .. '.png')) end
        local anim = CCAnimation:createWithSpriteFrames(tempArray, 0.1)
        blink:runAction(CCRepeatForever:create(transition.sequence({CCAnimate:create(anim), CCDelayTime:create(2.0)})))
    end

    -- ---- info column (right)
    local _, latin = HeroDisplayConfig.resolve(self.selectHero)
    local nameLbl = CCLabelBMFont:create(latin or self.selectHero, 'Fonts/nswos_heroname.fnt')
    local nameScale = nswos.textScale('Fonts/nswos_heroname.fnt', 24)
    nameScale = math.min(nameScale, INFO_W / math.max(1, nameLbl:getContentSize().width))
    nameLbl:setScale(nameScale)
    nameLbl:setAnchorPoint(0, 0.5)
    nameLbl:setPosition(L.infoLeft, L.cardTop - 18)
    self:addChild(nameLbl, 11)
    self._nameLabel = nameLbl

    local line = nswos.sprite('select/line', 0.3, L.infoCX, L.cardTop - 38)
    line:setScaleX(INFO_W / line:getContentSize().width)
    self:addChild(line, 10)

    -- gold
    local goldY = L.cardTop - 58
    local coinIcon = display.newSprite(nswos.path('record/icon_coin'))
    if coinIcon and coinIcon:getContentSize().width > 0 then
        coinIcon:setScale(18 / coinIcon:getContentSize().width)
        coinIcon:setPosition(L.infoLeft + 10, goldY)
        self:addChild(coinIcon, 11)
    end
    self.coinLabel = label(tostring(tools.readCoinFromSQL()), nswos.FONT, T.heading, nswos.COLORS.gold, 0)
    self.coinLabel:setPosition(L.infoLeft + 26, goldY)
    self:addChild(self.coinLabel, 11)

    -- stat plaques (best time, bonds)
    local plaqueW, plaqueH = INFO_W, 36
    local function makeStatPlaque(y, iconKey, heading, valueText)
        local bg = display.newSprite(nswos.path('record/stat_bg'))
        if bg and bg:getContentSize().width > 0 then
            local bsz = bg:getContentSize()
            bg:setScaleX(plaqueW / bsz.width)
            bg:setScaleY(plaqueH / bsz.height)
            bg:setPosition(L.infoCX, y)
            self:addChild(bg, 6)
        end
        local ic = display.newSprite(nswos.path(iconKey))
        if ic and ic:getContentSize().width > 0 then
            ic:setScale(16 / ic:getContentSize().width)
            ic:setPosition(L.infoLeft + 30, y)
            self:addChild(ic, 7)
        end
        local hdr = label(heading, nswos.FONT, T.caption, nswos.COLORS.gold, 0)
        hdr:setPosition(L.infoLeft + 46, y + 7)
        self:addChild(hdr, 7)
        local val = label(valueText, nswos.FONT, T.body, nswos.COLORS.text, 0)
        val:setPosition(L.infoLeft + 46, y - 6)
        self:addChild(val, 7)
    end
    local recordTime = tools.readRecordTimeFromSQL(self.selectHero)
    makeStatPlaque(L.cardTop - 92, 'record/icon_time', 'BEST TIME', recordTime == '' and '00:00:00' or recordTime)
    makeStatPlaque(L.cardTop - 132, 'record/icon_bonds', 'BONDS', tostring(winNum) .. ' WINS')

    -- skill info box
    local boxTop, boxBot = L.cardTop - 152, L.cardBot
    self._infoBox = {top = boxTop, bot = boxBot}
    local box = display.newSprite(nswos.path('record/info_box'))
    if box and box:getContentSize().width > 0 then
        local tsz = box:getContentSize()
        box:setScaleX(INFO_W / tsz.width)
        box:setScaleY((boxTop - boxBot) / tsz.height)
        box:setPosition(L.infoCX, (boxTop + boxBot) / 2)
        self:addChild(box, 6)
    end
    self._skillHintLabel = label('Tap a skill icon to inspect', nswos.FONT, T.body, nswos.COLORS.muted)
    self._skillHintLabel:setPosition(L.infoCX, (boxTop + boxBot) / 2)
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

    -- FORM cycles base -> each transform -> back to base
    local selectedHeroName = transformList[self.selectHero]
    if selectedHeroName then
        self._formLevel = (self._formLevel or 1) + 1
    else
        selectedHeroName = self._baseHero or self.selectHero
        self._formLevel = 1
    end
    self.selectHero = selectedHeroName
    self:trySetCharacterChangeButton(selectedHeroName, self._formLevel)

    if self._applyCardPortrait then
        self._applyCardPortrait(self.selectHero)
    end
    if self._nameLabel then
        local _, latin = HeroDisplayConfig.resolve(self.selectHero)
        self._nameLabel:setString(latin or self.selectHero)
    end
    self:updateSkillGroup()
end

function SkillLayer:onSkinBtn()
    if not HeroSkins then return end
    local currentBase = self._baseHero or self.selectHero
    local canonBase = HeroSkins.baseOf(currentBase)
    if not HeroSkins.forHero(canonBase) then return end
    local nextHero = HeroSkins.nextSkin(canonBase, currentBase)

    if self.skillGroup then self.skillGroup:removeFromParent(); self.skillGroup = nil end
    if self._ringLayer then self._ringLayer:removeFromParent(); self._ringLayer = nil end
    if self._skillHighlight then self._skillHighlight:removeFromParent(); self._skillHighlight = nil end
    if self._skillExplain then self._skillExplain:removeFromParent(); self._skillExplain = nil end
    if self._clipper then self._clipper:removeFromParent(); self._clipper = nil end
    if self._skillTipTag then self._skillTipTag:removeFromParent(); self._skillTipTag = nil end
    if self._skillHintLabel then self._skillHintLabel:setVisible(true) end
    self._activeSkillSlot = nil
    if self.changemenu then self.changemenu:removeFromParent(); self.changemenu = nil end
    if self.skinmenu then self.skinmenu:removeFromParent(); self.skinmenu = nil end

    self._baseHero = nextHero
    self._formLevel = 1
    self.selectHero = nextHero
    if self._selectLayer and self._selectLayer.setSkin then
        self._selectLayer:setSkin(canonBase, nextHero, false)
    end
    self:trySetCharacterChangeButton(nextHero, 1)
    self:trySetSkinButton()

    if self._applyCardPortrait then
        self._applyCardPortrait(self.selectHero)
    end
    if self._nameLabel then
        local _, latin = HeroDisplayConfig.resolve(self.selectHero)
        self._nameLabel:setString(latin or self.selectHero)
    end
    self:updateSkillGroup()
end

local FOUR_SKILL_HEROES = { NagatoKid = true }

local function skillCountFor(hero)
    return FOUR_SKILL_HEROES[hero] and 4 or 5
end

function SkillLayer:skillX(i)
    local n = skillCountFor(self.selectHero)
    return self.L.cardCX + (i - (n + 1) / 2) * SKILL_PITCH
end

function SkillLayer:updateSkillGroup()
    if self._ringLayer then self._ringLayer:removeFromParent() end
    self._ringLayer = display.newLayer()
    self:addChild(self._ringLayer, 510)

    local trayY = self.L.trayY
    local menuItems = {}
    local nSkills = skillCountFor(self.selectHero)
    for i = 1, nSkills do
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
        item:setScale(SKILL_ICON / math.max(1, norm:getContentSize().width))
        item:setPosition(self:skillX(i), trayY)
        menuItems[#menuItems + 1] = item

        local ringKey = (i >= 4) and 'record/ougi_ring' or 'record/skill_ring'
        local ring = display.newSprite(nswos.path(ringKey))
        if ring and ring:getContentSize().width > 0 then
            ring:setScale((SKILL_ICON + 4) / ring:getContentSize().width)
            ring:setPosition(self:skillX(i), trayY)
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

    local L, T = self.L, nswos.TYPE
    local box = self._infoBox
    local slotIdx = math.max(1, math.min(skillCountFor(self.selectHero), (buttonType or 3) - 2))
    self._activeSkillSlot = slotIdx
    if self._skillHintLabel then self._skillHintLabel:setVisible(false) end

    if not self._skillHighlight then
        self._skillHighlight = display.newSprite(nswos.path('record/skill_selected'))
        if self._skillHighlight then
            self._skillHighlight:setScale((SKILL_ICON + 9) / self._skillHighlight:getContentSize().width)
            local p = CCFadeTo:create(0.65, 165)
            self._skillHighlight:runAction(CCRepeatForever:create(transition.sequence({p, CCFadeTo:create(0.65, 255)})))
            self:addChild(self._skillHighlight, 520)
        end
    end
    if self._skillHighlight then
        self._skillHighlight:setPosition(self:skillX(slotIdx), L.trayY)
    end

    -- structured skill card: heading + type in the top band, stats in the middle,
    -- unlock / cooldown note in the bottom band (data from the unit XML)
    local tagStr = (slotIdx <= 3) and ('SKILL ' .. slotIdx) or ('OUGI ' .. (slotIdx - 3))
    local info = SkillLayer.readSkillData(self.selectHero, slotIdx)
    local layer = display.newNode()
    self:addChild(layer, 610)
    self._skillExplain = layer

    local x0, x1 = L.infoLeft + 24, L.infoLeft + INFO_W - 24
    local headerY = box.top - 11.5
    local heading = label(tagStr, nswos.FONT, 11.5, (slotIdx >= 4) and nswos.COLORS.gold or nswos.COLORS.text, 0)
    heading:setPosition(x0, headerY)
    layer:addChild(heading)
    local typeLbl = label(info.typeName, nswos.FONT, 8.8, nswos.COLORS.gold, 1)
    local headW = heading:getContentSize().width * heading:getScaleX()
    local maxTypeW = math.max(40, (x1 - x0) - headW - 8)
    local typeW = typeLbl:getContentSize().width * typeLbl:getScaleX()
    if typeW > maxTypeW then
        typeLbl:setScale(typeLbl:getScale() * (maxTypeW / typeW))
    end
    typeLbl:setPosition(x1, headerY)
    layer:addChild(typeLbl)

    local rows = {
        {'DAMAGE', info.damage},
        {'COOLDOWN', info.cooldown},
        {'RANGE', info.range},
    }
    for r, row in ipairs(rows) do
        local y = box.top - 41 - (r - 1) * 18.5
        local k = label(row[1], nswos.FONT, T.caption, nswos.COLORS.muted, 0)
        k:setPosition(x0, y)
        layer:addChild(k)
        local v = label(row[2], nswos.FONT, T.body, nswos.COLORS.text, 1)
        v:setPosition(x1, y)
        layer:addChild(v)
    end

    local note = (slotIdx == 4) and 'Unlocks at LV2 - uses chakra'
        or ((slotIdx == 5) and 'Unlocks at LV4 - uses chakra' or 'Ready from the start')
    local noteLbl = label(note, nswos.FONT, T.caption, nswos.COLORS.muted)
    noteLbl:setPosition(L.infoCX, box.bot + 10.5)
    layer:addChild(noteLbl)
end

-- type names for the attackType values used by the unit XMLs
local SKILL_TYPES = {
    aAttack = 'AREA ATTACK', cAttack = 'CLOSE ATTACK', oAttack = 'FRONT ATTACK', sAttack = 'SPECIAL ATTACK',
    bAttack = 'ATTACK', abAttack = 'AREA ATTACK', fAttack = 'ATTACK', Bullet = 'PROJECTILE', bullet = 'PROJECTILE',
    Summon = 'SUMMON', summon = 'SUMMON', Command = 'TECHNIQUE', Genjutsu = 'GENJUTSU', Transform = 'TRANSFORM',
    GroupHeal = 'TEAM HEAL', GroupBuff = 'TEAM BUFF',
}

--- skill data (type, damage, cooldown, range) of skill `slot` (1-5) from Unit/Ninja/<hero>/<hero>.xml
function SkillLayer.readSkillData(hero, slot)
    local out = {typeName = '', damage = '-', cooldown = '-', range = '-'}
    local path = string.format('Unit/Ninja/%s/%s.xml', hero, hero)
    local ok, str = pcall(function() return CCString:createWithContentsOfFile(path) end)
    local xml = ok and str and str:getCString() or nil
    if not xml or xml == '' then return out end
    local block = xml:match('<action name="skill0' .. slot .. '">%s*<data>(.-)</data>')
    if not block then return out end
    local function p(t) return block:match('type="' .. t .. '">%s*([^<]-)%s*<') end
    local atype = p('attackType') or ''
    out.typeName = SKILL_TYPES[atype] or (atype:lower():find('buff') and 'BUFF' or atype:upper())
    local dmg = tonumber(p('attackValue') or '')
    if dmg and dmg > 0 then out.damage = tostring(dmg) end
    local cd = tonumber(p('cd') or p('coldDown') or '')
    if cd and cd > 1 then out.cooldown = math.floor(cd) .. ' s' elseif slot >= 4 then out.cooldown = 'Chakra' end
    local rng = tonumber(p('attackRangeX') or '')
    if rng and rng > 0 then out.range = tostring(rng) end
    return out
end

function SkillLayer:update(dt)
    if not self._skillExplain or not self._autoMove or self._clipper == nil or not self._skillExplain.getScaleX then return end

    local lableX = self._skillExplain:getContentSize().width * self._skillExplain:getScaleX()
    if lableX <= (self._scrollWidth or 176) - 8 then return end -- fits: no scrolling

    if self._skillExplain:getPositionX() >= -lableX then
        self._skillExplain:setPositionX(self._skillExplain:getPositionX() - 0.6)
    else
        self._skillExplain:setPositionX(self._scrollWidth or 176)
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

function SkillLayer:trySetSkinButton()
    if self.skinmenu then self.skinmenu:removeFromParent(); self.skinmenu = nil end
    if not HeroSkins then return end
    local target = self._baseHero or self.selectHero
    if not HeroSkins.forHero(target) then return end
    local skinItem = nswos.makeButton({
        caption = 'SKIN',
        variant = 'form',
        width = 56,
        height = 19,
        textHeight = 10,
        sfx = 'click',
        listener = handler(self, SkillLayer.onSkinBtn)
    })
    self.skinmenu = ui.newMenu({skinItem})
    self.skinmenu:setPosition(self.L.cardRight - 24 - 32 - 64, self.L.cardTop - 17.5)
    self:addChild(self.skinmenu, 15)
end

function SkillLayer:trySetCharacterChangeButton(name, level)
    log(string.format('[SkillLayer:trySetCharacterChangeButton] name=%s, transformTarget=%s, level=%s', tostring(name), tostring(name and transformList[name]), tostring(level)))
    if not level then level = 1 end
    if not name or level < 1 then return end

    if transformList[name] ~= nil or level > 1 then
        local formItem = nswos.makeButton({
            caption = 'FORM ' .. level,
            variant = 'form',
            width = 64,
            height = 19,
            textHeight = 10,
            sfx = 'form',
            listener = handler(self, SkillLayer.onChangeBtn)
        })
        self.changemenu = ui.newMenu({formItem})
        -- mirror of the RANK caption: same header line, same 24-unit inset from the card edge
        self.changemenu:setPosition(self.L.cardRight - 24 - 32, self.L.cardTop - 17.5)
        self:addChild(self.changemenu, 15)
    end
end
