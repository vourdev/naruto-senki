#pragma once
#include "Hero.hpp"

class Guy : public Hero
{
public:
	~Guy() override
	{
		CC_SAFE_RELEASE(_eightGatesDeadArray);
		CC_SAFE_RELEASE(_eightGatesSkill1Array);
		CC_SAFE_RELEASE(_eightGatesSkill2Array);
		CC_SAFE_RELEASE(_eightGatesSkill3Array);
		CC_SAFE_RELEASE(_eightGatesSkill4Array);
	}

	void setID(const string &name, Role role, Group group) override
	{
		Hero::setID(name, role, group);
		_isEightGates = false;

		CC_SAFE_RELEASE(_eightGatesDeadArray);
		CC_SAFE_RELEASE(_eightGatesSkill1Array);
		CC_SAFE_RELEASE(_eightGatesSkill2Array);
		CC_SAFE_RELEASE(_eightGatesSkill3Array);
		CC_SAFE_RELEASE(_eightGatesSkill4Array);
		_eightGatesDeadArray = nullptr;
		_eightGatesSkill1Array = nullptr;
		_eightGatesSkill2Array = nullptr;
		_eightGatesSkill3Array = nullptr;
		_eightGatesSkill4Array = nullptr;

		string fpath = FileUtils::sharedFileUtils()->fullPathForFilename(format("Unit/Ninja/{}/{}.xml", name, name).c_str());
		CCArray *animationArray = CCArray::create();
		if (KTools::readXMLToArray(fpath, animationArray))
		{
			int dummyCP = 0;
			if (animationArray->count() > 13)
			{
				auto act6 = (CCArray *)(animationArray->objectAtIndex(13));
				_eightGatesDeadArray = (CCArray *)(act6->objectAtIndex(1));
				_eightGatesDeadArray->retain();
			}
			if (animationArray->count() > 14)
			{
				auto act7 = (CCArray *)(animationArray->objectAtIndex(14));
				auto data7 = (CCArray *)(act7->objectAtIndex(0));
				readData(data7, _egType1, _egVal1, _egRangeX1, _egRangeY1, _egCD1, dummyCP);
				_eightGatesSkill1Array = (CCArray *)(act7->objectAtIndex(1));
				_eightGatesSkill1Array->retain();
			}
			if (animationArray->count() > 15)
			{
				auto act8 = (CCArray *)(animationArray->objectAtIndex(15));
				auto data8 = (CCArray *)(act8->objectAtIndex(0));
				readData(data8, _egType2, _egVal2, _egRangeX2, _egRangeY2, _egCD2, dummyCP);
				_eightGatesSkill2Array = (CCArray *)(act8->objectAtIndex(1));
				_eightGatesSkill2Array->retain();
			}
			if (animationArray->count() > 16)
			{
				auto act9 = (CCArray *)(animationArray->objectAtIndex(16));
				auto data9 = (CCArray *)(act9->objectAtIndex(0));
				readData(data9, _egType3, _egVal3, _egRangeX3, _egRangeY3, _egCD3, dummyCP);
				_eightGatesSkill3Array = (CCArray *)(act9->objectAtIndex(1));
				_eightGatesSkill3Array->retain();
			}
			// skill14 (index 21): Sekizo (Evening Elephant), the 8 Gates ougi on the skill 4 button
			if (animationArray->count() > 21)
			{
				auto act14 = (CCArray *)(animationArray->objectAtIndex(21));
				auto data14 = (CCArray *)(act14->objectAtIndex(0));
				uint32_t cd4 = 0;
				readData(data14, _egType4, _egVal4, _egRangeX4, _egRangeY4, cd4, dummyCP);
				_eightGatesSkill4Array = (CCArray *)(act14->objectAtIndex(1));
				_eightGatesSkill4Array->retain();
			}
		}

		setAIHandler(Guy::perform);
	}

	void dead() override
	{
		if (_isEightGates)
		{
			unschedule(schedule_selector(CharacterBase::resumeAction));
			restoreNormalFromEightGates(false, true);
			_skillChangeBuffValue = 0;
		}
		CharacterBase::dead();
	}

	void reborn(float dt) override
	{
		setDeadAction(createAnimation(deadArray, 10, false, false));
		Hero::reborn(dt);
	}

