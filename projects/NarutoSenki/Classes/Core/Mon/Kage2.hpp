#pragma once
#include "MonCommon.hpp"

class Kage2 : public CustomSpawnMonster
{
public:
	CREATE_FUNC(Kage2);

	void onSpawn(CharacterBase *caster) override
	{
		caster->addMonEntry(this);
		attack(NAttack);
		getGameLayer()->addChild(this, -getPositionY());
	}
};
