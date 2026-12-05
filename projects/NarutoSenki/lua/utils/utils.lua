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
                    'Muu', 'Hayate', 'Iruka', 'Darui', 'Ao', 'ObitoRikudou', 'ObitoZetsu', 'Isshiki', 'Chojuro',
                    'Kushimaru', 'Omoi', 'Ibiki', 'Yamato', 'Mangetsu',
                    'Hamura', 'Momoshiki', 'MomoshikiImmortal', 'NarutoHokage', 'NarutoBaryon', 'Borushiki', 'KonohamaruAdult', 'Kawaki', 'KawakiAdult', 'Mitsuki', 'OugaYatsume', 'Matsuri', 'KillerBee',
                    'Danzo', 'DanzoAwakened', 'Fu', 'Torune', 'Jirobo', 'Kidomaru', 'Sakon&Ukon', 'Tayuya', 'Zetsu',
                    'ImmortalSasuke', 'ShindenSasuke',
                    'NarutoKuramaLink', 'FinalNaruto', 'NarutoRikudou', 'HanJinchuriki', 'RoshiEdo',
                    'Nagato', 'PainChikusudo', 'PainNingendo', 'NagatoKid', 'PainShurado',
                    'Fugaku', 'Gengetsu', 'KinkakuGinkaku', 'KashinKoji',
                    'RikudoSennin', 'UzumakiAshina', 'UzumakiMito',
                    'Sarada', 'Kushina', 'Pakura', 'Hanzo', 'Haku', 'KabutoSageMode',
                    'Deepa', 'Inojin', 'Jura', 'Shibai', 'Tsubaki', 'Urashiki', 'BorutoTBV', 'Code',
                    'Cee', 'Mizuki', 'Aoba', 'Raido', 'Motoi', 'PainRoninSamurai',
                    'Rin', 'Raikage3', 'Rasa', 'ObitoWar', 'MetalLee', 'SumireKakei', 'Akatsuchi', 'Fukasaku'}
    -- transform-only forms have no card in the select menu, hence no name font
    local noSelectMenu = {SasukeRinnegan = true, MadaraUchiha = true, MadaraSixPaths = true, MinatoEdoKcm = true, SageHashirama = true,
                          ObitoZetsu = true, DanzoAwakened = true, NarutoBaryon = true, MomoshikiImmortal = true,
                          FinalNaruto = true, NarutoRikudou = true, BorutoTBV = true,
                          KawakiAdult = true, KabutoSageMode = true}
    local function addIfExists(filePath, frameName)
        if tools.fileExists(filePath) then
            tools.addSingleSprite(filePath, frameName)
        end
    end
    for _, h in ipairs(heroes) do
        for s = 1, 5 do
            addIfExists(string.format('UI/%s_skill%d.png', h, s), string.format('%s_skill%d.png', h, s))
        end
        addIfExists(string.format('Select/%s_select.png', h), string.format('%s_select.png', h))
        if not noSelectMenu[h] then
            addIfExists(string.format('Select/%s_font.png', h), string.format('%s_font.png', h))
        end
        addIfExists(string.format('Select/%s_half.png', h), string.format('%s_half.png', h))
        addIfExists(string.format('UI/%s_avatar.png', h), string.format('%s_avatar.png', h))
        addIfExists(string.format('Ougis/%s_CutIn.png', h), string.format('%s_CutIn.png', h))
        addIfExists(string.format('Result/%s_small.png', h), string.format('%s_small.png', h))
        addIfExists(string.format('Report/%s_rp.png', h), string.format('%s_rp.png', h))
        addIfExists(string.format('Record/%s_full.png', h), string.format('%s_full.png', h))
        for s = 1, 5 do
            addIfExists(string.format('Record/%s_label%d.png', h, s), string.format('%s_label%d.png', h, s))
        end
    end
    for s = 1, 5 do
        addIfExists(string.format('Record/Sasori_label%d.png', s), string.format('Sasori_label%d.png', s))
    end
    tools.addSingleSprite('UI/SasukeImmortal_skill1.png', 'SasukeImmortal_skill1.png')
    tools.addSingleSprite('UI/ImmortalSasuke_skill1.png', 'ImmortalSasuke_skill1.png')
    addIfExists('Select/MinatoHokage_select.png', 'MinatoHokage_select.png')
    addIfExists('Select/MinatoHokage_half.png', 'MinatoHokage_half.png')
    addIfExists('Select/MinatoHokage_font.png', 'MinatoHokage_font.png')
    addIfExists('UI/MinatoHokage_avatar.png', 'MinatoHokage_avatar.png')
    addIfExists('UI/MinatoHokage_avatar.png', 'MinatoHokage_avator.png')
    addIfExists('Ougis/MinatoHokage_CutIn.png', 'MinatoHokage_CutIn.png')
    addIfExists('Result/MinatoHokage_small.png', 'MinatoHokage_small.png')
    addIfExists('Report/MinatoHokage_rp.png', 'MinatoHokage_rp.png')
    addIfExists('Report/MinatoHokage_rpf.png', 'MinatoHokage_rpf.png')
    addIfExists('Record/MinatoHokage_full.png', 'Record/MinatoHokage_full.png')
    for _, h in ipairs({'Naruto', 'SageNaruto', 'RikudoNaruto', 'RockLee', 'Lee',
                        'Deidara', 'Itachi', 'MinatoHokage', 'Guy', 'Hiruzen', 'Tobirama', 'Jiraiya',
                        'Choji', 'Fuu', 'Hinata', 'Kankuro', 'Karin', 'Kiba', 'Nagato',
                        'Pain', 'PainChikusudo', 'PainNingendo', 'NagatoKid', 'PainRoninSamurai', 'NarutoKuramaLink', 'Hidan',
                        'Neji', 'Shikamaru', 'Shino', 'Tobi', 'SageJiraiya', 'ImmortalSasuke', 'SasukeImmortal'}) do
        for s = 1, 5 do
            local p = string.format('UI/%s_skill%d.png', h, s)
            if tools.fileExists(p) then
                tools.addSingleSprite(p, string.format('%s_skill%d.png', h, s))
            end
        end
    end
    -- stock heroes whose kit was replaced by a pack (mirror of Cocos2dxHelper.hpp
    -- registerCustomHeroUISprites): loose UI art overrides their atlas frames, e.g. the V7
    -- Select/Pain_font.png plate over the one in Select.plist
    for _, h in ipairs({'Kiba', 'Hinata', 'Nagato', 'Pain', 'Neji', 'Karin'}) do
        for _, fs in ipairs({{'Select/', '_select.png'}, {'Select/', '_half.png'}, {'Select/', '_font.png'},
                             {'UI/', '_avatar.png'}, {'Ougis/', '_CutIn.png'}, {'Record/', '_full.png'},
                             {'Result/', '_small.png'}, {'Report/', '_rp.png'}, {'Report/', '_rpf.png'}}) do
            local frame = h .. fs[2]
            local p = fs[1] .. frame
            if tools.fileExists(p) then
                tools.addSingleSprite(p, frame)
            end
        end
    end
    addIfExists('UI/NSWOS/select/None_select.png', 'None_select.png')
    addIfExists('UI/NSWOS/select/Black_select.png', 'Black_select.png')
    for i = 1, 6 do
        addIfExists(string.format('UI/NSWOS/record/skill_blink%d.png', i), string.format('skill_blink%d.png', i))
    end
    addIfExists('Report/Dummy_rp.png', 'Dummy_rp.png')
    addIfExists('Select/unknown_half.png', 'unknown_half.png')
    addIfExists('Select/left_arrow.png', 'left_arrow.png')
    addIfExists('Select/right_arrow.png', 'right_arrow.png')
    addIfExists('Select/undo.png', 'undo.png')
    addIfExists('Maps/selector_map.png', 'selector_map.png')
    addIfExists('Maps/map_seal.png', 'map_seal.png')
    addIfExists('UI/MG_avatar.png', 'MG_avatar.png')
    tools.addSingleSprite('UI/MG_skill1_1.png', 'MG_skill1_1.png')
    tools.addSingleSprite('UI/MG_skill2_1.png', 'MG_skill2_1.png')
    tools.addSingleSprite('UI/MG_skill3_1.png', 'MG_skill3_1.png')
    tools.addSingleSprite('UI/MG_skill4.png', 'MG_skill4.png')
    tools.addSingleSprite('UI/MG_skill5.png', 'MG_skill5.png')
    tools.addSingleSprite('UI/Mifune_skill1_1.png', 'Mifune_skill1_1.png')
    tools.addSingleSprite('UI/Mifune_skill3_1.png', 'Mifune_skill3_1.png')
    tools.addSingleSprite('UI/Hagoromo_skill6.png', 'Hagoromo_skill6.png')
    tools.addSingleSprite('UI/Hagoromo_skill7.png', 'Hagoromo_skill7.png')
    addIfExists('Ougis/MG_CutIn.png', 'MG_CutIn.png')
    addIfExists('Result/MG_small.png', 'MG_small.png')
    addIfExists('Report/MG_rp.png', 'MG_rp.png')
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
