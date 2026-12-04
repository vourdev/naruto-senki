--
-- Online Battle: shared NSWOS look (menu background, clouds/fog, ornate header plaque,
-- cards, recessed gold-rimmed edit boxes, buttons, typography). Only lua/online uses it.
--
OnlineUi = {}

local u = nswos.u

OnlineUi.MAP_NAMES = NswosStageSelect.MAP_NAMES
OnlineUi.MAX_MAP = 30

-- GameMode values used online (Classes/Online/Session/Lobby.h); minimum 2v2
OnlineUi.MODES = {
    {id = 6, caption = '2v2'},
    {id = 1, caption = '3v3'},
    {id = 2, caption = '4v4'},
    {id = 10, caption = '5v5'},
}

function OnlineUi.teamSize(mode)
    if mode == 0 then return 1 end
    if mode == 6 then return 2 end
    if mode == 1 then return 3 end
    if mode == 2 then return 4 end
    if mode == 10 then return 5 end
    return 0
end

function OnlineUi.modeAllowed(mode, players)
    local ts = OnlineUi.teamSize(mode)
    return ts > 0 and players <= ts * 2
end

function OnlineUi.rejectText(reason)
    if reason == 1 then return 'Room is full (10 players).' end
    if reason == 2 then return 'Different game version. Update both phones.' end
    if reason == 3 then return 'Wrong room code.' end
    if reason == 4 then return 'The battle has already started.' end
    return 'Could not join the room.'
end

function OnlineUi.formatMapName(mapId)
    return NswosStageSelect.formatName(mapId)
end

function OnlineUi.label(text, height, color, font)
    font = font or nswos.FONT
    local l = CCLabelBMFont:create(text, font)
    l:setScale(nswos.textScale(font, height))
    if color then l:setColor(color) end
    return l
end

function OnlineUi.newScene(layer)
    local scene = CCScene:create()
    scene:addChild(layer)
    return scene
end

--- Decorative NSWOS panel / bar stretched cleanly to design size `(w, h)`
function OnlineUi.panel(key, w, h)
    local sp = display.newSprite(nswos.path(key))
    local sz = sp:getContentSize()
    if sz.width > 0 and sz.height > 0 then
        sp:setScaleX(w / sz.width)
        sp:setScaleY(h / sz.height)
    end
    return sp
end

-- background, fog, ornate header plaque + underline, and the back leaf (top-left)
function OnlineUi.chrome(layer, title, onBack)
    layer:addChild(nswos.cover('menu/menu_bg'), -5)
    nswos.addFogs(layer, -4, -3)
    local shade = CCLayerColor:create(ccc4(0, 0, 0, 88))
    layer:addChild(shade, -2)

    local line = nswos.sprite('select/line', 0.465, display.cx, display.height - u(43))
    layer:addChild(line, 4)

    local plaque = OnlineUi.panel('record/stat_bg', u(246), u(30))
    plaque:setPosition(display.cx, display.height - u(25))
    layer:addChild(plaque, 4)

    local t = OnlineUi.label(title, nswos.TYPE.heading * 1.12, nswos.COLORS.gold, nswos.FONT_SERIF)
    t:setPosition(display.cx, display.height - u(25))
    layer:addChild(t, 5)

    if onBack then
        local back = ui.newMenu({nswos.imageItem('menu/back_btn', 0.12, function()
            nswos.playUiSfx('cancel')
            onBack()
        end)})
        back:setPosition(u(24), display.height - u(18))
        layer:addChild(back, 10)
    end
    return t
end

function OnlineUi.button(caption, width, listener, variant, height)
    return nswos.makeButton({caption = caption, variant = variant or 'primary', width = width or 150,
                             height = height or 30, listener = listener})
end

