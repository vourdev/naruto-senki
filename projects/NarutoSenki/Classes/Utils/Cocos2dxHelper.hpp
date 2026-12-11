#pragma once
#include "cocos2d.h"
#include "../../../scripting/lua/cocos2dx_support/CCLuaEngine.h"
#include "Utils/CCDeprecated.h"
#include "Utils/Diagnostics.hpp"
#include "Data/CharacterRegistry.h"

#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32 || CC_TARGET_PLATFORM == CC_PLATFORM_MAC
#include <format>
#else
#define FMT_HEADER_ONLY
#define FMT_CONSTEVAL
#include "fmt/core.h"

using namespace fmt;
#endif

using namespace cocos2d;
using namespace std;

#define nameof(varType) #varType
#define typeof(varType) typeid(varType).name()

#define to_uint(str) strtoul(str, nullptr, 10)
#define to_int(str) atoi(str)

#define RETURN_FALSE_IF(var) \
	if (var)                 \
		return false;

#define RETURN_TRUE_IF(var) \
	if (var)                \
		return true;

#define get_luastack LuaEngine::defaultEngine()->getLuaStack()
#define lua_getL auto L = LuaEngine::defaultEngine()->getLuaStack()->getLuaState();

namespace LuaBridge
{
static inline bool isReady()
{
	return LuaEngine::defaultEngine() != nullptr && LuaEngine::defaultEngine()->getLuaStack() != nullptr;
}

static inline bool hasGlobalFunction(lua_State *L, const char *funcName)
{
	lua_getglobal(L, funcName);
	if (!lua_isfunction(L, -1))
	{
		lua_pop(L, 1);
		return false;
	}
	return true;
}

static inline bool callGlobalNoArgs(const char *funcName, const char *context = nullptr)
{
	if (!isReady())
	{
		CCLOG("[LuaBridge] Lua engine not ready when calling %s", funcName ? funcName : "<null>");
		return false;
	}

	lua_getL;
	if (!funcName || !hasGlobalFunction(L, funcName))
	{
		CCLOG("[LuaBridge] Lua global function not found: %s (context: %s)",
			  funcName ? funcName : "<null>",
			  context ? context : "none");
		return false;
	}

	if (lua_pcall(L, 0, 0, 0) != LUA_OK)
	{
		const char *error = lua_tostring(L, -1);
		CCLOG("[LuaBridge] Failed to call %s (context: %s), error: %s",
			  funcName,
			  context ? context : "none",
			  error ? error : "<no error>");
		lua_pop(L, 1);
		return false;
	}

	return true;
}
} // namespace LuaBridge

#define lua_call_func(func_name) LuaBridge::callGlobalNoArgs(func_name, __FUNCTION__)

#define lua_call_init_func lua_call_handler_auto

#define lua_call_handler_auto                         \
	if (m_nScriptHandler != 0)                        \
	{                                                 \
		int handler = m_nScriptHandler;               \
		auto pStack = get_luastack;                   \
		pStack->executeFunctionByHandler(handler, 0); \
		m_nScriptHandler = 0; /* Only called once */  \
	}

#define lua_call_handler(handler) \
	auto pStack = get_luastack;   \
	pStack->executeFunctionByHandler(handler, 0);

/**
 * Sprite helpers
 */

#define FULL_SCREEN_SPRITE(__SPRITE__) \
	__SPRITE__->setScaleX(winSize.width / __SPRITE__->getContentSize().width);

static inline void addSprites(const string &plistName)
{
	SpriteFrameCache::sharedSpriteFrameCache()->addSpriteFramesWithFile(plistName.c_str());
}

static inline void removeSprites(const string &plistName)
{
	if (plistName.empty() || !FileUtils::sharedFileUtils()->isFileExist(plistName.c_str()))
		return;
	SpriteFrameCache::sharedSpriteFrameCache()->removeSpriteFramesFromFile(plistName.c_str());
}

static inline SpriteFrame *getSpriteFrame(const string &name)
{
	auto cache = SpriteFrameCache::sharedSpriteFrameCache();
	auto frame = cache->spriteFrameByName(name.c_str());
	if (!frame)
	{
		if (name.rfind(".png") == string::npos)
			frame = cache->spriteFrameByName((name + ".png").c_str());
		else if (name.length() > 4)
			frame = cache->spriteFrameByName(name.substr(0, name.length() - 4).c_str());
	}
	return frame;
}

static inline void addSingleSprite(const string &filePath, const string &frameName)
{
	// Callers register optional art (labels, rpf, ...) for every hero: a missing
	// file is expected and stays silent; only a file that fails to decode is logged.
	if (!FileUtils::sharedFileUtils()->isFileExist(filePath.c_str()))
		return;
	auto tex = CCTextureCache::sharedTextureCache()->addImage(filePath.c_str());
	if (tex)
	{
		auto sz = tex->getContentSize();
		auto rect = Rect(0, 0, sz.width, sz.height);
		auto frame = SpriteFrame::createWithTexture(tex, rect);
		auto cache = SpriteFrameCache::sharedSpriteFrameCache();
		cache->addSpriteFrame(frame, frameName.c_str());
		if (frameName.rfind(".png") == string::npos)
		{
			cache->addSpriteFrame(frame, (frameName + ".png").c_str());
		}
		else if (frameName.length() > 4)
		{
			cache->addSpriteFrame(frame, frameName.substr(0, frameName.length() - 4).c_str());
		}
	}
	else
	{
		Diagnostics::logMissingTexture("SingleSprite", filePath.c_str());
	}
}

static inline void addSingleSpriteIfExists(const string &filePath, const string &frameName)
{
	if (FileUtils::sharedFileUtils()->isFileExist(filePath))
		addSingleSprite(filePath, frameName);
}

