#pragma once
#include "Bullet.hpp"

class Shintenshin : public Bullet
{
public:
	CREATE_FUNC(Shintenshin);

	void onSpawn(CharacterBase *caster) override
	{
		setAnchorPoint(Vec2(0.5f, 0));
		setPosition(Vec2(caster->getPositionX() + (caster->_isFlipped ? -42 : 42),
						 caster->getPositionY()));
		_originY = caster->getPositionY();
		setEaseIn(196, 2.0f);
		attack(NAttack);
		caster->addMonEntry(this);
	}
};
