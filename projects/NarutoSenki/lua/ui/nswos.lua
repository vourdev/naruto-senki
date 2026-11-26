--
-- NSWOS front-end theme helpers (Lua mirror of Classes/UI/NswosTheme.hpp).
--
-- NSWOS lays its UI out on a 640x352 design; BlackSoul uses 570x320 (fixed height), so every
-- NSWOS coordinate goes through nswos.u(). Art lives in Resources/UI/NSWOS/<key>.png and is
-- built by tools/build_nswos_ui.py, which also generates lua/ui/NswosAssets.lua (the
-- stored/raw ratio of each asset). Call sites only state the scale NSWOS uses.
--
require 'ui.NswosAssets'

nswos = {}

nswos.K = NswosAssets.K
nswos.FONT = 'Fonts/nswos_1.fnt'
nswos.GOLD = ccc3(192, 139, 86)

--- NSWOS design units -> BlackSoul design units
function nswos.u(v) return v * nswos.K end

function nswos.path(key) return 'UI/NSWOS/' .. key .. '.png' end

--- runtime scale that draws `key` at the size NSWOS draws its source art at `nswosScale`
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

--- black and white fog bands drifting across the screen (NSWOS main menu, 130 s each way)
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

--- a leaf flying across the title screen (NSWOS GameScene.lua)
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

--- re-register BlackSoul frames with their NSWOS art (Lua mirror of nswos::overrideFrames)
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

--- NSWOS scene change: an ink brush sweeps over the new scene while it fades in
function director.replaceSceneWithBrush(scene, time)
    if scene == nil or type(time) ~= 'number' or time <= 0 then return end
    local brush = nswos.sprite('menu/brush', 0.62, display.cx - nswos.u(1300),
                               display.cy + nswos.u(62))
    brush:runAction(CCMoveBy:create(2, CCPoint(nswos.u(3260), 0)))
    scene:addChild(brush, 10000)
    director.replaceSceneWithFade(scene, time)
end