--- Illustrated tall NSWOS mode card with optional disabled Coming Soon badge or selection glow
-- opts = { disabled = bool, badge = string, sfx = string|false }
function OnlineUi.makeCard(key, caption, nswosScale, listener, opts)
    opts = opts or {}
    local sc = nswosScale or 0.33
    local function buildFace(selected)
        local sp = nswos.sprite(key, sc)
        local sz = sp:getContentSize()
        local inv = 1 / math.max(0.01, sp:getScale())

        if opts.disabled then
            sp:setColor(selected and ccc3(145, 138, 146) or ccc3(168, 160, 168))
        elseif selected then
            sp:setColor(ccc3(212, 198, 182))
        end

        if caption and caption ~= '' then
            local lbl = CCLabelBMFont:create(caption, nswos.FONT)
            local lw = math.max(1, lbl:getContentSize().width)
            local targetScale = math.min(nswos.textScale(nswos.FONT, 13.5), (sz.width * 0.70) / lw)
            lbl:setScale(targetScale * inv)
            lbl:setColor(selected and nswos.COLORS.gold or ccc3(250, 245, 232))
            lbl:setPosition(sz.width * 0.5, sz.height * 0.10)
            sp:addChild(lbl, 2)
        end

        if opts.badge and opts.badge ~= '' then
            local badgeW, badgeH = 104 * inv, 22 * inv
            local ribbon = OnlineUi.panel('buttons/danger', badgeW, badgeH)
            ribbon:setPosition(sz.width * 0.5, sz.height * 0.255)
            sp:addChild(ribbon, 3)

            local bl = CCLabelBMFont:create(opts.badge, nswos.FONT)
            local blw = math.max(1, bl:getContentSize().width)
            bl:setScale(math.min(nswos.textScale(nswos.FONT, 9.5), 80 / blw) * inv)
            bl:setColor(nswos.COLORS.gold)
            bl:setPosition(sz.width * 0.5, sz.height * 0.258)
            sp:addChild(bl, 4)
        end
        return sp
    end

    local normal, pressed = buildFace(false), buildFace(true)
    local item = CCMenuItemSprite:create(normal, pressed)
    -- CCMenuItemSprite resets child anchors to (0,0); restore (0.5,0.5) before centering
    local dispW = normal:getContentSize().width * normal:getScaleX()
    local dispH = normal:getContentSize().height * normal:getScaleY()
    item:setContentSize(CCSize(dispW, dispH))
    normal:setAnchorPoint(CCPoint(0.5, 0.5))
    pressed:setAnchorPoint(CCPoint(0.5, 0.5))
    normal:setPosition(dispW / 2, dispH / 2)
    pressed:setPosition(dispW / 2, dispH / 2)
    item:registerScriptTapHandler(function()
        if opts.sfx ~= false then
            nswos.playUiSfx(opts.sfx or 'click')
        end
        if listener then listener() end
    end)
    return item
end

--- Add pulsing crimson NSWOS selection glow around a card menu item (matching GameModeLayer)
function OnlineUi.addCardGlow(parent, z, x, y, nswosScale)
    local frame = display.newSprite(nswos.path('mode/frame'))
    local fsz = frame:getContentSize()
    if fsz.height > 0 then
        -- mode cards are 328x496; match their exact rendered height
        frame:setScale((496 * nswos.scale('online/card_wifi', nswosScale or 0.33)) / fsz.height)
    end
    frame:setPosition(x, y)
    frame:setOpacity(240)
    frame:runAction(CCRepeatForever:create(transition.sequence({
        CCFadeTo:create(0.55, 110),
        CCFadeTo:create(0.55, 245),
    })))
    parent:addChild(frame, z)
    return frame
end

--- Crisp 9-sliced ornate NSWOS recessed input field (scaled to match NswosAssets.ratio
-- with transparent CCEditBox backing so no black box ever clashes with the gold rim).
function OnlineUi.addEditBox(parent, z, x, y, innerWidth, placeholder, maxLen, onDone)
    local frameW = innerWidth + 26
    local frameH = 31
    local ratio = NswosAssets.ratio['online/input_bg'] or 1
    local texScale = 0.25 / ratio
    local capX = math.floor(48 * ratio + 0.5)
    local capY = math.floor(34 * ratio + 0.5)
    local texW = math.floor(480 * ratio + 0.5)
    local texH = math.floor(128 * ratio + 0.5)
    local frame = display.newScale9Sprite(
        nswos.path('online/input_bg'),
        x, y,
        CCSize(frameW / texScale, frameH / texScale),
        CCRect(capX, capY, math.max(1, texW - capX * 2), math.max(1, texH - capY * 2))
    )
    frame:setScale(texScale)
    parent:addChild(frame, z)

    local plate = display.newScale9Sprite(nswos.path('online/input_inset'))
    local box = CCEditBox:create(CCSize(innerWidth, 24), plate)
    box:registerScriptEditBoxHandler(function(event)
        if (event == 'ended' or event == 'return') and onDone then onDone(box:getText(), box) end
    end)
    box:setPlaceHolder(placeholder)
    box:setMaxLength(maxLen)
    box:setFontSize(13)
    box:setPlaceholderFontSize(11)
    box:setFontColor(ccc3(252, 246, 232))
    box:setPlaceholderFontColor(ccc3(160, 148, 128))
    box:setReturnType(kKeyboardReturnTypeDone)
    box:setPosition(x, y)
    parent:addChild(box, z + 1)

    return {
        frame = frame,
        box = box,
        getText = function() return box:getText() end,
        setText = function(t) box:setText(t) end,
        setVisible = function(v)
            frame:setVisible(v)
            box:setVisible(v)
        end,
    }
end
