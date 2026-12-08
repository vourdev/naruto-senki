#pragma once
#include "Parents.hpp"

/**
 * EidaDaemon — Eida's autonomous companion summon (Eida skill01 setClone 0, Unit/Kugutsu/EidaDaemon).
 * Unlike Chiyo's tight-leash Parents, Daemon roams within puppet leash range (kAttackRange - 48),
 * automatically chases nearest Hero -> Flog -> Tower targets, and triggers its own skill01 or Eida's
 * linked commands/ride independently of whether Eida is standing still.
 */
class EidaDaemon : public GuardianPuppet
{
public:
	void perform() override
	{
		if (notFindHero(kAttackRange - 32, true))
		{
			if (notFindFlog(kAttackRange - 32, true))
			{
				if (notFindTower(kAttackRange - 32, true))
					_mainTarget = nullptr;
			}
		}

		Vec2 moveDirection;
		const float leash = _mainTarget ? (kAttackRange + 48) : (kAttackRange - 48);
		if (abs((_master->getPosition() - getPosition()).x) > leash && !_skillChangeBuffValue)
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
				if (_skillChangeBuffValue)
				{
					if (_state != State::NATTACK)
					{
						moveDirection = sp.getNormalized();
						walk(moveDirection);
					}
					return;
				}
				if (isFreeState())
				{
					moveDirection = sp.getNormalized();
					walk(moveDirection);
				}
				return;
			}

			if (isFreeState())
			{
				changeSide(sp);
				if (!_skillChangeBuffValue && _mainTarget->isNotFlog() && !_mainTarget->isTower())
				{
					if (_master->_isCanSkill3 && _mainTarget->getDEF() < 5000 &&
						(_master->_isControlled || _master->_isAI) && _master->isFreeState())
					{
						_master->attack(SKILL3);
						return;
					}
					if (_isCanSkill1 && _mainTarget->getDEF() < 5000)
					{
						attack(SKILL1);
						scheduleOnce(schedule_selector(CharacterBase::enableSkill1), _sAttackCD1);
						return;
					}
					if (_master->_isCanSkill2 && _mainTarget->getDEF() < 5000 &&
						(_master->_isControlled || _master->_isAI) && _master->isFreeState())
					{
						_master->attack(SKILL2);
						return;
					}
				}
				attack(NAttack);
			}
			return;
		}

		if (abs((_master->getPosition() - getPosition()).x) > kAttackRange - 64)
		{
			if (isFreeState())
			{
				moveDirection = getDirByMoveTo(_master);
				walk(moveDirection);
				return;
			}
		}
		else if (_state == State::WALK || _state == State::IDLE)
		{
			if (_master->getState() == State::WALK ||
				_master->getState() == State::NATTACK ||
				_master->getState() == State::SATTACK ||
				_master->getState() == State::OATTACK)
			{
				stepOn();
			}
			else if (_state == State::WALK)
			{
				idle();
			}
		}
	}

	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
			return MIN(drawn, front ? 64.0f : 32.0f);
		return MIN(drawn, front ? 160.0f : 64.0f);
	}

protected:
	int riderAttackValue() const override { return 1960; }
};
