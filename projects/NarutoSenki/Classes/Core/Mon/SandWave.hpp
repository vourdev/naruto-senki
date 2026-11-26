#pragma once
#include "MonCommon.hpp"

class SandWave : public OffsetAttackMonster
{
public:
	CREATE_FUNC(SandWave);

	void onSpawn(CharacterBase *caster) override
	{
		spawnWithOffset(caster, 48.0f, -4.0f, false);
	}
};
