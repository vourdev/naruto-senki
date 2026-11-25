#pragma once
#include "MonCommon.hpp"

class KageBom : public CustomSpawnMonster
{
public:
	CREATE_FUNC(KageBom);

	void spawnTrapOnTarget(CharacterBase *caster, CharacterBase *target)
	{
		setMaster(caster);
		setPosition(Vec2(target->getPositionX(), target->getPositionY()));
		idle();
		attack(NAttack);
		getGameLayer()->addChild(this, -getPositionY());
	}
};
