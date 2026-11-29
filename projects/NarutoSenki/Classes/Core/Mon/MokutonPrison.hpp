#pragma once
#include "MonCommon.hpp"

/** MokutonPrison — Yamato Ougi 2 wood-cage trap spawned under nearby enemy heroes. */
class MokutonPrison : public CustomSpawnMonster
{
public:
	CREATE_FUNC(MokutonPrison);

	void spawnTrapOnTarget(CharacterBase *caster, CharacterBase *target)
	{
		setMaster(caster);
		setPosition(Vec2(target->getPositionX(), target->getPositionY()));
		idle();
		attack(NAttack);
		getGameLayer()->addChild(this, -getPositionY());
	}
};
