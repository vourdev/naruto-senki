#include "BGLayer.h"

void BGLayer::initBg(int mapId)
{
	const auto path = GetMapBgPath(mapId);
	if (!FileUtils::sharedFileUtils()->isFileExist(path))
	{
		return;
	}
	bgMap = Sprite::create(path);
	if (bgMap)
	{
		bgMap->setAnchorPoint(Vec2(0, 0));
		bgMap->setPosition(Vec2(0, 192));
		addChild(bgMap);
	}
}
