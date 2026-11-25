#pragma once
#include "MonCommon.hpp"

class SandBox : public OffsetAttackMonster
{
public:
	CREATE_FUNC(SandBox);

	void onSpawn(CharacterBase *caster) override
	{
		spawnWithOffset(caster, 48.0f, 0.0f, true, true);
	}
};