static inline void registerCustomHeroUISprites()
{
	for (const auto &hero : CharacterRegistry::getCustomHeroes())
	{
		const char *h = hero.name;
		for (int s = 1; s <= 5; ++s)
		{
			addSingleSprite(format("UI/{}_skill{}.png", h, s), format("{}_skill{}.png", h, s));
		}
	}
	addSingleSpriteIfExists("UI/NSWOS/hud/skull.png", "skull.png");
	addSingleSprite("UI/MG_skill1_1.png", "MG_skill1_1.png");
	addSingleSprite("UI/MG_skill2_1.png", "MG_skill2_1.png");
	addSingleSprite("UI/MG_skill3_1.png", "MG_skill3_1.png");
	addSingleSprite("UI/MG_skill4.png", "MG_skill4.png");
	addSingleSprite("UI/MG_skill4_1.png", "MG_skill4_1.png");
	addSingleSprite("UI/MG_skill5.png", "MG_skill5.png");
	addSingleSprite("UI/Mifune_skill1_1.png", "Mifune_skill1_1.png");
	addSingleSprite("UI/Mifune_skill3_1.png", "Mifune_skill3_1.png");
	addSingleSprite("UI/Yamato_skill1_1.png", "Yamato_skill1_1.png");
	addSingleSprite("UI/Yamato_skill2_1.png", "Yamato_skill2_1.png");
	addSingleSprite("UI/NagatoKid_skill1_1.png", "NagatoKid_skill1_1.png");
	addSingleSprite("UI/NagatoKid_skill2_1.png", "NagatoKid_skill2_1.png");
	addSingleSprite("UI/NarutoRikudou_skill1_1.png", "NarutoRikudou_skill1_1.png");
	addSingleSprite("UI/NarutoRikudou_skill2_1.png", "NarutoRikudou_skill2_1.png");
	addSingleSprite("UI/Hagoromo_skill6.png", "Hagoromo_skill6.png");
	addSingleSprite("UI/Hagoromo_skill7.png", "Hagoromo_skill7.png");
	for (int i = 1; i <= 5; ++i)
	{
		addSingleSprite(format("UI/ImmortalSasuke_skill{}.png", i), format("ImmortalSasuke_skill{}.png", i));
		addSingleSprite(format("UI/SasukeImmortal_skill{}.png", i), format("SasukeImmortal_skill{}.png", i));
	}
	for (int i = 1; i <= 5; ++i)
		addSingleSprite(format("UI/SageJiraiya_skill{}.png", i), format("SageJiraiya_skill{}.png", i));
	// forms / units / stock replacements with HD UI/{h}_skill{i}.png overriding UI/HUD.plist frames
	for (auto h : {"Naruto", "SageNaruto", "RikudoNaruto", "RockLee", "Lee", "Jugo",
				   "Konan", "Temari", "Deidara", "Itachi", "MinatoHokage", "Guy", "Hiruzen", "Tobirama", "Jiraiya",
				   "Choji", "Fuu", "Hinata", "Kankuro", "Karin", "Kiba", "Nagato",
				   "Neji", "Shikamaru", "Shino", "Tobi", "SageJiraiya", "ImmortalSasuke", "SasukeImmortal",
				   "Kakashi", "Kakuzu", "Kabuto", "Kiba", "Hinata", "Nagato", "Hidan",
				   "Pain", "PainChikusudo", "PainNingendo", "NagatoKid", "PainRoninSamurai", "NarutoKuramaLink"})
	{
		for (int i = 1; i <= 5; ++i)
		{
			const string p = format("UI/{}_skill{}.png", h, i);
			if (FileUtils::sharedFileUtils()->isFileExist(p))
			{
				addSingleSprite(p, format("{}_skill{}.png", h, i));
			}
		}
	}
	addSingleSpriteIfExists("UI/option_btn.png", "option_btn.png");
	for (int g = 9; g <= 11; ++g)
	{
		addSingleSpriteIfExists(format("Gears/gear_{:02d}.png", g), format("gear_{:02d}.png", g));
		addSingleSpriteIfExists(format("Gears/gearDetail_{:02d}.png", g), format("gearDetail_{:02d}.png", g));
	}
	// every small gear icon (result screen, Training inspector, HUD fallback) uses the new
	// art instead of the 34 px Kenshin icons from Gears.plist
	for (int g = 0; g <= 14; ++g)
	{
		const string path = format("UI/NSWOS/hud/smallgear_{:02d}.png", g);
		if (FileUtils::sharedFileUtils()->isFileExist(path))
		{
			auto tex = TextureCache::sharedTextureCache()->addImage(path.c_str());
			if (tex)
			{
				const CCSize sz = tex->getContentSize();
				SpriteFrameCache::sharedSpriteFrameCache()->addSpriteFrame(
					SpriteFrame::createWithTexture(tex, CCRect(0, 0, sz.width, sz.height)),
					format("gear_{:02d}.png", g).c_str());
			}
		}
	}
}

#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32 || CC_TARGET_PLATFORM == CC_PLATFORM_MAC

template <class... _Types>
static inline SpriteFrame *getSpriteFrame(std::format_string<_Types...> _Fmt, _Types &&..._Args)
{
	return getSpriteFrame(std::format(_Fmt, std::forward<_Types>(_Args)...));
}

#else

// Use fmt lib for platforms without C++20 std::format support

template <class... _Types>
static inline SpriteFrame *getSpriteFrame(fmt::format_string<_Types...> _Fmt, _Types &&..._Args)
{
	return getSpriteFrame(fmt::format(_Fmt, _Args...));
}

#endif
