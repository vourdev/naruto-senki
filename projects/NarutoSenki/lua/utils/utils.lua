--
-- Ktools
--
tools = {}
director = {}
tips = {}
fmt = string.format

local sharedDirector = CCDirector:sharedDirector()
local sharedTextureCache = CCTextureCache:sharedTextureCache()
local sharedSpriteFrameCache = CCSpriteFrameCache:sharedSpriteFrameCache()
local sharedAnimationCache = CCAnimationCache:sharedAnimationCache()

function tools.readXMLToArray(filePath, array)
    if nil ~= filePath or array ~= nil then
        return KTools:readXMLToArray(filePath, array)
    end
end

function tools.loadOgg(name) KTools:prepareFileOGG(name, false) end
function tools.unloadOgg(name) KTools:prepareFileOGG(name, true) end

function tools.addSprites(...)
    assert(not ... ~= nil, 'addSprites: The table can not be nil')
    for _, v in ipairs {...} do
        sharedSpriteFrameCache:addSpriteFramesWithFile(v)
    end
end

-- cocos2d-x 2.x Lua bindings have no CCFileUtils:isFileExist(); fullPathForFilename()
-- returns its argument unchanged when the file is not found in any search path.
function tools.fileExists(path)
    local full = CCFileUtils:sharedFileUtils():fullPathForFilename(path)
    return full ~= nil and full ~= '' and full ~= path
end

function tools.addSingleSprite(filePath, frameName)
    local tex = sharedTextureCache:addImage(filePath)
    if tex then
        local sz = tex:getContentSize()
        local rect = CCRect(0, 0, sz.width, sz.height)
        local frame = CCSpriteFrame:createWithTexture(tex, rect)
        sharedSpriteFrameCache:addSpriteFrame(frame, frameName)
        if not string.find(frameName, '%.png$') then
            sharedSpriteFrameCache:addSpriteFrame(frame, frameName .. '.png')
        else
            local baseName = string.gsub(frameName, '%.png$', '')
            sharedSpriteFrameCache:addSpriteFrame(frame, baseName)
        end
    end
end

function tools.registerCustomHeroUISprites()
    -- Keep in sync with CharacterRegistry::getCustomHeroes() (C++)
    local heroes = {'YugitoEdo', 'MadaraEMS', 'MadaraUchiha', 'MadaraSixPaths', 'SasukeRinnegan', 'ETMadara', 'Yagura', 'Toneri', 'MinatoEdoKcm',
                    'Anko', 'Kabuto', 'Kurenai', 'Hashirama', 'SageHashirama', 'Ay', 'Mei', 'Onoki',
                    'Utakata', 'Ashura', 'Mifune', 'Izuna', 'Kaguya', 'Hagoromo', 'Juzo',
                    'Shisui', 'Zabuza', 'Menma', 'Dankato', 'Genma',
                    'Muu', 'Hayate', 'Iruka', 'Darui', 'Ao', 'ObitoRikudou', 'ObitoZetsu', 'ObitoUnmask', 'Isshiki', 'Chojuro',
                    'Kushimaru', 'Omoi', 'Ibiki', 'Yamato', 'Mangetsu',
                    'Hamura', 'Momoshiki', 'MomoshikiImmortal', 'NarutoHokage', 'NarutoBaryon', 'Borushiki', 'KonohamaruAdult', 'Kawaki', 'KawakiAdult', 'Mitsuki', 'OugaYatsume', 'Matsuri', 'KillerBee',
                    'Danzo', 'DanzoAwakened', 'Fu', 'Torune', 'Jirobo', 'Kidomaru', 'Sakon&Ukon', 'Tayuya', 'Zetsu',
                    'ImmortalSasuke', 'ShindenSasuke',
                    'NarutoKuramaLink', 'FinalNaruto', 'NarutoRikudou', 'NarutoSage', 'NarutoKCM', 'HanJinchuriki', 'RoshiEdo',
                    'Nagato', 'PainChikusudo', 'PainNingendo', 'NagatoKid', 'PainShurado',
                    'Fugaku', 'Gengetsu', 'KinkakuGinkaku', 'KashinKoji',
                    'RikudoSennin', 'UzumakiAshina', 'UzumakiMito',
                    'Sarada', 'Kushina', 'Pakura', 'Hanzo', 'Haku', 'KabutoSageMode',
                    'Deepa', 'Inojin', 'Jura', 'Shibai', 'Tsubaki', 'Urashiki', 'BorutoTBV', 'Code',
                    'Cee', 'Mizuki', 'Aoba', 'Raido', 'Motoi', 'PainRoninSamurai', 'TobiramaRoninSamurai',
                    'Rin', 'Raikage3', 'Rasa', 'ObitoWar', 'MetalLee', 'SumireKakei', 'Akatsuchi', 'Kisame', 'HimawariTBV',
                    'PainBreakArmor', 'TobiExtermination', 'Hizashi', 'SaradaAdult', 'MitsukiTBV', 'Delta',
                    'Eida', 'Mamushi', 'Namida', 'Hiruko', 'ShinjuRyu', 'JinpachiMunashi', 'MenmaUnmasked', 'LeeBruceLee', 'RockLeeBruceLee'}
    -- transform-only forms have no card in the select menu, hence no name font
    local noSelectMenu = {SasukeRinnegan = true, MadaraUchiha = true, MadaraSixPaths = true, MinatoEdoKcm = true, SageHashirama = true,
                          ObitoZetsu = true, ObitoUnmask = true, DanzoAwakened = true, NarutoBaryon = true, MomoshikiImmortal = true,
                          FinalNaruto = true, NarutoRikudou = true, BorutoTBV = true,
                          KawakiAdult = true, KabutoSageMode = true, PainBreakArmor = true,
                          SaradaAdult = true, MitsukiTBV = true, MenmaUnmasked = true, LeeBruceLee = true, RockLeeBruceLee = true}
    local function addIfExists(filePath, frameName)
        if tools.fileExists(filePath) then
            tools.addSingleSprite(filePath, frameName)
        end
    end
    for _, h in ipairs(heroes) do
        for s = 1, 5 do
            addIfExists(string.format('UI/%s_skill%d.png', h, s), string.format('%s_skill%d.png', h, s))
        end
    end
    tools.addSingleSprite('UI/SasukeImmortal_skill1.png', 'SasukeImmortal_skill1.png')
    tools.addSingleSprite('UI/ImmortalSasuke_skill1.png', 'ImmortalSasuke_skill1.png')
    for _, h in ipairs({'Naruto', 'SageNaruto', 'RikudoNaruto', 'RockLee', 'Lee',
                        'Konan', 'Temari', 'Deidara', 'Itachi', 'MinatoHokage', 'Guy', 'Hiruzen', 'Tobirama', 'Jiraiya',
                        'Choji', 'Fuu', 'Hinata', 'Kankuro', 'Karin', 'Kiba', 'Nagato',
                        'Pain', 'PainChikusudo', 'PainNingendo', 'NagatoKid', 'PainRoninSamurai', 'NarutoKuramaLink', 'Hidan',
                        'Neji', 'Shikamaru', 'Shino', 'Tobi', 'SageJiraiya', 'ImmortalSasuke', 'SasukeImmortal', 'Suigetsu'}) do
        for s = 1, 5 do
            local p = string.format('UI/%s_skill%d.png', h, s)
            if tools.fileExists(p) then
                tools.addSingleSprite(p, string.format('%s_skill%d.png', h, s))
            end
        end
    end
    addIfExists('UI/NSWOS/select/None_select.png', 'None_select.png')
    addIfExists('UI/NSWOS/select/Black_select.png', 'Black_select.png')
    for i = 1, 6 do
        addIfExists(string.format('UI/NSWOS/record/skill_blink%d.png', i), string.format('skill_blink%d.png', i))
    end
    addIfExists('Maps/selector_map.png', 'selector_map.png')
    addIfExists('Maps/map_seal.png', 'map_seal.png')
    tools.addSingleSprite('UI/MG_skill1_1.png', 'MG_skill1_1.png')
    tools.addSingleSprite('UI/MG_skill2_1.png', 'MG_skill2_1.png')
    tools.addSingleSprite('UI/MG_skill3_1.png', 'MG_skill3_1.png')
    tools.addSingleSprite('UI/MG_skill4.png', 'MG_skill4.png')
    tools.addSingleSprite('UI/MG_skill5.png', 'MG_skill5.png')
    tools.addSingleSprite('UI/Mifune_skill1_1.png', 'Mifune_skill1_1.png')
    tools.addSingleSprite('UI/Mifune_skill3_1.png', 'Mifune_skill3_1.png')
    tools.addSingleSprite('UI/Hagoromo_skill6.png', 'Hagoromo_skill6.png')
    tools.addSingleSprite('UI/Hagoromo_skill7.png', 'Hagoromo_skill7.png')