	void attack(ABType type) override
	{
		// 8 Gates: skill 4 becomes Sekizo, skill 5 stays locked
		if (_isEightGates && (type == OUGIS2 || (type == OUGIS1 && !hasSekizo())))
		{
			return;
		}
		Hero::attack(type);
	}

	void changeAction() override
	{
		if (_skillChangeBuffValue == 17 && !_isEightGates)
		{
			_isEightGates = true;

			_baseSkillVal1 = getSAttackValue1();
			_baseSkillVal2 = getSAttackValue2();
			_baseSkillVal3 = getSAttackValue3();
			_baseSkillType1 = _sAttackType1;
			_baseSkillType2 = _sAttackType2;
			_baseSkillType3 = _sAttackType3;
			_baseRangeX1 = _sAttackRangeX1;
			_baseRangeY1 = _sAttackRangeY1;
			_baseRangeX2 = _sAttackRangeX2;
			_baseRangeY2 = _sAttackRangeY2;
			_baseRangeX3 = _sAttackRangeX3;
			_baseRangeY3 = _sAttackRangeY3;
			_baseCD1 = _sAttackCD1;
			_baseCD2 = _sAttackCD2;
			_baseCD3 = _sAttackCD3;
			_baseCDGeared = isGearCD;
			_baseSkillVal4 = getSAttackValue4();
			_baseSkillType4 = _sAttackType4;
			_baseRangeX4 = _sAttackRangeX4;
			_baseRangeY4 = _sAttackRangeY4;

			if (hasSekizo())
			{
				setSkill4Action(createAnimation(_eightGatesSkill4Array, 10, false, true));
				setSAttackValue4(_egVal4);
				_sAttackType4 = _egType4;
				_sAttackRangeX4 = _egRangeX4;
				_sAttackRangeY4 = _egRangeY4;
			}

			if (skillSPC1Array && skillSPC1Array->count() > 0)
				setIdleAction(createAnimation(skillSPC1Array, 5, true, false));
			if (skillSPC2Array && skillSPC2Array->count() > 0)
				setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
			if (skillSPC3Array && skillSPC3Array->count() > 0)
				setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));
			if (_eightGatesDeadArray && _eightGatesDeadArray->count() > 0)
				setDeadAction(createAnimation(_eightGatesDeadArray, 10, false, false));

			if (_eightGatesSkill1Array && _eightGatesSkill1Array->count() > 0)
			{
				setSkill1Action(createAnimation(_eightGatesSkill1Array, 10, false, true));
				setSAttackValue1(_egVal1);
				_sAttackType1 = _egType1;
				_sAttackRangeX1 = _egRangeX1;
				_sAttackRangeY1 = _egRangeY1;
				_sAttackCD1 = isGearCD ? gearReducedCD(_egCD1) : _egCD1;
			}
			if (_eightGatesSkill2Array && _eightGatesSkill2Array->count() > 0)
			{
				setSkill2Action(createAnimation(_eightGatesSkill2Array, 10, false, true));
				setSAttackValue2(_egVal2);
				_sAttackType2 = _egType2;
				_sAttackRangeX2 = _egRangeX2;
				_sAttackRangeY2 = _egRangeY2;
				_sAttackCD2 = isGearCD ? gearReducedCD(_egCD2) : _egCD2;
			}
			if (_eightGatesSkill3Array && _eightGatesSkill3Array->count() > 0)
			{
				setSkill3Action(createAnimation(_eightGatesSkill3Array, 10, false, true));
				setSAttackValue3(_egVal3);
				_sAttackType3 = _egType3;
				_sAttackRangeX3 = _egRangeX3;
				_sAttackRangeY3 = _egRangeY3;
				_sAttackCD3 = isGearCD ? gearReducedCD(_egCD3) : _egCD3;
			}
			else if (skillSPC4Array && skillSPC4Array->count() > 0)
			{
				setSkill3Action(createAnimation(skillSPC4Array, 10, false, true));
			}

			setWalkSpeed(320);
			_originSpeed = 320;
			_defense += 3000;
			_isArmored = true;
			lockEightGatesOugis();

