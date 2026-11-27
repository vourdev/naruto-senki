#pragma once
#include "Bullet.hpp"

class HiraishinKunai : public Bullet
{
public:
	CREATE_FUNC(HiraishinKunai);

	void onSpawn(CharacterBase *caster) override
	{
		setScale(0.8f);
		setPosition(Vec2(caster->getPositionX() + (caster->_isFlipped ? -42 : 42),
						 caster->getPositionY() + caster->getHeight() / 2));
		_originY = caster->getPositionY();
		setEaseIn(196, 2.0f);
		attack(NAttack);
		caster->addMonEntry(this);
	}

protected:
	void dealloc() override
	{
		stopAllActions();
		// teleport to the kunai only when the thrower has the strike action (skill11 -> skillSPC2Array);
		// without it sAttack(SKILL2) would just throw another kunai, forever
		if (_master && _master->getState() == State::SATTACK && _master->isHiraishinUser() && _master->skillSPC2Array)
		{
			_master->setState(State::NATTACK);
			_master->_markPoint = Vec2(getPositionX(), _originY);
			_master->changeAction2();
			_master->_isCanSkill2 = true;
			_master->sAttack(SKILL2);
		}
		if (_master)
			_master->removeMon(this);
		removeFromParent();
	}
};
