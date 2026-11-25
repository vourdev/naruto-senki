--[[--
    Centralized Character Preview Label component.
    Guarantees consistent font family, font size, colors, crisp dark outline,
    alignment, and line spacing for every character across SelectLayer without
    requiring per-character bitmap font images or manual per-hero styling.
]]

HeroPreviewLabel = HeroPreviewLabel or {}

HeroPreviewLabel.Style = {
    kanjiFont         = 'Fonts/fztc.ttf',
    kanjiFontSize     = 44,     -- 2x supersampled (rendered at scale 0.5 -> ~22pt)
    kanjiBaseScale    = 0.5,
    kanjiColor        = ccc3(228, 178, 114), -- Warm Naruto tan/gold
    kanjiOutlineColor = ccc3(22, 12, 6),
    kanjiOutlinePx    = 1.4,

    latinFont         = 'Fonts/njnaruto.ttf',
    latinFontSize     = 26,     -- 2x supersampled (rendered at scale 0.5 -> ~13pt)
    latinBaseScale    = 0.5,
    latinColor        = ccc3(255, 255, 255),
    latinOutlineColor = ccc3(10, 10, 14),
    latinOutlinePx    = 1.3,

    maxWidth          = 176,    -- Keeps long names cleanly inside bottom-left preview zone
    lineGap           = 2,
    anchorX           = 0.5,
    anchorY           = 0,
    posX              = 118,
    posY              = 18,
}

local OUTLINE_OFFSETS = {
    { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 },
    { -0.7, -0.7 }, { 0.7, -0.7 }, { -0.7, 0.7 }, { 0.7, 0.7 },
}

local function createOutlinedLine(text, fontPath, fontSize, baseScale, fillColor, outlineColor, outlinePx, maxWidth)
    local mainLabel = CCLabelTTF:create(text, fontPath, fontSize)
    local rawWidth = mainLabel:getContentSize().width
    local scale = baseScale
    if rawWidth > 0 and (rawWidth * scale) > maxWidth then
        scale = maxWidth / rawWidth
    end
    local rawHeight = mainLabel:getContentSize().height
    local lineW = rawWidth * scale
    local lineH = rawHeight * scale

    local lineNode = CCNode:create()
    lineNode:setContentSize(CCSize(lineW, lineH))
    lineNode:setAnchorPoint(CCPoint(0.5, 0))

    local cx = lineW * 0.5
    local cy = lineH * 0.5

    -- 8-directional outline behind main fill (avoids Cocos2d-x 2.2 Android enableStroke tint bugs)
    for _, off in ipairs(OUTLINE_OFFSETS) do
        local outlineLbl = CCLabelTTF:create(text, fontPath, fontSize)
        outlineLbl:setColor(outlineColor)
        outlineLbl:setScale(scale)
        outlineLbl:setAnchorPoint(CCPoint(0.5, 0.5))
        outlineLbl:setPosition(cx + off[1] * outlinePx, cy + off[2] * outlinePx)
        lineNode:addChild(outlineLbl, 0)
    end

    mainLabel:setColor(fillColor)
    mainLabel:setScale(scale)
    mainLabel:setAnchorPoint(CCPoint(0.5, 0.5))
    mainLabel:setPosition(cx, cy)
    lineNode:addChild(mainLabel, 1)

    return lineNode, lineW, lineH
end

function HeroPreviewLabel.create(heroId)
    local style = HeroPreviewLabel.Style
    local container = CCNode:create()
    container:setAnchorPoint(CCPoint(style.anchorX, style.anchorY))

    local kanji, latin = HeroDisplayConfig.resolve(heroId)
    if not latin or latin == '' then
        return container
    end

    local latinNode, lw, lh = createOutlinedLine(
        latin,
        style.latinFont,
        style.latinFontSize,
        style.latinBaseScale,
        style.latinColor,
        style.latinOutlineColor,
        style.latinOutlinePx,
        style.maxWidth
    )

    if kanji and kanji ~= '' then
        local kanjiNode, kw, kh = createOutlinedLine(
            kanji,
            style.kanjiFont,
            style.kanjiFontSize,
            style.kanjiBaseScale,
            style.kanjiColor,
            style.kanjiOutlineColor,
            style.kanjiOutlinePx,
            style.maxWidth
        )
        local totalW = math.max(kw, lw)
        local totalH = kh + style.lineGap + lh
        container:setContentSize(CCSize(totalW, totalH))

        latinNode:setPosition(totalW * 0.5, 0)
        kanjiNode:setPosition(totalW * 0.5, lh + style.lineGap)
        container:addChild(latinNode, 1)
        container:addChild(kanjiNode, 2)
    else
        container:setContentSize(CCSize(lw, lh))
        latinNode:setPosition(lw * 0.5, 0)
        container:addChild(latinNode, 1)
    end

    return container
end
