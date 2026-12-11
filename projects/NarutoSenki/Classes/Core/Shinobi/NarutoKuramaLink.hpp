#pragma once
#include "GenericShinobi.hpp"
#include "Utils/FormSheets.hpp"

/**
 * NarutoKuramaLink — own class (player and COM). AI: data-driven GenericShinobi profile built
 * from the current form's XML across the 3-form chain:
 *   NarutoKuramaLink -> FinalNaruto -> NarutoRikudou
 *
 * FinalNaruto skill03 (cBuff 17, ported design): Naruto turns into the floating Truth-Seeking
 * Ball for attackRangeY seconds. Idle / Walk / basic attack become skill10 / skill11 / skill12
 * (skillSPC1-3). The basic attack launches the ball (Mon FinalNarutoGudodamaYa, Gudodama
 * behaviour) at the nearest enemy and ends the stance; when the time runs out the ball is
 * launched automatically if an enemy is in range, otherwise the stance just ends.
 *
 * NarutoRikudou skill03 (cBuff 17, "Naruto Rikudou" pack): staff slam + clone, then for
 * attackRangeY seconds skill01/skill02 become the pack's skill10 (Gudodama throw + wind slash)
 * and skill11 (chakra arm + Gudodama shuriken bomb), i.e. skillSPC1/skillSPC2. Their data
 * (value/type/range) swaps with the animation and everything is restored when the buff ends,
 * on death and on setID (transform).
 */
class NarutoKuramaLink : public GenericShinobi
{
public:
	~NarutoKuramaLink() override
	{
		CC_SAFE_RELEASE_NULL(_rikudouHoldAction);
	}

