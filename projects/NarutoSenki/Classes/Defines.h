#pragma once
#include "cocos2d.h"
#include "SimpleAudioEngine.h"

#include "Data/Types.h"
#include "Data/UnitDefines.h"
#include "Data/Version.h"
#include "Enums/Audio.hpp"
#include "Enums/Character.h"
#include "Utils/Utils.h"

using namespace cocos2d;
using namespace CocosDenshion;
using namespace std;

#define winSize Director::sharedDirector()->getWinSize()
#define random(x) ((x) > 0 ? (rand() % (x)) : 0)

inline void seedRandOnce()
{
	static bool seeded = false;
	if (!seeded)
	{
		seeded = true;
		uint32_t seed = (uint32_t)time(nullptr) ^ (uint32_t)(uintptr_t)&seeded;
		srand(seed);
	}
}

#define setRand() seedRandOnce()

#define is_same(__Str1, __Str2) (strcmp(__Str1, __Str2) == 0)
#define to_cstr(var) (std::to_string(var).c_str())
