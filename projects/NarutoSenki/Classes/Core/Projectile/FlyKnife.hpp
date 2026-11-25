#pragma once
#include "Bullet.hpp"

class FlyKnife : public Bullet
{
public:
	CREATE_FUNC(FlyKnife);

	void onSpawn(CharacterBase *caster) override
	{
		setScale(0.8f);
		setPosition(Vec2(caster->getPositionX() + (caster->_isFlipped ? -32 : 32),
						 caster->getPositionY() + caster->getHeight() / 2));
		setEaseIn(224, 2.0f);
		attack(NAttack);
	}
};
