#pragma once
#include "Bullet.hpp"

class HugeSRK : public Bullet
{
public:
	CREATE_FUNC(HugeSRK);

	void onSpawn(CharacterBase *caster) override
	{
		setScale(0.8f);
		setPosition(Vec2(caster->getPositionX() + (caster->_isFlipped ? -76 : 76),
						 caster->getPositionY() + caster->getHeight() / 2));
		if (caster->_skillUPBuffValue)
			setNAttackValue(getNAttackValue() + caster->_skillUPBuffValue);

		scheduleOnce(schedule_selector(Bullet::setAttack), 0.5f);
		caster->scheduleOnce(schedule_selector(CharacterBase::setBulletGroup), 0.2f);
		setEaseIn(224, 5.0f);
	}
};
