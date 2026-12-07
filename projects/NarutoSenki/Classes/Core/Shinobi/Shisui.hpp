#pragma once
#include "GenericShinobi.hpp"

/**
 * Shisui — V11 kit (shipped in the Tsunade slot, imported via `./narsen import --replace`).
 * Skill05 (cBuff 18, 15s) activates Full Susanoo Transform Mode reading positional actions 17/18/19
 * (skillSPC1Array = Idle, skillSPC2Array = Walk, skillSPC3Array = nAttack) with +5000 DEF,
 * super armor, locked skills/ougis, and cleanup across death/resume/reset.
 */
class Shisui : public GenericShinobi
{
public:
	void setID(const string &name, Role role, Group group) override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		cleanupSusanooState();
		GenericShinobi::setID(name, role, group);
	}

	void dead() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		cleanupSusanooState();
		GenericShinobi::dead();
	}

	bool aiCanCast(int skill) override
	{
		if (_inSusanoo)
			return false;
		return GenericShinobi::aiCanCast(skill);
	}

	void attack(ABType type) override
	{
		if (_inSusanoo)
		{
			if (type != NAttack)
				return;
			if (_skillChangeBuffValue == 18 && !_spcAttackType3.empty())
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
			}
			return;
		}
		GenericShinobi::attack(type);
	}

	void changeAction() override
	{
		if (_skillChangeBuffValue == 18 && !_inSusanoo)
		{
			_inSusanoo = true;
			if (skillSPC1Array)
				setIdleAction(createAnimation(skillSPC1Array, 5, true, false));
			if (skillSPC2Array)
				setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
			if (skillSPC3Array)
				setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));

			setTempAttackValue1(getNAttackValue());
			_susanooAttack = getSpcAttackValue3() ? getSpcAttackValue3() : getNAttackValue();
			setNAttackValue(_susanooAttack);
			_baseNAttackRangeX = _nAttackRangeX;
			_baseNAttackRangeY = _nAttackRangeY;
			if (_spcAttackRangeX3 > 0)
				_nAttackRangeX = _spcAttackRangeX3;
			if (_spcAttackRangeY3 > 0)
				_nAttackRangeY = _spcAttackRangeY3;

			_defense += 5000;
			_isArmored = true;
			_isOnlySkillLocked = true;
			lockAllSkillButtons();
			setBuffEffect("tBuff");
			if (_hpBar)
				_hpBar->setVisible(false);
		}
	}

	void setActionResume() override
	{
		if (_skillChangeBuffValue == 18 || _inSusanoo)
		{
			unschedule(schedule_selector(CharacterBase::resumeAction));
			cleanupSusanooState();
		}
	}

	void resumeAction(float dt) override
	{
		if (_skillChangeBuffValue == 18 || _inSusanoo)
		{
			cleanupSusanooState();
			if (_state != State::DEAD)
			{
				setSkillEffect("smk2");
				setSkillEffect("pscreen");
				setSound("Audio/Effect/break_sound.ogg");
				CharacterBase::resumeAction(dt);
				if (_state != State::DEAD)
				{
					_state = State::WALK;
					idle();
				}
				return;
			}
		}
		CharacterBase::resumeAction(dt);
	}

protected:
	bool aiEngageHero() override
	{
		Vec2 sp = getDistanceToTarget();
		if (!isFreeState())
			return false;

		if (aiShouldBackOff() && !_isHealing && !_isControlled)
		{
			if (abs(sp.x) < 160)
				stepBack2();
			else
				idle();
			return true;
		}

		if (tryFollowUpTarget(_mainTarget))
			return true;

		if (_skillChangeBuffValue == 18 && _inSusanoo)
		{
			int reach = MAX(48, _nAttackRangeX);
			if (abs(sp.x) <= reach && abs(sp.y) <= MAX(32, _nAttackRangeY))
			{
				changeSide(sp);
				attack(NAttack);
			}
			else
			{
				walk(sp.getNormalized());
			}
			return true;
		}

		return GenericShinobi::aiEngageHero();
	}

private:
	void cleanupSusanooState()
	{
		if (!_inSusanoo)
		{
			if (_skillChangeBuffValue == 18)
				_skillChangeBuffValue = 0;
			return;
		}
		if (idleArray)
			setIdleAction(createAnimation(idleArray, 5, true, false));
		if (walkArray)
			setWalkAction(createAnimation(walkArray, 10, true, false));
		if (nattackArray)
			setNAttackAction(createAnimation(nattackArray, 10, false, true));

		_isOnlySkillLocked = false;
		unlockAllSkillButtons();

		if (hasTempAttackValue1())
		{
			int gained = MAX(0, (int)getNAttackValue() - _susanooAttack);
			setNAttackValue(getTempAttackValue1() + gained);
			setTempAttackValue1(0);
		}
		resetDefenseValue(5000);
		_isArmored = false;
		_nAttackRangeX = _baseNAttackRangeX;
		_nAttackRangeY = _baseNAttackRangeY;
		removeBuffEffect("sBuff");
		removeActiveBuff("cBuff");
		if (_hpBar)
		{
			_hpBar->setVisible(true);
			updateHpBar();
			updateHpBarPosition(0);
		}
		_skillChangeBuffValue = 0;
		_inSusanoo = false;
	}

	int _susanooAttack = 0;
	int _baseNAttackRangeX = 0;
	int _baseNAttackRangeY = 16;
	bool _inSusanoo = false;
};
