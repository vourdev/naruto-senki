#pragma once
#include "Hero.hpp"

/** Ouga — OugaYatsume's beast (OugaYatsume skill01 setClone 0), Unit/Kuchiyose/OugaYatsumeDog from
 *  the V6 "Ouga Yatsume" package (its Akamaru.xml). skill01 Tsuga charge (master skill02,
 *  setMonAttack 1); skill02 beast mode (buff 18, master skill03): skill10-12 idle/walk/nAttack with
 *  +skill02 attackValue per nAttack hit for attackRangeY s. Its death mounts the master again. */
class OugaYatsumeDog : public Hero
{
	void perform() override
	{
		if (notFindHero(kAttackRange - 32, true))
		{
			if (notFindFlog(kAttackRange - 32, true))
			{
				if (notFindTower(kAttackRange - 32, true))
				{
					_mainTarget = nullptr;
				}
			}
		}

		Vec2 moveDirection;

		if (abs((_master->getPosition() - getPosition()).x) > kAttackRange - 48)
		{
			if (isFreeState())
			{
				moveDirection = getDirByMoveTo(_master);
				walk(moveDirection);
				return;
			}
		}

		if (_mainTarget)
		{
			Vec2 sp = getDistanceToTarget();

			if (abs(sp.x) > 48 || abs(sp.y) > 32)
			{
				moveDirection = sp.getNormalized();
				walk(moveDirection);
			}
			else if (isFreeState())
			{
				changeSide(sp);
				// COM master: Ouga starts the Tsuga charge through the master's skill02
				if (_mainTarget->isNotFlog() && _master->_isCanSkill2 && _mainTarget->getDEF() < 5000 &&
					_master->isNotPlayer() && _master->isFreeState())
					_master->attack(SKILL2);
				else
					attack(NAttack);
			}

			return;
		}

		if (abs((_master->getPosition() - getPosition()).x) > kAttackRange - 64)
		{
			Vec2 moveDirection = getDirByMoveTo(_master);
			walk(moveDirection);
			return;
		}
		else
		{
			stepOn();
		}
	}

	void changeAction() override
	{
		if (!skillSPC1Array || !skillSPC2Array || !skillSPC3Array)
			return;

		if (_powerUPBuffValue)
			setNAttackValue(getNAttackValue() - _powerUPBuffValue);
		_powerUPBuffValue = getSAttackValue2();
		setNAttackValue(getNAttackValue() + _powerUPBuffValue);
		setIdleAction(createAnimation(skillSPC1Array, 5, true, false));
		setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
		setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));

		if (_state == State::NATTACK)
		{
			_state = State::WALK;
			idle();
		}
	}

	void resumeAction(float dt) override
	{
		if (_powerUPBuffValue)
		{
			setNAttackValue(getNAttackValue() - _powerUPBuffValue);
			_powerUPBuffValue = 0;
		}
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));

		if (isFreeState())
		{
			_state = State::WALK;
			idle();
		}
		CharacterBase::resumeAction(dt);
	}

	void dealloc() override
	{
		if (_master)
			_master->setActionResume();

		Hero::dealloc();
	}
};
