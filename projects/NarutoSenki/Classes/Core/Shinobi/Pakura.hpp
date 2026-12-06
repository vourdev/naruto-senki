#pragma once
#include "GenericShinobi.hpp"
#include "Core/Mon/KageBom.hpp"

/**
 * Pakura (Scorch Style) — imported from Ninja Pixel 4 via `narsen import`.
 * skill01 places PakuraKageBom scorch bombs via KageBom::spawnTrapOnTarget;
 * skill03 (cBuff 17) enters Scorch Orb stance (skill10..12: Idle/Walk/nAttack
 * launching PakuraYado/PakuraSoba/PakuraBakso until consumed by setActionResume
 * or the 15 s safety timer expires).
 */
class Pakura : public GenericShinobi
{
public:
	void setID(const string &name, Role role, Group group) override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		GenericShinobi::setID(name, role, group);
	}

	void dead() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		GenericShinobi::dead();
	}

	void attack(ABType type) override
	{
		if (type == NAttack && _skillChangeBuffValue == 17 && !_spcAttackType3.empty())
		{
			if (_state != State::IDLE && _state != State::WALK)
				return;
			if (isPlayer() && !getGameLayer()->getSkillFinish() && !_isOnlySkillLocked)
				return;
			_attackValue = getSpcAttackValue3() ? getSpcAttackValue3() : getNAttackValue();
			_attackType = _spcAttackType3;
			_attackRangeX = _spcAttackRangeX3;
			_attackRangeY = _spcAttackRangeY3;
			nAttack();
			return;
		}
		GenericShinobi::attack(type);
	}

	void changeAction() override
	{
		if (_skillChangeBuffValue == 17)
		{
			if (skillSPC1Array)
				setIdleAction(createAnimation(skillSPC1Array, 5, true, false));
			if (skillSPC2Array)
				setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
			if (skillSPC3Array)
				setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));
			unschedule(schedule_selector(CharacterBase::resumeAction));
			scheduleOnce(schedule_selector(CharacterBase::resumeAction), 15.0f);
		}
	}

	void setActionResume() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		restoreBaseActions();
	}

	void resumeAction(float dt) override
	{
		restoreBaseActions();
		CharacterBase::resumeAction(dt);
	}

	void onSetTrap(const string &trapType) override
	{
		if (trapType != "PakuraKageBom")
			return;

		bool spawned = false;
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() != hero->getGroup() && hero->isPlayerOrCom() && hero->getState() != State::DEAD && hero->_isVisable && !hero->_isSticking)
			{
				float distanceX = (hero->getPosition() - getPosition()).x;
				if (abs(distanceX) <= kAttackRange)
				{
					auto trap = KageBom::create();
					trap->setID(trapType, Role::Mon, getGroup());
					trap->spawnTrapOnTarget(this, hero);
					spawned = true;
				}
			}
		}
		if (!spawned)
		{
			auto trap = KageBom::create();
			trap->setID(trapType, Role::Mon, getGroup());
			trap->setMaster(this);
			trap->setPosition(Vec2(getPositionX() + (_isFlipped ? -96 : 96), getPositionY()));
			trap->idle();
			trap->attack(NAttack);
			getGameLayer()->addChild(trap, -trap->getPositionY());
		}
	}

private:
	void restoreBaseActions()
	{
		_skillChangeBuffValue = 0;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
	}
};
