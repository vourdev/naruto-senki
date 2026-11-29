#pragma once
#include "MonCommon.hpp"

/**
 * Shadow-clone spawn from FinalNaruto skill01.
 * Chases the nearest living enemy hero (falling back to enemy minions if no hero
 * is available), performs its Rasengan nAttack once within melee range, and
 * self-destructs via nAttack's setDetonation event (or on a 4.5s safety timeout).
 */
class FinalNarutoFinalMon : public CustomSpawnMonster
{
public:
	CREATE_FUNC(FinalNarutoFinalMon);

	void onSpawn(CharacterBase *caster) override
	{
		caster->addMonEntry(this);
		doAI();
		getGameLayer()->addChild(this, -getPositionY());
		scheduleOnce(schedule_selector(FinalNarutoFinalMon::onTimeout), 4.5f);
	}

	void dealloc() override
	{
		unschedule(schedule_selector(FinalNarutoFinalMon::onTimeout));
		CustomSpawnMonster::dealloc();
	}

protected:
	void setAI(float dt) override
	{
		if (notFindHero(0))
		{
			if (notFindFlog(0))
				_mainTarget = nullptr;
		}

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

private:
	void onTimeout(float dt)
	{
		if (_state != State::DEAD)
		{
			dealloc();
		}
	}
};
