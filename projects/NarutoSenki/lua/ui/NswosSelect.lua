--
-- NSWOS look for the character select screen (methods added to SelectLayer).
-- Layout and motion follow NSWOS Ninja Legends lua/ui/SelectLayer.lua (3v3 screen);
-- the pick logic stays in SelectLayer.lua.
--
local u = nswos.u
local TEX_LOCAL = UI_TEX_TYPE_LOCAL or 0

NswosSelect = {
    SEL_SCALE = 0.27,          -- diamond buttons
    COLS = 8,
    ROWS = 3,
    GROUP_GAP = 8,             -- gap between the 4+4 column groups
    ROW_PITCH = 52,            -- room for the section labels above each row
}

-- diamond size and column pitch in BlackSoul design units
function NswosSelect.cell()
    return 176 * NswosSelect.SEL_SCALE * nswos.K, u(46)
end

--- background, drifting clouds, title, 1P / COM marks, mystery COM silhouette, back button
function SelectLayer:buildNswosChrome()
    local width, height = display.width, display.height
    self:addChild(nswos.cover('select/bg'), -5)

    local cloudOne = nswos.sprite('select/cloud_one', 0.72)
    cloudOne:setAnchorPoint(0, 0)
    cloudOne:setOpacity(230)
    cloudOne:setPosition(width - u(1087), u(28))
    local m1 = CCMoveBy:create(12, CCPoint(u(296), 0))
    cloudOne:runAction(CCRepeatForever:create(transition.sequence({m1, m1:reverse()})))
    self:addChild(cloudOne, -4)

    local cloudTwo = nswos.sprite('select/cloud_two', 0.72)
    cloudTwo:setAnchorPoint(0, 0)
    cloudTwo:setOpacity(230)
    cloudTwo:setPosition(width + u(2), u(40))
    local m2 = CCMoveBy:create(12, CCPoint(-u(360), 0))
    cloudTwo:runAction(CCRepeatForever:create(transition.sequence({m2, m2:reverse()})))
    self:addChild(cloudTwo, -4)

    self:addChild(nswos.sprite('select/line', 0.465, display.cx, display.cy + u(136)), 1)
    self:addChild(nswos.sprite('select/title', 0.315, display.cx, display.cy + u(158)), 1)

    local p1 = nswos.sprite('select/1p_font', 0.35)
    p1:setAnchorPoint(0, 0)
    p1:setPosition(u(77), u(266))
    self:addChild(p1, 2)

    local com = nswos.sprite('select/com_font', 0.35)
    com:setAnchorPoint(0, 0)
    com:setPosition(width - u(130), u(266))
    self:addChild(com, 1)

    local unknown = nswos.sprite('select/unknown', 0.366)
    unknown:setAnchorPoint(0, 0)
    unknown:setPosition(width - u(320), -u(29))
    self:addChild(unknown, 1)
    self._unknownHalf = unknown

    local back = ui.newMenu({nswos.imageItem('menu/back_btn', 0.12, backToStartMenu)})
    back:setPosition(u(24), height - u(18))
    self:addChild(back, 10)
end

--- NSWOS text button: smoke strip + brush caption
function NswosSelect.textButton(caption, listener)
    local item = nswos.imageItem('select/button_bg', 0.14, listener)
    local label = CCLabelBMFont:create(caption, nswos.FONT)
    local size = item:getContentSize()
    label:setPosition(size.width / 2, size.height / 2)
    label:setScale(0.34 * nswos.K / item:getScale())
    item:addChild(label)
    return item
end

--- page arrows on both sides of the grid, bobbing like NSWOS
function SelectLayer:buildPageArrows(leftX, rightX, y)
    local function arrow(key, x, dx, step)
        local menu = ui.newMenu({nswos.imageItem(key, 0.055, function()
            local target = self.currentPage + step
            if target < 1 then target = self.pageNum elseif target > self.pageNum then target = 1 end
            self:onPageButtonClick(target)
        end)})
        menu:setPosition(x, y)
        local move = CCMoveBy:create(1, CCPoint(dx, 0))
        menu:runAction(CCRepeatForever:create(transition.sequence({move, move:reverse()})))
        self:addChild(menu, 10)
    end
    arrow('select/arrow_l', leftX, -8, -1)
    arrow('select/arrow_r', rightX, 8, 1)
end