			if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
			{
				auto hud = getGameLayer()->getHudLayer();
				hud->setGearAvatar("MG_avatar.png");
				hud->setSkillIcon(1, "MG_skill1_1.png");
				hud->setSkillIcon(2, "MG_skill2_1.png");
				hud->setSkillIcon(3, "MG_skill3_1.png");
				hud->setSkillIcon(4, hasSekizo() ? "MG_skill4_1.png" : "MG_skill4.png");
				hud->setSkillIcon(5, "MG_skill5.png");
				hud->updateSpecialSkillButtons();
				lockEightGatesOugis();
				if (hud->skill1Button) hud->skill1Button->reset();
				if (hud->skill2Button) hud->skill2Button->reset();
				if (hud->skill3Button) hud->skill3Button->reset();
			}
		}
	}

	void resumeAction(float dt) override
	{
		if (_isEightGates)
		{
			restoreNormalFromEightGates(true);
		}
		CharacterBase::resumeAction(dt);
	}

	void setActionResume() override
	{
		if (_isEightGates)
		{
			unschedule(schedule_selector(CharacterBase::resumeAction));
			restoreNormalFromEightGates(false);
			_skillChangeBuffValue = 0;
		}
	}

	void perform() override
	{
		_mainTarget = nullptr;
		findHeroHalf();

		tryUseGear6();
		tryBuyGear(GearType::Gear06, GearType::Gear07, GearType::Gear02);

		if (needBackToTowerToRestoreHP() ||
			needBackToDefendTower())
			return;

		if (_mainTarget && _mainTarget->isNotFlog())
		{
			Vec2 moveDirection;
			Vec2 sp = getDistanceToTarget();

			if (isFreeState() && abs(sp.x) < 128)
			{
				if (_isCanOugis2 && !_isControlled && getGameLayer()->_isOugis2Game && !_isEightGates)
				{
					changeSide(sp);
					attack(OUGIS2);
					return;
				}
				else if (enemyCombatPoint > friendCombatPoint && abs(enemyCombatPoint - friendCombatPoint) > 3000 && !_isHealing && !_isArmored && !_isControlled)
				{
					if (abs(sp.x) < 160)
						stepBack2();
					else
						idle();
					return;
				}
				else if (abs(sp.x) > 48 || abs(sp.y) > 32)
				{
					moveDirection = sp.getNormalized();
					walk(moveDirection);
					return;
				}

				if (_isCanOugis1 && !_isControlled &&
					(_isEightGates ? hasSekizo() : (_mainTarget->getDEF() < 5000 && !_mainTarget->_isArmored)))
				{
					changeSide(sp);
					attack(OUGIS1);
				}
				else if (_isCanSkill3)
				{
					changeSide(sp);
					attack(SKILL3);
				}
				else if (_isCanSkill2)
				{
					changeSide(sp);
					attack(SKILL2);
				}
				else if (_isCanSkill1)
				{
					changeSide(sp);
					attack(SKILL1);
				}
				else
				{
					changeSide(sp);
					attack(NAttack);
				}
				return;
			}
		}

		_mainTarget = nullptr;
		if (notFindFlogHalf())
			findTowerHalf();

		if (_mainTarget)
		{
			Vec2 moveDirection;
			Vec2 sp = getDistanceToTarget();

			if (abs(sp.x) > 32 || abs(sp.y) > 32)
			{
				moveDirection = sp.getNormalized();
				walk(moveDirection);
				return;
			}

			if (isFreeState())
			{
				if (_isCanSkill2 && _mainTarget->isFlog())
				{
					changeSide(sp);
					attack(SKILL2);
				}
				else if (_isCanSkill1 && _mainTarget->isFlog())
				{
					changeSide(sp);
					attack(SKILL1);
				}
				else
				{
					changeSide(sp);
					attack(NAttack);
				}
			}
			return;
		}

		checkHealingState();
	}

