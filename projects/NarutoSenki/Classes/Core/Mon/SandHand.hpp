#pragma once
#include "MonCommon.hpp"

class SandHand : public OffsetAttackMonster
{
public:
	CREATE_FUNC(SandHand);

	void onSpawn(CharacterBase *caster) override
	{
		spawnWithOffset(caster, 48.0f, -4.0f, false);
	}
};
