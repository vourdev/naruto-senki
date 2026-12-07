#pragma once
#include "GenericShinobi.hpp"

/**
 * Mitsuki (base) -> MitsukiTBV (Two Blue Vortex, final form via setTransform=40 at end of skill05).
 * Base Mitsuki uses standard 13-action GenericShinobi gameplay; MitsukiTBV skill05 (cBuff 17, 12s)
 * activates Full Sage Mode Transform reading positional actions 17/18/19 (skillSPC1..3Array)
 * with +5000 DEF, super armor, locked skills/ougis, and full cleanup on resume/death/reset.
 */
class Mitsuki : public GenericShinobi
{
public:
	void setID(const string &name, Role role, Group group) override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		cleanupSageState();
		GenericShinobi::setID(name, role, group);
	}

	void dead() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		cleanupSageState();
		GenericShinobi::dead();
	}

	bool aiCanCast(int skill) override
	{
		if (_inSageMode)
			return false;
		return GenericShinobi::aiCanCast(skill);
	}

	void attack(ABType type) override
	{
		if (_inSageMode)
		{
			if (type != NAttack)
				return;
			if (getName() == HeroEnum::MitsukiTBV &&
				_skillChangeBuffValue == 17 && !_spcAttackType3.empty())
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
		if (getName() == HeroEnum::MitsukiTBV && _skillChangeBuffValue == 17 && !_inSageMode)
		{
			_inSageMode = true;
			if (skillSPC1Array)
				setIdleAction(createAnimation(skillSPC1Array, 5, true, false));
			if (skillSPC2Array)
				setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
			if (skillSPC3Array)
				setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));

			setTempAttackValue1(getNAttackValue());
			_sageAttack = getSpcAttackValue3() ? getSpcAttackValue3() : getNAttackValue();
			setNAttackValue(_sageAttack);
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
		if (getName() == HeroEnum::MitsukiTBV || _inSageMode)
		{
			unschedule(schedule_selector(CharacterBase::resumeAction));
			cleanupSageState();
		}
	}

	void resumeAction(float dt) override
	{
		if (getName() == HeroEnum::MitsukiTBV || _inSageMode)
		{
			cleanupSageState();
			if (_state != State::DEAD)
			{
				setSkillEffect("smk2");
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
		if (getName() == HeroEnum::MitsukiTBV && _skillChangeBuffValue == 17 && _inSageMode)
		{
			if (!isFreeState())
				return false;
			Vec2 sp = getDistanceToTarget();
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
	void cleanupSageState()
	{
		if (!_inSageMode)
		{
			if (_skillChangeBuffValue == 17)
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
			int gained = MAX(0, (int)getNAttackValue() - _sageAttack);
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
		_inSageMode = false;
	}

	int _sageAttack = 0;
	int _baseNAttackRangeX = 0;
	int _baseNAttackRangeY = 16;
	bool _inSageMode = false;
};
