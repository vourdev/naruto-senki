#pragma once
#include "Bullet.hpp"

class PaperSpear : public Bullet
{
public:
	CREATE_FUNC(PaperSpear);

	void onSpawn(CharacterBase *caster) override
	{
		setScale(0.8f);
		setPosition(Vec2(caster->getPositionX() + (caster->_isFlipped ? -68 : 68),
						 caster->getPositionY() + 42));
		attack(NAttack);
		setMove(192, 2.0f, false);
	}
};
