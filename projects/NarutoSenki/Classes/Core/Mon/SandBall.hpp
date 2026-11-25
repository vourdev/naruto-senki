#pragma once
#include "MonCommon.hpp"

class SandBall : public OffsetAttackMonster
{
public:
	CREATE_FUNC(SandBall);

	void onSpawn(CharacterBase *caster) override
	{
		spawnWithOffset(caster, 48.0f, -4.0f, false);
	}
};
