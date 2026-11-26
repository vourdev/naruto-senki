#pragma once
#include "Defines.h"
#include "Utils/Cocos2dxHelper.hpp"
#include <string>

class OugisCutInTemplate : public Node
{
public:
	static OugisCutInTemplate *create(const std::string &heroName, Group casterGroup, bool isAllySide);
	static void preloadForHero(const std::string &heroName);

private:
	bool initWithData(const std::string &heroName, Group casterGroup, bool isAllySide);
	static std::string resolveNswosAlias(const std::string &heroName);
	static SpriteFrame *resolveNswosCutInFrame(const std::string &heroName);
	static SpriteFrame *resolveFallbackFrame(const std::string &heroName, bool &isHalfPortrait);
};
