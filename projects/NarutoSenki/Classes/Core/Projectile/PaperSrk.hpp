#pragma once
#include "Bullet.hpp"

class PaperSrk : public Bullet
{
public:
	CREATE_FUNC(PaperSrk);

	void onSpawn(CharacterBase *caster) override
	{
		setScale(0.8f);
		setPosition(Vec2(caster->getPositionX() + (caster->_isFlipped ? -32 : 32),
						 caster->getPositionY() + 52));
		attack(NAttack);
		setMove(192, 2.0f, false);
	}
};
