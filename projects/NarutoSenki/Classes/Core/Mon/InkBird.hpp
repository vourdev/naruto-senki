#pragma once
#include "MonCommon.hpp"

class InkBird : public CustomSpawnMonster
{
public:
	CREATE_FUNC(InkBird);

	void onSpawn(CharacterBase *caster) override
	{
		caster->addMonEntry(this);
		attack(NAttack);
		getGameLayer()->addChild(this, -getPositionY());
	}
};