--- full-body preview of `hero` on the left; NSWOS art slides up from below with the gold rings
function SelectLayer:showPreview(hero, animated)
    if self._heroHalfImage then self._heroHalfImage:removeFromParent() end
    if self._heroName then self._heroName:removeFromParent() self._heroName = nil end

    local key = 'hero/half/' .. tostring(hero)
    local image
    if NswosAssets.ratio[key] then
        image = nswos.sprite(key, 0.358)
        image:setAnchorPoint(0, 0)
        image:setPosition(-u(116), -u(27))
    elseif hero and display.newSpriteFrame(hero .. '_half.png') then
        -- no NSWOS art: the BlackSoul bust, sized like the NSWOS figure
        image = display.newSprite('#' .. hero .. '_half.png')
        image:setAnchorPoint(0.5, 0)
        image:setScale(math.min(1.25, 250 / image:getContentSize().height))
        image:setPosition(u(110), 0)
    else
        image = display.newSprite()
    end
    self:addChild(image, 1)
    self._heroHalfImage = image

    if animated then
        image:setPositionY(image:getPositionY() - u(320))
        image:runAction(transition.sequence({
            CCDelayTime:create(0.4), CCMoveBy:create(0.4, CCPoint(0, u(320)))
        }))

        if not self._circleAnimating then
            local circle = nswos.sprite('select/circle', 0.45, u(92), u(154))
            self:addChild(circle, 1)
            self._circleAnimating = true
            circle:runAction(transition.sequence({
                CCRotateBy:create(0.5, 140),
                CCCallFunc:create(function()
                    circle:removeFromParent()
                    self._circleAnimating = false
                end)
            }))
        end
        local circle2 = nswos.sprite('select/circle2', 0.66, u(92), u(154))
        self:addChild(circle2, 1)
        circle2:runAction(transition.sequence({CCDelayTime:create(0.5), CCCallFunc:create(function()
            circle2:removeFromParent()
        end)}))
    end

    self:showHeroName(hero, animated and 0.4 or 0)
end

--- hero name in the NSWOS brush font, family name above given name ("UZUMAKI / NARUTO")
function SelectLayer:showHeroName(hero, delay)
    local _, latin = HeroDisplayConfig.resolve(hero)
    latin = latin or tostring(hero)
    local text = latin:gsub(' ', '\n', 1)
    local label = CCLabelBMFont:create(text, 'Fonts/nswos_heroname.fnt', 600, 1)
    label:setAnchorPoint(0.5, 0.5)
    label:setPosition(u(97), u(80))
    local base = 0.42 * nswos.K
    local width = label:getContentSize().width * base
    if width > 170 then base = base * 170 / width end
    label:setScale(base)
    self:addChild(label, 6)
    self._heroName = label
    if delay > 0 then
        label:setOpacity(0)
        label:setScale(base * 1.3)
        label:runAction(transition.sequence({
            CCDelayTime:create(delay),
            CCSpawn:createWithTwoActions(CCFadeIn:create(0.4), CCScaleTo:create(0.2, base))
        }))
    end
end

--- 1P (red) / COM (green) brackets around the hovered diamond, fading like NSWOS
function SelectLayer:nswosCursorKey()
    if self.enableCustomSelect and self._playerSelect then return 'select/com_select' end
    return 'select/1p_select'
end

function SelectLayer:createCursor(key)
    local cursor = nswos.sprite(key, 0.255)
    local fade = CCFadeIn:create(0.6)
    cursor:runAction(CCRepeatForever:create(transition.sequence({fade, fade:reverse()})))
    cursor._key = key
    return cursor
end

--- diamond button for `charName` (the empty diamond for 'None')
function NswosSelect.createButton(charName)
    local key = 'hero/sel/' .. tostring(charName)
    if not NswosAssets.ratio[key] then key = 'hero/sel/None' end
    local button = SelectButton.new()
    local path = nswos.path(key)
    button:loadTextures(path, path, nil, TEX_LOCAL)
    button:setAnchorPoint(CCPoint(0.5, 0.5))
    button:setScale(nswos.scale(key, NswosSelect.SEL_SCALE))
    button._nswos = true
    return button
end

--- team bar (custom select): slots for the COM team mates under "Team Select"
function SelectLayer:buildNswosTeamBar(slots)
    local bar = display.newLayer()
    local cx, y = display.cx, 218
    bar:addChild(nswos.sprite('select/team_bg', 0.225, cx, y))
    bar:addChild(nswos.sprite('select/team_font', 0.26, cx, y + 30))
    local pitch = 46
    for n = 1, slots do
        local x = cx + (n - (slots + 1) / 2) * pitch
        local slot = nswos.sprite('hero/sel/None', 0.22, x, y - 2)
        bar:addChild(slot)
        self['_comSelector' .. n] = slot

        local label = CCLabelBMFont:create('COM', nswos.FONT)
        label:setScale(0.26 * nswos.K)
        label:setPosition(x, y - 24)
        bar:addChild(label)
        self['_comLabel' .. n] = label
    end
    self:addChild(bar, 50)
end

function NswosSelect.setSlotHero(slot, hero)
    if not slot then return end
    local key = hero and ('hero/sel/' .. hero) or 'hero/sel/None'
    if not NswosAssets.ratio[key] then key = 'hero/sel/None' end
    local tex = CCTextureCache:sharedTextureCache():addImage(nswos.path(key))
    if tex then
        slot:setTexture(tex)
        local size = tex:getContentSize()
        slot:setTextureRect(CCRect(0, 0, size.width, size.height))
        slot:setScale(nswos.scale(key, 0.22))
    end
end

function NswosSelect.setComLabel(label, picked)
    if not label then return end
    label:stopAllActions()
    label:setOpacity(255)
    label:setColor(picked and nswos.GOLD or ccc3(255, 255, 255))
end
