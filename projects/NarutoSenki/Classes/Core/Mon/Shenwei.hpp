#pragma once
#include "MonCommon.hpp"

class Shenwei : public OffsetAttackMonster
{
public:
	CREATE_FUNC(Shenwei);

	void onSpawn(CharacterBase *caster) override
	{
		spawnWithOffset(caster, 96.0f, 0.0f, true);
	}
};
