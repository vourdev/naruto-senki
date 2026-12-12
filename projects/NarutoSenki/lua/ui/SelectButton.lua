--
-- SelectButton
--
local unsupportedList = {
    -- Here are not supported or in dev characters
}

-- init values to lower case
for k, v in pairs(unsupportedList) do unsupportedList[k] = string.lower(v) end

function ns.addUnsupportCharacter(name)
    if name ~= nil then
        if table.has(name) then
            log('Add error %s already in unsupported table', name)
        else
            unsupportedList[#unsupportedList + 1] = name
        end
    end
end

SelectButton = class('SelectButton', function() return Button:create() end)

SelectButton.Char_None = 'None'
SelectButton.Char_None2 = 'None2'
SelectButton.Type = {
    Menu = 0,
    Unlock1 = 1,
    Unlock2 = 2,
    skill1 = 3,
    skill2 = 4,
    skill3 = 5,
    Ougis1 = 6,
    Ougis2 = 7
}

function SelectButton:ctor()
    self:setPressedActionEnabled(false)

    local function touchEvent(sender, event)
        log(string.format('[SelectButton] touchEvent: event=%s, btnType=%s', tostring(event), tostring(self._btnType)))
        if event == ns.TouchEventType.began then
            -- skill icons react immediately; character cards wait for the release so a page swipe
            -- that starts on a card does not pick it
            if self._btnType ~= SelectButton.Type.Menu then self:click() end
        elseif event == ns.TouchEventType.moved then
            -- button:setTitleText('Touch Move')
        elseif event == ns.TouchEventType.ended then
            local layer = self._selectLayer
            if self._btnType == SelectButton.Type.Menu and not (layer and layer._swipeConsumed) then
                -- the widget hit box is the whole PNG (diamond + wide transparent margin), so taps
                -- in the empty space around/between the diamonds landed on a card: pick only the
                -- card whose diamond is really under the finger
                local target = self
                if self._nswos and layer and layer.cardAt then
                    target = layer:cardAt(self:getTouchEndPos())
                end
                if target then target:click() end
            end
        elseif event == ns.TouchEventType.canceled then
            -- button:setTitleText('Touch Cancelled')
        end
    end
    self:addTouchEventListener(touchEvent)

    self._btnType = SelectButton.Type.Menu
    self._isCanBuy = false
    self._isCanBuy2 = false
    self._isUnlock = false
    self._clickTime = 0
    self._isAviable = true
    self._selectLayer = nil
    self._skillLayer = nil
    self._charName = nil
end

function SelectButton:create(image)
    local button = SelectButton.new()
    local frame = display.newSpriteFrame(image)
    if not frame then
        log(string.format('[SelectButton] WARNING: frame %s not found in cache, fallback to None_select.png', tostring(image)))
        image = 'None_select.png'
    end
    button:loadTextures(image, image, nil, UI_TEX_TYPE_PLIST)
    button:setAnchorPoint(CCPoint(0, 0))
    return button
end

-- Clicking a hero plays one of its intro voices (Audio/Intro/<Hero>/<Hero>1..4.ogg).
-- Heroes whose intro folder has another name also use that folder; the flat
-- Audio/Intro/<Hero>.ogg / <Hero>2.ogg files cover the heroes added later.
local INTRO_FOLDER_ALIAS = {
    NarutoKuramaLink = 'BijuuNaruto',
    NarutoRikudou = 'RikudoNaruto',
    NarutoSage = 'BijuuNaruto',
    NarutoKCM = 'BijuuNaruto',
    ImmortalSasuke = 'Sasuke',
    ShindenSasuke = 'Sasuke',
    MadaraUchiha = 'Madara',
    MinatoHokage = 'Minato',
    LeeBruceLee = 'Lee',
}

local introCache = {}

local function introVoices(charName)
    local cached = introCache[charName]
    if cached then return cached end

    local candidates = {}
    local function add(path)
        if tools.fileExists(path) then candidates[#candidates + 1] = path end
    end
    for _, folder in ipairs({charName, INTRO_FOLDER_ALIAS[charName]}) do
        for idx = 1, 4 do
            add(string.format('Audio/Intro/%s/%s%d.ogg', folder, folder, idx))
        end
    end
    add(string.format('Audio/Intro/%s.ogg', charName))
    add(string.format('Audio/Intro/%s2.ogg', charName))

    introCache[charName] = candidates
    return candidates
end

local introToken = 0
local lastLoadedIntroPath = nil

function SelectButton.clearIntroVoice()
    introToken = introToken + 1
    if lastLoadedIntroPath then
        audio.unloadSound(lastLoadedIntroPath)
        lastLoadedIntroPath = nil
    end
end
SelectButton.unloadIntroVoices = SelectButton.clearIntroVoice

local function playIntroVoice(selectLayer, charName)
    introToken = introToken + 1
    if not save.isVoice() then return end
    local voices = introVoices(charName)
    if #voices == 0 then return end
    local path = voices[math.random(#voices)]
    local token = introToken
    -- The voice starts 0.2 s after the click sound; a newer click cancels it
    selectLayer:performWithDelay(function()
        if token == introToken and save.isVoice() then
            if lastLoadedIntroPath and lastLoadedIntroPath ~= path then
                audio.unloadSound(lastLoadedIntroPath)
            end
            lastLoadedIntroPath = path
            audio.playSound(path)
        end
    end, 0.20)
end

function SelectButton:click()
    if self._btnType ~= SelectButton.Type.Menu then
        log(string.format('[SelectButton] skill click: btnType=%s', tostring(self._btnType)))
        self._skillLayer:setSkillExplain(self._btnType)
        return
    end

    local canMirror1v1 = self._selectLayer and self._selectLayer.is1v1Mode and
        self._selectLayer._playerSelect and not self._selectLayer._com1Select
    if self._charName == SelectButton.Char_None2 then
        nswos.playUiSfx('error')
        local tip = CCTips:create('LimitedChar')
        self._selectLayer:addChild(tip, 5000)
    elseif self._charName ~= SelectButton.Char_None and
        (self._isAviable or canMirror1v1) and self:isSupportedCharacter() then
        audio.stopAllSounds()

        if not self._selectLayer then
            log('SelectLayer can not be nil')
            return
        end

        if self._selectLayer._playerSelect and
            not self._selectLayer.enableCustomSelect then return end

        if self._selectLayer:noComSelect() then return end

        for _, selectBtn in pairs(self._selectLayer.selectButtons) do
            if selectBtn ~= self then selectBtn._clickTime = 0 end
        end

        if self._clickTime == 0 then
            log('Click character ' .. self._charName)
            nswos.playUiSfx('click')
            playIntroVoice(self._selectLayer, self._charName)
        elseif self._clickTime == 1 then
            log('Selected character ' .. self._charName)
            introToken = introToken + 1

            nswos.playUiSfx('confirm_seal')
            self._isAviable = false
            self:spriteToGrey()
            self:getParent():reorderChild(self, 500)
        end

        self._clickTime = self._clickTime + 1
        self._selectLayer:setSelected(self)
    end
end

function SelectButton:spriteToGrey()
    if self._greyMask then return end
    local black = ImageView:create()
    if self._nswos then
        -- Red paw seal over the picked diamond
        black:loadTexture(nswos.path('select/picked'), UI_TEX_TYPE_LOCAL or 0)
        black:setPosition(CCPoint(0, 0)) -- widget children are placed from its centre
    else
        black:loadTexture('Black_select.png', UI_TEX_TYPE_PLIST)
        black:setAnchorPoint(CCPoint(0.5, 0.5))
        black:setPosition(CCPoint(17, 32))
    end
    self:addChild(black)
    self._greyMask = black
end

-- Undo of a confirmed pick: remove the grey "selected" mask and make the card pickable again.
function SelectButton:unpick(keepLocked)
    self._clickTime = 0
    if keepLocked then return end
    if self._greyMask then
        self._greyMask:removeFromParentAndCleanup(true)
        self._greyMask = nil
    end
    self._isAviable = true
    if self:getParent() then self:getParent():reorderChild(self, 0) end
end

function SelectButton:isSupportedCharacter()
    for _, v in ipairs(unsupportedList) do
        if v == string.lower(self._charName) then
            local tip = CCTips:create('LimitedChar')
            self._selectLayer:addChild(tip, 5000)

            log(not self._isAviable and 'Has selected character %s' or
                    'Not support %s ', self._charName)
            return false
        end
    end
    return true
end
