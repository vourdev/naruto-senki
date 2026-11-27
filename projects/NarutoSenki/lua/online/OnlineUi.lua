--
-- Online Battle: shared look of the online screens (NSWOS menu background, title, back leaf,
-- buttons, text, edit boxes). Only lua/online uses it; offline screens are untouched.
--
OnlineUi = {}

local u = nswos.u

OnlineUi.MAP_NAMES = {
    [0] = 'Random Stage', [1] = 'Hidden Leaf Forest', [2] = 'Forest of Quiet Movement',
    [3] = 'Moonlight Forest', [4] = 'Sunagakure Desert', [5] = 'Great Stone Crags',
    [6] = 'Training Field', [7] = 'Cracked Earth Battlefield', [8] = 'Wasteland Frontier',
    [9] = 'Dark Night Forest', [10] = 'Valley of the End', [11] = 'Blazing Magma Roots',
    [12] = 'Mist Battlefield', [13] = 'Crimson Magma Cave', [14] = 'Hidden Rain Falls',
    [15] = 'Sacred God Tree Roots', [16] = 'Ruined Konoha Gate', [17] = 'Cave Above the Forest of Quiet',
    [18] = 'Shattered War Zone', [19] = 'Destroyed Konoha Street', [20] = 'Sunny Konoha Road',
    [21] = 'Land of Iron Snowfield', [22] = 'Bridge Over Mist', [23] = 'Twilight Forest Hill',
    [24] = 'Stormy Battlefield', [25] = 'Tsukuyomi Crimson Shrine', [26] = 'Infinite Tsukuyomi Desert',
    [27] = 'Volcanic Wasteland', [28] = 'Moonlit Ruins', [29] = 'Ruined Stone Courtyard',
    [30] = 'Kaguya Ice Dimension',
}
OnlineUi.MAX_MAP = 30

-- GameMode values used online (Classes/Online/Session/Lobby.h)
OnlineUi.MODES = {
    {id = 0, caption = '1 VS 1'},
    {id = 1, caption = '3 VS 3'},
    {id = 2, caption = '4 VS 4'},
}

function OnlineUi.modeAllowed(mode, players)
    if mode == 0 then return players <= 2 end
    return mode == 1 or mode == 2
end

function OnlineUi.rejectText(reason)
    if reason == 1 then return 'Room is full (5 players).' end
    if reason == 2 then return 'Different game version. Update both phones.' end
    if reason == 3 then return 'Wrong room code.' end
    if reason == 4 then return 'The battle has already started.' end
    return 'Could not join the room.'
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

-- background, fog, title and the back leaf (top-left)
function OnlineUi.chrome(layer, title, onBack)
    layer:addChild(nswos.cover('menu/menu_bg'), -5)
    nswos.addFogs(layer, -4, -3)
    local shade = CCLayerColor:create(ccc4(0, 0, 0, 110))
    layer:addChild(shade, -2)
    local t = OnlineUi.label(title, nswos.TYPE.title * 1.25, nswos.COLORS.gold, nswos.FONT_SERIF)
    t:setPosition(display.cx, display.height - u(30))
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

function OnlineUi.button(caption, width, listener, variant)
    return nswos.makeButton({caption = caption, variant = variant or 'primary', width = width or 150,
                             height = 30, listener = listener})
end

-- single-line edit box: the NSWOS secondary plate is drawn behind a transparent CCEditBox that is
-- inset from the plate's gold caps, so the text never touches the frame. Built directly: the
-- framework's ui.newEditBox calls addEditBoxEventListener, which this 2.2 binding does not have.
-- Returns a node holding both; node.box is the CCEditBox.
function OnlineUi.editBox(width, placeholder, maxLen, onDone)
    local node = display.newNode()
    local plate = display.newSprite(nswos.path('buttons/secondary'))
    local psz = plate:getContentSize()
    plate:setScaleX(width / psz.width)
    plate:setScaleY(30 / psz.height)
    node:addChild(plate)
    local clear = display.newScale9Sprite(nswos.path('buttons/secondary'))
    clear:setOpacity(0)
    local box = CCEditBox:create(CCSize(width - 44, 24), clear)
    box:registerScriptEditBoxHandler(function(event)
        if (event == 'ended' or event == 'return') and onDone then onDone(box:getText(), box) end
    end)
    box:setFontSize(14)
    box:setPlaceHolder(placeholder)
    box:setMaxLength(maxLen)
    box:setFontColor(ccc3(250, 245, 230))
    box:setPlaceholderFontColor(ccc3(130, 125, 115))
    box:setReturnType(kKeyboardReturnTypeDone)
    node:addChild(box, 1)
    node.box = box
    return node
end
