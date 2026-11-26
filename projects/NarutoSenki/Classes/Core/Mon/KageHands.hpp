#pragma once
#include "MonCommon.hpp"

class KageHands : public CustomSpawnMonster
{
public:
	CREATE_FUNC(KageHands);

	void onSpawn(CharacterBase *caster) override
	{
		if (auto *m = caster->getMonMaster())
			m->addMonEntry(this);
		setPosition(Vec2(caster->getPositionX(), caster->getPositionY()));
		setAnchorPoint(Vec2(0.5f, 0.15f));
		attack(NAttack);
		getGameLayer()->addChild(this, -getPositionY());
	}
};
