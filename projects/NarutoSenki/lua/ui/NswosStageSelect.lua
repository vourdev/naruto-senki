--
-- Shared stage select modal (used by offline SelectLayer and Online RoomLayer).
-- Layout: big stage preview, title-case stage banner between two toad statues,
-- 10 x 4 icon grid (maps 1..30 + RANDOM at slot 31 + none.png), "Select Stage" brush title,
-- bamboo leaves on both sides. Tap an icon to preview; tap the highlighted icon again to confirm.
--
NswosStageSelect = {}

NswosStageSelect.MAP_NAMES = {
    [0]  = "RANDOM STAGE",
    [1]  = "HIDDEN LEAF FOREST",
    [2]  = "FOREST OF QUIET MOVEMENT",
    [3]  = "MOONLIGHT FOREST",
    [4]  = "SUNAGAKURE DESERT",
    [5]  = "GREAT STONE CRAGS",
    [6]  = "TRAINING FIELD",
    [7]  = "CRACKED EARTH BATTLEFIELD",
    [8]  = "WASTELAND FRONTIER",
    [9]  = "DARK NIGHT FOREST",
    [10] = "VALLEY OF THE END",
    [11] = "BLAZING MAGMA ROOTS",
    [12] = "MIST BATTLEFIELD",
    [13] = "CRIMSON MAGMA CAVE",
    [14] = "HIDDEN RAIN FALLS",
    [15] = "SACRED GOD TREE ROOTS",
    [16] = "RUINED KONOHA GATE",
    [17] = "CAVE ABOVE THE FOREST OF QUIET",
    [18] = "SHATTERED WAR ZONE",
    [19] = "DESTROYED KONOHA STREET",
    [20] = "SUNNY KONOHA ROAD",
    [21] = "LAND OF IRON SNOWFIELD",
    [22] = "BRIDGE OVER MIST",
    [23] = "TWILIGHT FOREST HILL",
    [24] = "STORMY BATTLEFIELD",
    [25] = "TSUKUYOMI CRIMSON SHRINE",
    [26] = "INFINITE TSUKUYOMI DESERT",
    [27] = "VOLCANIC WASTELAND",
    [28] = "MOONLIT RUINS",
    [29] = "RUINED STONE COURTYARD",
    [30] = "KAGUYA ICE DIMENSION",
}

function NswosStageSelect.formatName(mapId)
    local name = (NswosStageSelect.MAP_NAMES[mapId] or string.format("STAGE %d", mapId)):lower()
    name = name:gsub("(%a)([%w']*)", function(a, b) return a:upper() .. b end)
    return (name:gsub(" Of ", " of "):gsub(" The ", " the "))
end