end

function tools.is_c_type(userdata, cType)
    if type(userdata) == 'userdata' and tolua.type(userdata) == cType then
        return true
    end
    return false
end

function tools.initSqliteDB()
    KTools:initTableInDB()
    KTools:initColumeInDB()
end

function tools.printTable(mt)
    if type(mt) == 'table' then
        for key, value in pairs(mt) do
            print(' table -> ', key, ' : ', value)
        end
    else
        log('Invalid type %s is not a table object', type(mt))
    end
end

-- SQLite Utils

function tools.readCoinFromSQL()
    local coins = KTools:readCoinFromSQL()
    return coins
end

function tools.readWinNumFromSQL(heroName)
    return KTools:readWinNumFromSQL(heroName)
end

function tools.readRecordTimeFromSQL(heroName)
    return KTools:readRecordTimeFromSQL(heroName)
end

function tools.printUserdata(ud)
    if type(ud) == 'userdata' then
        for key, value in pairs(getmetatable(ud)) do
            print(' table -> ', key, value)
        end
    else
        log('Invalid type %s is not a userdata object', type(ud))
    end
end

function CCSprite:fullScreen()
    self:setScaleX(display.width / self:getContentSize().width)
end

function CCNode:setTip(str)
    local tip = CCTips:create(str)
    self:addChild(tip, 5000)
end

--[[
    check has value in table
]]
function table:has(val)
    for _, v in ipairs(self) do if v == val then return true end end
    return false
end

--[[
    check has key in table
]]
function table:hasKey(key)
    for k, _ in ipairs(self) do if k == key then return true end end
    return false
end

function table.toCCArray(table)
    local arr = CCArray:create()
    arr:retain()
    for _, value in pairs(table) do arr:addObject(CCString:create(value)) end
    return arr
end

function director.replaceSceneWithFade(scene, time)
    if scene ~= nil and type(time) == 'number' and time > 0 then
        sharedDirector:replaceScene(CCTransitionFade:create(time, scene))
    end
end

function director.pushScene(scene)
    if scene ~= nil then sharedDirector:pushScene(scene) end
end

function director.popScene() sharedDirector:popScene() end

function director.sharedDirector() return sharedDirector end

function director.exit() sharedDirector:endToLua() end
