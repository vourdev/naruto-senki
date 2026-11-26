#pragma once
#include "MonCommon.hpp"

class Sabaku : public OffsetAttackMonster
{
public:
	CREATE_FUNC(Sabaku);

	void onSpawn(CharacterBase *caster) override
	{
		spawnWithOffset(caster, 48.0f, -4.0f, false);
	}
};