--- Create and mount the stage select overlay onto `opts.parent`.
-- opts: {
--   parent (CCNode), initialMapId (0..30, default 1),
--   showBack (bool), zOrder (default 1000),
--   onSelect (fn(mapId)), onConfirm (fn(mapId, layer)), onCancel (fn(layer))
-- }
function NswosStageSelect.create(opts)
    local parent = opts.parent
    local width, height = display.width, display.height
    local layer = CCLayer:create()
    layer:setTouchEnabled(true)
    layer:registerScriptTouchHandler(function()
        return true -- swallow touches behind stage modal
    end, false, -190, true)
    parent:addChild(layer, opts.zOrder or 1000)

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

    local previewW, previewH = 420 * k, 154 * k
    local previewY = gridTopY + iconH / 2 + 16 * k + previewH / 2
    local nameBar = nswos.sprite('map/name_bg', 0.40)
    nameBar:setScale(nswos.scale('map/name_bg', 0.40) * k * 398 / 361)
    nameBar:setPosition(display.cx, gridTopY + iconH / 2 + 14 * k)
    layer:addChild(nameBar, 4)

    local frogL = nswos.sprite('map/frog1', 0.25)
    frogL:setScale(frogL:getScale() * k)
    frogL:setPosition(display.cx - 214 * k, nameBar:getPositionY() + 3 * k)
    layer:addChild(frogL, 5)
    local frogR = nswos.sprite('map/frog2', 0.25)
    frogR:setScale(frogR:getScale() * k)
    frogR:setPosition(display.cx + 224 * k, nameBar:getPositionY() + 1 * k)
    layer:addChild(frogR, 5)

    local selectedLabel = CCLabelBMFont:create('', 'Fonts/nswos_reggae.fnt')
    selectedLabel:setAnchorPoint(CCPoint(0.5, 0.5))
    local baseLabelScale = nswos.textScale('Fonts/nswos_reggae.fnt', 11.2) * k
    selectedLabel:setScale(baseLabelScale)
    -- nswos_reggae glyphs have yoffset=18 in a 72px line, so +2.5*k centers them visually inside nameBar
    selectedLabel:setPosition(display.cx, nameBar:getPositionY() + 2.5 * k)
    layer:addChild(selectedLabel, 6)

    local function updateSelectedLabel(titleText)
        selectedLabel:setString(titleText)
        local rawW = math.max(1, selectedLabel:getContentSize().width)
        local maxW = 316 * k
        selectedLabel:setScale(math.min(baseLabelScale, maxW / rawW))
    end

    local bigPreview = nswos.sprite('map/preview_1', 0.72)
    bigPreview:setPosition(display.cx, previewY)
    layer:addChild(bigPreview, 3)

    local title = nswos.sprite('map/title', 0.40)
    title:setScale(title:getScale() * k)
    title:setAnchorPoint(0, 1)
    title:setPosition(display.cx - previewW / 2 - 26 * k, previewY + previewH / 2 - 4)
    layer:addChild(title, 6)

    local function previewKey(mapId)
        return (mapId == 0) and 'map/preview_1' or string.format('map/preview_%d', mapId)
    end

    local selectedId = opts.initialMapId
    if selectedId == nil then selectedId = 1 end

    local function applyBigPreview(mapId, animated)
        local tex = CCTextureCache:sharedTextureCache():addImage(nswos.path(previewKey(mapId)))
        if tex then
            local sz = tex:getContentSize()
            bigPreview:setTexture(tex)
            bigPreview:setTextureRect(CCRect(0, 0, sz.width, sz.height))
            local targetScale = previewW / sz.width
            bigPreview:stopAllActions()
            if animated then
                bigPreview:setScale(targetScale * 0.96)
                bigPreview:setOpacity(170)
                bigPreview:runAction(CCSpawn:createWithTwoActions(
                    CCFadeIn:create(0.18),
                    CCEaseSineOut:create(CCScaleTo:create(0.18, targetScale))
                ))
            else
                bigPreview:setScale(targetScale)
                bigPreview:setOpacity(255)
            end
            bigPreview:setColor(mapId == 0 and ccc3(90, 90, 90) or ccc3(255, 255, 255))
        end
        updateSelectedLabel(NswosStageSelect.formatName(mapId))
    end

    -- maps 1..30 fill rows 1..3, RANDOM (0) at slot 31, remaining slots are none.png
    local order = {}
    for id = 1, 30 do order[#order + 1] = id end
    order[#order + 1] = 0

    local selector = nswos.sprite('map/btn', 0.25)
    selector:setScale(selector:getScale() * k * 1.02)
    layer:addChild(selector, 8)
    selector:runAction(CCRepeatForever:create(transition.sequence({
        CCFadeTo:create(0.45, 140),
        CCFadeTo:create(0.45, 255),
    })))

    -- Preload the start jingle so confirming a stage plays it without a decode delay
    if ns.music.START_MUSIC then
        audio.preloadSound(ns.music.START_MUSIC)
    end

    local confirming = false
    local actionMenu
    local function confirmMap(mapId)
        if confirming then return end
        confirming = true
        if actionMenu then actionMenu:setEnabled(false) end
        local seal = nswos.sprite('select/picked', 0.56, display.cx + previewW / 2 - 44 * k, previewY - previewH / 2 + 40 * k)
        local base = seal:getScale() * k
        seal:setScale(base * 2.2)
        seal:setOpacity(0)
        layer:addChild(seal, 9)
        seal:runAction(CCSpawn:createWithTwoActions(CCFadeIn:create(0.15), CCEaseBackOut:create(CCScaleTo:create(0.25, base))))
        -- NSWOS loadingMusic(): music and sounds stop, confirm.ogg plays; the start jingle
        -- follows when the loading screen appears (LoadLayer::playStartJingle)
        audio.stopMusic()
        audio.stopAllSounds()
        nswos.playUiSfx('confirm')
        parent:performWithDelay(function()
            if opts.onConfirm then opts.onConfirm(mapId, layer) end
        end, 0.7)
    end

    local initialCell = 1
    local items = {}
    for i = 1, cols * rows do
        local x, y = cellPos(i)
        local mapId = order[i]
        if mapId == selectedId then initialCell = i end
        local icon
        if mapId ~= nil then
            local ikey = (mapId == 0) and 'map/icon_1' or string.format('map/icon_%d', mapId)
            icon = nswos.sprite(ikey, 0.25)
            icon:setScale(iconW / icon:getContentSize().width)
            if mapId == 0 then
                icon:setColor(ccc3(90, 90, 90))
                local q = CCLabelBMFont:create('RANDOM', nswos.FONT)
                q:setScale(0.55 * icon:getContentSize().width / 220)
                q:setPosition(icon:getContentSize().width / 2, icon:getContentSize().height / 2)
                icon:addChild(q)
            end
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
                if confirming then return end
                if mapId == selectedId then
                    confirmMap(selectedId)
                    return
                end
                nswos.playUiSfx('click')
                selectedId = mapId
                if opts.onSelect then opts.onSelect(selectedId) end
                applyBigPreview(selectedId, true)
                selector:setPosition(x, y)
            end)
        end
        items[#items + 1] = item
    end

    actionMenu = ui.newMenu(items)
    actionMenu:setPosition(0, 0)
    actionMenu:setTouchPriority(-205)
    layer:addChild(actionMenu, 7)

    if opts.showBack and opts.onCancel then
        local back = ui.newMenu({nswos.imageItem('menu/back_btn', 0.12, function()
            if confirming then return end
            nswos.playUiSfx('cancel')
            opts.onCancel(layer)
        end)})
        back:setPosition(nswos.u(24), height - nswos.u(18))
        back:setTouchPriority(-205)
        layer:addChild(back, 10)
    end

    if opts.onSelect then opts.onSelect(selectedId) end
    applyBigPreview(selectedId, false)
    selector:setPosition(cellPos(initialCell))
    layer.isConfirming = function() return confirming end
    return layer
end