	void setID(const string &name, Role role, Group group) override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		_inKuramaMode = false;
		_kuramaAttack = 0;
		_nAttackHoldTime = 0.0f;
		_inRikudouHold = false;
		_triggeredRikudouHold = false;
		CC_SAFE_RELEASE_NULL(_rikudouHoldAction);
		_rikudouBuffed = false; // setID reloads skill1/skill2 actions and data from the new form's XML
		GenericShinobi::setID(name, role, group);
		// setID just loaded the form's XML nAttack; transforms restore the carried value afterwards.
		if (name == HeroEnum::NarutoKuramaLink || _chainBaseNAttack == 0)
			_chainBaseNAttack = getNAttackValue();
	}

	void dead() override
	{
		if (_inKuramaMode)
		{
			unschedule(schedule_selector(CharacterBase::resumeAction));
			cleanupKuramaMode();
		}
		if (_rikudouBuffed)
		{
			unschedule(schedule_selector(CharacterBase::resumeAction));
			endRikudouStance();
		}
		_nAttackHoldTime = 0.0f;
		_inRikudouHold = false;
		_triggeredRikudouHold = false;
		GenericShinobi::dead();
	}

	float getAttackExtentHalfWidth() override
	{
		if (getName() == HeroEnum::NarutoRikudou && _state == State::O2ATTACK)
			return 145.0f;
		// KuramaAtk sprites (481px) devote most of their width to the rear tail; claw strikes land around +175px ahead.
		if (_inKuramaMode && _state == State::NATTACK)
			return 175.0f;
		return GenericShinobi::getAttackExtentHalfWidth();
	}

	bool aiCanCast(int skill) override
	{
		if (_inKuramaMode)
			return false;
		if (skill == 3 && _rikudouBuffed)
			return false; // recasting would only restart the stance
		return GenericShinobi::aiCanCast(skill);
	}

	float aiMeleeRange() override
	{
		if (_inKuramaMode)
			return 140.0f;
		return GenericShinobi::aiMeleeRange();
	}

	bool canCancelNAttackOnRelease() const override
	{
		return !_inRikudouHold;
	}

	void update(float dt) override
	{
		GenericShinobi::update(dt);
		// the hold slash returns to idle on its own: clear the flag then, or a second hold slash
		// never fires and releasing the button stops cancelling normal attacks
		if (_inRikudouHold && _state != State::NATTACK)
			_inRikudouHold = false;
		if (getName() != HeroEnum::FinalNaruto || inGudodamaStance() || !isHumanPlayer() || _isAI)
			return;
		if (_isAttackButtonRelease)
		{
			_nAttackHoldTime = 0.0f;
			_triggeredRikudouHold = false;
			return;
		}
		if (_state == State::NATTACK && !_inRikudouHold)
		{
			_nAttackHoldTime += dt;
			if (_nAttackHoldTime >= 0.35f && !_triggeredRikudouHold && skill6Array && !_isOnlySkillLocked)
			{
				launchRikudouHoldSlash();
			}
		}
	}

	void attack(ABType type) override
	{
		if (type != NAttack)
			_inRikudouHold = false;
		if (_inKuramaMode && type != NAttack)
			return;
		if (type == NAttack && inGudodamaStance() && skillSPC3Array)
		{
			if (isPlayer() && !getGameLayer()->getSkillFinish() && !_isOnlySkillLocked)
				return;
			if (_state != State::IDLE && _state != State::WALK)
				return;
			launchGudodama();
			return;
		}
		GenericShinobi::attack(type);
	}

	void changeAction() override
	{
		if (getName() == HeroEnum::NarutoKuramaLink && _skillChangeBuffValue == 17)
		{
			if (!_inKuramaMode)
			{
				_inKuramaMode = true;
				formsheets::prefetch(HeroEnum::FinalNaruto);
				if (skillSPC1Array)
					setIdleAction(createAnimation(skillSPC1Array, 8, true, false));
				if (skillSPC2Array)
					setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
				if (skillSPC3Array)
					setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));

				setWalkSpeed(256);
				_originSpeed = 256;

				setTempAttackValue1(getNAttackValue());
				const uint32_t baseKuramaAtk = getSpcAttackValue3() ? getSpcAttackValue3() : 160;
				const uint32_t bonus = getTempAttackValue1() > _chainBaseNAttack
					? getTempAttackValue1() - _chainBaseNAttack
					: 0;
				_kuramaAttack = baseKuramaAtk + bonus;
				setNAttackValue(_kuramaAttack);

				_nAttackRangeX = _spcAttackRangeX3;
				_nAttackRangeY = _spcAttackRangeY3 ? _spcAttackRangeY3 : 56;
				_defense += 3000;
				_isArmored = true;
				_isOnlySkillLocked = true;
				lockAllSkillButtons();
				setBuffEffect("tBuff");
			}
			return;
		}
		if (getName() == HeroEnum::NarutoRikudou && _skillChangeBuffValue == 17)
		{
			beginRikudouStance();
			return;
		}
		if (inGudodamaStance())
		{
			_gudodamaArmed = true;
			if (skillSPC1Array)
				setIdleAction(createAnimation(skillSPC1Array, 10, true, false));
			if (skillSPC2Array)
				setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
			if (skillSPC3Array)
				setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));
			return;
		}
		GenericShinobi::changeAction();
	}

	// skill12 ends with setActionResume: the ball has been thrown
	void setActionResume() override
	{
		if (_rikudouBuffed)
		{
			unschedule(schedule_selector(CharacterBase::resumeAction));
			endRikudouStance();
			return;
		}
		if (getName() == HeroEnum::FinalNaruto)
		{
			unschedule(schedule_selector(CharacterBase::resumeAction));
			endGudodamaStance();
			return;
		}
		GenericShinobi::setActionResume();
	}

	// stance time is up: throw the ball at the nearest enemy, if any
	void resumeAction(float dt) override
	{
		if (getName() == HeroEnum::NarutoKuramaLink && (_skillChangeBuffValue == 17 || _inKuramaMode))
		{
			cleanupKuramaMode();
			CharacterBase::resumeAction(dt);
			if (_state != State::DEAD)
			{
				setSkillEffect("smk2");
				setSound("Audio/NarutoKuramaLink/KURAMA.ogg");
				setTransform();
				if (_state != State::DEAD)
				{
					stopAllActions();
					_state = State::WALK;
					idle();
				}
			}
			return;
		}
		if (_inRikudouHold)
		{
			_inRikudouHold = false;
			_nAttackHoldTime = 0.0f;
			_triggeredRikudouHold = false;
		}
		if (_rikudouBuffed)
		{
			endRikudouStance();
			CharacterBase::resumeAction(dt);
			return;
		}
		if (inGudodamaStance() && _gudodamaArmed && _state != State::DEAD)
		{
			if (!(notFindHero(0) && notFindFlog(0) && notFindTower(0)) && _mainTarget && skillSPC3Array &&
				(_state == State::IDLE || _state == State::WALK))
			{
				changeSide(_mainTarget->getPosition() - getPosition());
				launchGudodama(); // skill12's setActionResume ends the stance
				return;
			}
		}
		if (getName() == HeroEnum::FinalNaruto && _skillChangeBuffValue == 17)
		{
			endGudodamaStance();
			return;
		}
		GenericShinobi::resumeAction(dt);
	}

