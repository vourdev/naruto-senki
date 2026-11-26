#pragma once
#include "MonCommon.hpp"

class ItachiSusano : public CustomSpawnMonster
{
public:
	CREATE_FUNC(ItachiSusano);

	void onSpawn(CharacterBase *caster) override
	{
		caster->addMonEntry(this);
		setFlipX(caster->_isFlipped);
		setAnchorPoint(Vec2(0.5f, 0));
		setPosition(Vec2(146 / 2 - 10, -40));
		caster->addChild(this, -1000);
	}
};
