--
-- Front-end theme helpers (Lua mirror of Classes/UI/NswosTheme.hpp).
--
-- The reference UI is laid out on a 640x352 design; Kenshin uses 570x320 (fixed height), so every
-- source coordinate goes through nswos.u(). Art lives in Resources/UI/NSWOS/<key>.png and is
-- built by tools/build_nswos_ui.py, which also generates lua/ui/NswosAssets.lua (the
-- stored/raw ratio of each asset). Call sites only state the source scale.
--
require 'ui.NswosAssets'

nswos = {}

nswos.K = NswosAssets.K
nswos.FONT = 'Fonts/nswos_1.fnt'
nswos.FONT_SERIF = 'Fonts/nswos_serif.fnt'
nswos.GOLD = ccc3(192, 139, 86)
nswos.COLORS = {
    text = ccc3(246, 242, 232),
    muted = ccc3(185, 175, 155),
    gold = ccc3(242, 212, 120),
    rim = ccc4(200, 164, 93, 230),
}

local _sfxLastTime = {}
local SFX_MAP = {
    click = 'Audio/Menu/select.ogg',
    -- NSWOS plays select.ogg for every arrow / page turn (page_music.ogg is never used)
    hover = 'Audio/Menu/select.ogg',
    page = 'Audio/Menu/select.ogg',
    mode = 'Audio/Menu/select2.ogg',
    skill = 'Audio/Menu/select3.ogg',
    confirm = 'Audio/Menu/confirm.ogg',
    confirm_seal = 'Audio/Menu/confirm2.ogg',
    cancel = 'Audio/Menu/cancel.ogg',
    close = 'Audio/Menu/cancel.ogg',
    popup_open = 'Audio/Menu/notif_music.ogg',
    form = 'Audio/Menu/chang_btn.ogg',
    error = 'Audio/Menu/failed_btn.ogg',
}

function nswos.playUiSfx(kind)
    if save and save.isVoice and not save.isVoice() then return end
    local path = SFX_MAP[kind] or SFX_MAP.click
    local now = os.clock()
    if _sfxLastTime[path] and (now - _sfxLastTime[path]) < 0.08 then return end
    _sfxLastTime[path] = now
    audio.playSound(path)
end

function nswos.makeButton(opts)
    local caption = opts.caption or ''
    local variant = opts.variant or 'secondary'
    local w = opts.width or 72
    local h = opts.height or 20
    local font = opts.font or nswos.FONT

    local spriteKeys = {
        primary = 'buttons/primary',
        secondary = 'buttons/secondary',
        tertiary = 'buttons/tertiary',
        danger = 'buttons/danger',
        icon = 'buttons/icon',
        form = 'buttons/form',
    }
    local txtColors = {
        primary = ccc3(252, 246, 232),
        secondary = ccc3(246, 242, 232),
        tertiary = ccc3(228, 224, 214),
        danger = ccc3(252, 242, 236),
        icon = ccc3(242, 212, 120),
        form = ccc3(252, 246, 232),
    }
    local skey = spriteKeys[variant] or 'buttons/secondary'
    local baseCol = txtColors[variant] or ccc3(246, 242, 232)

    local function buildFace(state)
        local txtCol = baseCol
        local box = display.newSprite()
        box:setContentSize(CCSize(w, h))
        box:setAnchorPoint(CCPoint(0.5, 0.5))
        local plate = display.newSprite(nswos.path(skey))
        if plate and plate:getContentSize().width > 0 then
            local psz = plate:getContentSize()
            plate:setScaleX(w / psz.width)
            plate:setScaleY(h / psz.height)
            plate:setPosition(w / 2, h / 2)
            if state == 1 then
                plate:setColor(ccc3(205, 190, 175))
            elseif state == 2 then
                plate:setColor(ccc3(120, 120, 120))
                plate:setOpacity(150)
                txtCol = ccc3(145, 145, 145)
            end
            box:addChild(plate, 0)
        end
        local lbl = CCLabelBMFont:create(caption, font)
        lbl:setColor(txtCol)
        local lw = math.max(1, lbl:getContentSize().width)
        local lh = math.max(1, lbl:getContentSize().height)
        local innerW = (variant == 'icon') and (w * 0.62) or ((variant == 'form') and (w * 0.56) or (w * 0.72))
        local sc
        if opts.textHeight then
            -- fixed caption size: buttons of one family keep identical text whatever the caption
            sc = nswos.textScale(font, opts.textHeight)
        else
            sc = math.min(nswos.textScale(font, nswos.TYPE.button), (h * 0.62) / lh, innerW / lw)
        end
        lbl:setScale(sc)
        lbl:setPosition(w / 2, h / 2 + 0.5)
        box:addChild(lbl, 2)
        return box
    end

    local item = CCMenuItemSprite:create(buildFace(0), buildFace(1), buildFace(2))
    item:registerScriptTapHandler(function()
        if item.isEnabled and not item:isEnabled() then return end
        if opts.sfx ~= false then
            nswos.playUiSfx(opts.sfx or 'click')
        end
        if opts.listener then opts.listener() end
    end)
    return item
