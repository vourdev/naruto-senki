#pragma once
#include "MonCommon.hpp"

class KageFeng : public OffsetAttackMonster
{
public:
	CREATE_FUNC(KageFeng);

	void onSpawn(CharacterBase *caster) override
	{
		spawnWithOffset(caster, 48.0f, -4.0f, false);
	}
};
