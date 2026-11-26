#pragma once
#include "MonCommon.hpp"

class IbikiKage2 : public CustomSpawnMonster
{
public:
	CREATE_FUNC(IbikiKage2);

	void onSpawn(CharacterBase *caster) override
	{
		caster->addMonEntry(this);
		attack(NAttack);
		getGameLayer()->addChild(this, -getPositionY());
	}
};
