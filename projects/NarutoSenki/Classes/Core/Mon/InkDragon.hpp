#pragma once
#include "MonCommon.hpp"

class InkDragon : public CustomSpawnMonster
{
public:
	CREATE_FUNC(InkDragon);

	void onSpawn(CharacterBase *caster) override
	{
		setPosition(Vec2(caster->_isFlipped ? caster->getPositionX() - 128 : caster->getPositionX() + 128,
						 caster->getPositionY()));
		attack(NAttack);
		setDirectMove(156, 2.0f, false);
		getGameLayer()->addChild(this, -getPositionY());
	}
};
