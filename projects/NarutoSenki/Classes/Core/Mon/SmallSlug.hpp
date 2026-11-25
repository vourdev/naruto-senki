#pragma once
#include "MonCommon.hpp"

class SmallSlug : public CustomSpawnMonster
{
public:
	CREATE_FUNC(SmallSlug);

	void onSpawn(CharacterBase *caster) override
	{
		if (caster->getMonCount() < 3)
		{
			setSkillEffect("smk");
			caster->addMonEntry(this);
			doAI();
			getGameLayer()->addChild(this, -getPositionY());
		}
	}

protected:
	void setAI(float dt) override
	{
		if (notFindHero(0) && notFindFlog(0))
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
			}
		}
		else
		{
			idle();
		}
	}

	void dealloc() override
	{
		stopAllActions();
		unschedule(schedule_selector(CharacterBase::setAI));
		setState(State::DEAD);
		if (_secmaster)
			_secmaster->removeMon(this);
		removeFromParent();
	}
};