end

-- Typography tokens (mirror of nswos::type in Classes/UI/NswosTheme.hpp): text heights in
-- design units (320 px screen height, ~3.4 px per unit on a 1080p phone)
nswos.TYPE = {title = 16, heading = 13.5, body = 11, caption = 9, button = 12}

--- scale that makes a BMFont line `heightUnits` tall
function nswos.textScale(font, heightUnits)
    local f = font or ''
    local lineHeight = 34
    if f:find('serif') then lineHeight = 50
    elseif f:find('reggae') then lineHeight = 72
    elseif f:find('heroname') then lineHeight = 75 end
    return heightUnits / lineHeight
end

--- Source (640x352) design units -> Kenshin design units
function nswos.u(v) return v * nswos.K end

function nswos.path(key) return 'UI/NSWOS/' .. key .. '.png' end

--- runtime scale that draws `key` at the size its source art has at `nswosScale`
function nswos.scale(key, nswosScale)
    local ratio = NswosAssets.ratio[key]
    if not ratio then
        log('[NSWOS] unknown asset key %s', tostring(key))
        ratio = 1
    end
    return nswosScale * nswos.K / ratio
end

function nswos.sprite(key, nswosScale, x, y)
    local sprite = display.newSprite(nswos.path(key), x, y)
    sprite:setScale(nswos.scale(key, nswosScale))
    return sprite
end

--- full-screen background scaled to cover the screen without distortion
function nswos.cover(key)
    local sprite = display.newSprite(nswos.path(key), display.cx, display.cy)
    local size = sprite:getContentSize()
    sprite:setScale(math.max(display.width / size.width, display.height / size.height))
    return sprite
end

--- black and white fog bands drifting across the screen (main menu, 130 s each way)
function nswos.addFogs(parent, zBlack, zWhite)
    local u = nswos.u
    local black = nswos.sprite('menu/black_fog', 1.0, display.cx - u(1667), display.cy - u(96))
    local m1 = CCMoveBy:create(130, CCPoint(u(3260), 0))
    black:runAction(CCRepeatForever:create(transition.sequence({m1, m1:reverse()})))
    parent:addChild(black, zBlack)
    local white = nswos.sprite('menu/white_fog', 1.0, display.cx - u(1667), display.cy)
    white:setOpacity(200)
    local m2 = CCMoveBy:create(130, CCPoint(u(3260), 0))
    white:runAction(CCRepeatForever:create(transition.sequence({m2, m2:reverse()})))
    parent:addChild(white, zWhite)
end

--- menu item whose touch area matches the drawn (scaled) art
function nswos.imageItem(key, nswosScale, listener, pressedKey)
    local pressed = display.newSprite(nswos.path(pressedKey or key))
    if not pressedKey then pressed:setColor(ccc3(190, 190, 190)) end
    local item = ui.newImageMenuItem({
        image = nswos.path(key),
        imageSelected = pressed,
        listener = listener
    })
    item:setScale(nswos.scale(key, nswosScale))
    return item
end

--- a leaf flying across the title screen (ported from the reference GameScene.lua)
function nswos.leaf(parent, key, nswosScale, x, y, delay, duration, distance)
    local leaf = nswos.sprite(key, nswosScale, x, y)
    parent:addChild(leaf)
    leaf:runAction(CCRepeatForever:create(CCRotateBy:create(1.2, 180)))
    leaf:runAction(CCFadeOut:create(2.8))
    local fly = CCMoveBy:create(duration, CCPoint(nswos.u(distance), 0))
    if delay > 0 then
        leaf:runAction(transition.sequence({CCDelayTime:create(delay), fly}))
    else
        leaf:runAction(fly)
    end
    return leaf
end

--- re-register Kenshin frames with the new UI art (Lua mirror of nswos::overrideFrames)
function nswos.overrideFrames()
    local cache = CCSpriteFrameCache:sharedSpriteFrameCache()
    for _, name in ipairs(NswosAssets.frames or {}) do
        local tex = CCTextureCache:sharedTextureCache():addImage('UI/NSWOS/frames/' .. name .. '.png')
        if tex then
            local size = tex:getContentSize()
            cache:addSpriteFrame(CCSpriteFrame:createWithTexture(tex, CCRect(0, 0, size.width, size.height)), name .. '.png')
        end
    end
end

--- Scene change: an ink brush sweeps over the new scene while it fades in
function director.replaceSceneWithBrush(scene, time)
    if scene == nil or type(time) ~= 'number' or time <= 0 then return end
    local brush = nswos.sprite('menu/brush', 0.62, display.cx - nswos.u(1300),
                               display.cy + nswos.u(62))
    brush:runAction(CCMoveBy:create(2, CCPoint(nswos.u(3260), 0)))
    scene:addChild(brush, 10000)
    director.replaceSceneWithFade(scene, time)
end
