--[[--
    Centralized skin registry mapping selectable base characters to optional skin variants.
    Extensibility contract: adding a skin to a hero only adds an entry under HeroSkins.ByBase.
]]

HeroSkins = HeroSkins or {}

HeroSkins.ByBase = {
    Lee = {
        { id = 'Lee',         label = 'DEFAULT' },
        { id = 'LeeBruceLee', label = 'BRUCE LEE' },
    },
    NarutoKuramaLink = {
        { id = 'NarutoKuramaLink', label = 'DEFAULT' },
        { id = 'NarutoSage',       label = 'SAGE MODE' },
        { id = 'NarutoKCM',        label = 'KURAMA KCM' },
    },
}

local function resolveBase(heroId)
    if not heroId then return nil end
    if HeroSkins.ByBase[heroId] then
        return heroId
    end
    for baseId, list in pairs(HeroSkins.ByBase) do
        for _, entry in ipairs(list) do
            if entry.id == heroId then
                return baseId
            end
        end
    end
    return heroId
end

function HeroSkins.forHero(heroId)
    local base = resolveBase(heroId)
    return base and HeroSkins.ByBase[base] or nil
end

function HeroSkins.baseOf(heroId)
    return resolveBase(heroId)
end

function HeroSkins.labelOf(heroId)
    local list = HeroSkins.forHero(heroId)
    if not list then return nil end
    for _, entry in ipairs(list) do
        if entry.id == heroId then
            return entry.label
        end
    end
    return nil
end

function HeroSkins.nextSkin(baseId, currentId)
    local list = HeroSkins.forHero(baseId)
    if not list or #list <= 1 then return currentId or baseId end
    for i, entry in ipairs(list) do
        if entry.id == currentId then
            local nextIdx = (i % #list) + 1
            return list[nextIdx].id
        end
    end
    return list[1].id
end

return HeroSkins
