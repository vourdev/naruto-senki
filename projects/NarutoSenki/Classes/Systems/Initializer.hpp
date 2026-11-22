#pragma once
#include "Systems/CommandSystem.hpp"
#include "Utils/Cocos2dxHelper.hpp"

namespace Internal
{
	static void initAllSystems()
	{
		CommandSystem::reset();
		registerCustomHeroUISprites();
	}
} // namespace Internal
