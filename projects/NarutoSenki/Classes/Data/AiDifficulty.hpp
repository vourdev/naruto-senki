#pragma once
#include "cocos2d.h"

/**
 * COM AI difficulty, shared by the Options overlay and Classes/Core/Shinobi/GenericShinobi.hpp.
 * AUTO (omniscient) mode ignores this and always plays at Hard.
 */
namespace ai
{
enum Level
{
	Easy = 0,
	Normal = 1,
	Hard = 2,
};

static constexpr const char *kLevelKey = "aiSkillLevel";

inline int clampLevel(int level) { return level < Easy ? Easy : (level > Hard ? Hard : level); }

inline int getLevel()
{
	return clampLevel(UserDefault::sharedUserDefault()->getIntegerForKey(kLevelKey, Normal));
}

inline void setLevel(int level)
{
	auto ud = UserDefault::sharedUserDefault();
	ud->setIntegerForKey(kLevelKey, clampLevel(level));
	ud->flush();
}

inline const char *levelName(int level)
{
	switch (clampLevel(level))
	{
	case Easy: return "EASY";
	case Hard: return "HARD";
	default: return "NORMAL";
	}
}
} // namespace ai