private:
	// skill01/skill02 -> skillSPC1/skillSPC2 (pack skill10/skill11), data included
	void beginRikudouStance()
	{
		if (_rikudouBuffed)
			return;
		_rikudouBuffed = true;
		if (skillSPC1Array)
		{
			_baseS1 = {getSAttackValue1(), _sAttackType1, _sAttackRangeX1, _sAttackRangeY1};
			setSkill1Action(createAnimation(skillSPC1Array, 10, false, true));
			setSAttackValue1(getSpcAttackValue1());
			_sAttackType1 = _spcAttackType1;
			_sAttackRangeX1 = _spcAttackRangeX1;
			_sAttackRangeY1 = _spcAttackRangeY1;
		}
		if (skillSPC2Array)
		{
			_baseS2 = {getSAttackValue2(), _sAttackType2, _sAttackRangeX2, _sAttackRangeY2};
			setSkill2Action(createAnimation(skillSPC2Array, 10, false, true));
			setSAttackValue2(getSpcAttackValue2());
			_sAttackType2 = _spcAttackType2;
			_sAttackRangeX2 = _spcAttackRangeX2;
			_sAttackRangeY2 = _spcAttackRangeY2;
		}
		setRikudouSkillIcons(true);
	}

	// HUD icons of the buffed skill01/skill02 (UI/NarutoRikudou_skill1_1.png / _skill2_1.png)
	void setRikudouSkillIcons(bool buffed)
	{
		if (!isPlayer() || !getGameLayer() || !getGameLayer()->getHudLayer())
			return;
		auto *hud = getGameLayer()->getHudLayer();
		hud->setSkillIcon(1, buffed ? "NarutoRikudou_skill1_1.png" : "NarutoRikudou_skill1.png");
		hud->setSkillIcon(2, buffed ? "NarutoRikudou_skill2_1.png" : "NarutoRikudou_skill2.png");
	}

	void endRikudouStance()
	{
		_skillChangeBuffValue = 0;
		if (!_rikudouBuffed)
			return;
		_rikudouBuffed = false;
		setSkill1Action(createAnimation(skill1Array, 10, false, true));
		setSkill2Action(createAnimation(skill2Array, 10, false, true));
		if (!_baseS1.type.empty())
		{
			setSAttackValue1(_baseS1.value);
			_sAttackType1 = _baseS1.type;
			_sAttackRangeX1 = _baseS1.rangeX;
			_sAttackRangeY1 = _baseS1.rangeY;
		}
		if (!_baseS2.type.empty())
		{
			setSAttackValue2(_baseS2.value);
			_sAttackType2 = _baseS2.type;
			_sAttackRangeX2 = _baseS2.rangeX;
			_sAttackRangeY2 = _baseS2.rangeY;
		}
		_baseS1 = {};
		_baseS2 = {};
		removeActiveBuff("cBuff");
		setRikudouSkillIcons(false);
	}

	bool inGudodamaStance() { return getName() == HeroEnum::FinalNaruto && _skillChangeBuffValue == 17; }

	void launchGudodama()
	{
		_gudodamaArmed = false;
		_attackValue = getSpcAttackValue3();
		_attackType = _spcAttackType3;
		_attackRangeX = _spcAttackRangeX3;
		_attackRangeY = _spcAttackRangeY3;
		nAttack();
	}

	void endGudodamaStance()
	{
		_gudodamaArmed = false;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
		CharacterBase::resumeAction(0);
		if (_state == State::IDLE)
		{
			_state = State::WALK; // idle() only restarts the animation when leaving another state
			idle();
		}
	}

	void launchRikudouHoldSlash()
	{
		if (!skill6Array)
			return;
		if (!_rikudouHoldAction)
		{
			_rikudouHoldAction = createAnimation(skill6Array, 10, false, true);
			if (_rikudouHoldAction)
				_rikudouHoldAction->retain();
		}
		if (!_rikudouHoldAction)
			return;
		_inRikudouHold = true;
		_triggeredRikudouHold = true;
		_nAttackHoldTime = 0.0f;
		if (isPlayer() && getGameLayer())
			getGameLayer()->setSkillFinish(false);
		stopAllActions();
		_state = State::NATTACK;
		_attackValue = holdSlashValue();
		_attackType = _sAttackType6;
		_attackRangeX = _sAttackRangeX6;
		_attackRangeY = _sAttackRangeY6;
		runAction(_rikudouHoldAction);
	}

	// The hold slash gets the same flat bonuses as a basic hit (level, Gear04/Gear10, mode buffs):
	// everything the basic attack gained over the chain's base nAttack from the XML.
	uint32_t holdSlashValue()
	{
		const uint32_t nAttack = getNAttackValue();
		const uint32_t bonus = nAttack > _chainBaseNAttack ? nAttack - _chainBaseNAttack : 0;
		return _sAttackValue6 + bonus;
	}

	void cleanupKuramaMode()
	{
		_inKuramaMode = false;
		_skillChangeBuffValue = 0;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));

		_isOnlySkillLocked = false;
		unlockAllSkillButtons();
		setWalkSpeed(224);
		_originSpeed = 224;

		if (hasTempAttackValue1())
		{
			int gained = MAX(0, (int)getNAttackValue() - (int)_kuramaAttack);
			setNAttackValue(getTempAttackValue1() + gained);
			setTempAttackValue1(0);
		}
		_kuramaAttack = 0;
		resetDefenseValue(3000);
		_isArmored = false;
		_nAttackRangeX = 10;
		_nAttackRangeY = 16;
		removeBuffEffect("sBuff");
	}

	bool _inKuramaMode = false;
	uint32_t _kuramaAttack = 0;
	bool _gudodamaArmed = false;
	uint32_t _chainBaseNAttack = 0;
	FiniteTimeAction *_rikudouHoldAction = nullptr;
	float _nAttackHoldTime = 0.0f;
	bool _inRikudouHold = false;
	bool _triggeredRikudouHold = false;

	struct SkillData
	{
		uint32_t value = 0;
		string type;
		int rangeX = 0;
		int rangeY = 0;
	};
	bool _rikudouBuffed = false;
	SkillData _baseS1;
	SkillData _baseS2;
};
