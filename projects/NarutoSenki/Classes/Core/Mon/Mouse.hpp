#pragma once
#include "MonCommon.hpp"

class Mouse : public CustomSpawnMonster
{
public:
	CREATE_FUNC(Mouse);

protected:
	void setAI(float dt) override
	{
		if (notFindHero(0))
			_mainTarget = nullptr;

		if (_mainTarget)
		{
			Vec2 sp = Vec2(_mainTarget->getPositionX(), _mainTarget->_originY ? _mainTarget->_originY : _mainTarget->getPositionY()) -
					  Vec2(getPositionX(), _originY ? _originY : getPositionY());
			if (abs(sp.x) > 32 || abs(sp.y) > 16)
			{
				walk(sp.getNormalized());
			}
			else
			{
				changeSide(sp);
				attack(NAttack);
				unschedule(schedule_selector(CharacterBase::setAI));
			}
		}
		else
		{
			idle();
		}
	}
};
