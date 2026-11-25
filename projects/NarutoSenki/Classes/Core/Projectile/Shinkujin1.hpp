#pragma once
#include "Bullet.hpp"

class Shinkujin1 : public Bullet
{
public:
	CREATE_FUNC(Shinkujin1);

	void onSpawn(CharacterBase *caster) override
	{
		setPosition(Vec2(caster->getPositionX() + (caster->_isFlipped ? -32 : 32),
						 caster->getPositionY() + 20));
		attack(NAttack);
		setMove(192, 1.5f, false);
	}
};