private:
	bool hasSekizo() const { return _eightGatesSkill4Array && _eightGatesSkill4Array->count() > 0; }

	void lockEightGatesOugis()
	{
		if (hasSekizo())
		{
			lockSkill5Button();
			unlockSkill4Button();
		}
		else
			lockOugisButtons();
	}

	void restoreNormalFromEightGates(bool goIdle, bool preserveDeadAction = false)
	{
		_isEightGates = false;

		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
		if (!preserveDeadAction)
			setDeadAction(createAnimation(deadArray, 10, false, false));
		setSkill1Action(createAnimation(skill1Array, 10, false, true));
		setSkill2Action(createAnimation(skill2Array, 10, false, true));
		setSkill3Action(createAnimation(skill3Array, 10, false, true));
		if (hasSekizo() && skill4Array)
		{
			setSkill4Action(createAnimation(skill4Array, 10, false, true));
			setSAttackValue4(_baseSkillVal4);
			_sAttackType4 = _baseSkillType4;
			_sAttackRangeX4 = _baseRangeX4;
			_sAttackRangeY4 = _baseRangeY4;
		}

		setSAttackValue1(_baseSkillVal1);
		setSAttackValue2(_baseSkillVal2);
		setSAttackValue3(_baseSkillVal3);
		_sAttackType1 = _baseSkillType1;
		_sAttackType2 = _baseSkillType2;
		_sAttackType3 = _baseSkillType3;
		_sAttackRangeX1 = _baseRangeX1;
		_sAttackRangeY1 = _baseRangeY1;
		_sAttackRangeX2 = _baseRangeX2;
		_sAttackRangeY2 = _baseRangeY2;
		_sAttackRangeX3 = _baseRangeX3;
		_sAttackRangeY3 = _baseRangeY3;
		_sAttackCD1 = _baseCD1;
		_sAttackCD2 = _baseCD2;
		_sAttackCD3 = _baseCD3;
		// Gear05 bought during 8 Gates only reduced the 8 Gates cooldowns: apply it to the kit too.
		if (isGearCD && !_baseCDGeared)
		{
			_sAttackCD1 = gearReducedCD(_sAttackCD1);
			_sAttackCD2 = gearReducedCD(_sAttackCD2);
			_sAttackCD3 = gearReducedCD(_sAttackCD3);
			_baseCD1 = _sAttackCD1;
			_baseCD2 = _sAttackCD2;
			_baseCD3 = _sAttackCD3;
			_baseCDGeared = true;
		}

		setWalkSpeed(224);
		_originSpeed = 224;
		resetDefenseValue(3000);
		_isArmored = false;
		unlockOugisButtons();

		if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
		{
			auto hud = getGameLayer()->getHudLayer();
			hud->setGearAvatar("Guy_avatar.png");
			hud->setSkillIcon(1, "Guy_skill1.png");
			hud->setSkillIcon(2, "Guy_skill2.png");
			hud->setSkillIcon(3, "Guy_skill3.png");
			hud->setSkillIcon(4, "Guy_skill4.png");
			hud->setSkillIcon(5, "Guy_skill5.png");
			hud->updateSpecialSkillButtons();
		}

		if (goIdle && _state != State::DEAD)
		{
			_state = State::WALK;
			idle();
		}
	}

	bool _isEightGates = false;
	CCArray *_eightGatesDeadArray = nullptr;
	CCArray *_eightGatesSkill1Array = nullptr;
	CCArray *_eightGatesSkill2Array = nullptr;
	CCArray *_eightGatesSkill3Array = nullptr;
	CCArray *_eightGatesSkill4Array = nullptr;

	string _egType1, _egType2, _egType3, _egType4;
	uint32_t _egVal4 = 450;
	int _egRangeX4 = 32, _egRangeY4 = 40;
	uint32_t _baseSkillVal4 = 0;
	string _baseSkillType4;
	int _baseRangeX4 = 0, _baseRangeY4 = 0;
	uint32_t _egVal1 = 0, _egVal2 = 0, _egVal3 = 920, _egCD1 = 8, _egCD2 = 12, _egCD3 = 15;
	int _egRangeX1 = 16, _egRangeY1 = 32, _egRangeX2 = 20, _egRangeY2 = 30, _egRangeX3 = 30, _egRangeY3 = 38;

	uint32_t _baseSkillVal1 = 0, _baseSkillVal2 = 0, _baseSkillVal3 = 0;
	string _baseSkillType1, _baseSkillType2, _baseSkillType3;
	int _baseRangeX1 = 0, _baseRangeY1 = 0, _baseRangeX2 = 0, _baseRangeY2 = 0, _baseRangeX3 = 0, _baseRangeY3 = 0;
	uint32_t _baseCD1 = 0, _baseCD2 = 0, _baseCD3 = 0;
	bool _baseCDGeared = false;
};
