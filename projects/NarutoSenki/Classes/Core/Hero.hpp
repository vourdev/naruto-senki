#pragma once
#include "Element.h"
#include "Utils/FormSheets.hpp"

extern bool isDummyAIDisabled();

typedef std::function<void()> AIHandler;

class Hero : public CharacterBase
{
	friend class CommandSystem;

private:
	Sprite *rebornSprite = nullptr;
	CCLabelBMFont *rebornLabel = nullptr;
	// Hero *proxy = nullptr;

public:
	Hero()
	{
	}

	~Hero()
	{
		CC_SAFE_RELEASE(idleArray);
		CC_SAFE_RELEASE(walkArray);
		CC_SAFE_RELEASE(deadArray);
		CC_SAFE_RELEASE(hurtArray);
		CC_SAFE_RELEASE(airHurtArray);
		CC_SAFE_RELEASE(floatArray);
		CC_SAFE_RELEASE(knockDownArray);
		CC_SAFE_RELEASE(nattackArray);
		CC_SAFE_RELEASE(skillSPC1Array);
		CC_SAFE_RELEASE(skillSPC2Array);
		CC_SAFE_RELEASE(skillSPC3Array);
		CC_SAFE_RELEASE(skillSPC4Array);
		CC_SAFE_RELEASE(skillSPC5Array);
		CC_SAFE_RELEASE(skill1Array);
		CC_SAFE_RELEASE(skill2Array);
		CC_SAFE_RELEASE(skill3Array);
		CC_SAFE_RELEASE(skill4Array);
		CC_SAFE_RELEASE(skill5Array);
		CC_SAFE_RELEASE(skill6Array);
		CC_SAFE_RELEASE(skill7Array);
	}

	bool init()
	{
		RETURN_FALSE_IF(!Sprite::init());

		setAnchorPoint(Vec2(0.5, 0));
		scheduleUpdate();

		return true;
	}

	virtual void setID(const string &name, Role role, Group group)
	{
		// a deferred transform form must be resident before its XML frames are resolved
		formsheets::ensure(name);
		clearActionData();
		setRole(role);
		setGroup(group);

		auto fileUtils = FileUtils::sharedFileUtils();
		string fpath = fileUtils->fullPathForFilename(format("Unit/Ninja/{}/{}.xml", name, name).c_str());
		if (!fileUtils->isFileExist(fpath))
		{
			fpath = fileUtils->fullPathForFilename(format("Unit/Kuchiyose/{}/{}.xml", name, name).c_str());
			if (!fileUtils->isFileExist(fpath))
			{
				fpath = fileUtils->fullPathForFilename(format("Unit/Kugutsu/{}/{}.xml", name, name).c_str());
				if (!fileUtils->isFileExist(fpath))
				{
					fpath = fileUtils->fullPathForFilename(format("Unit/Guardian/{}/{}.xml", name, name).c_str());
					if (!fileUtils->isFileExist(fpath))
					{
						Diagnostics::logUnitError(name.c_str(), "XML not found in Unit/{Ninja,Kuchiyose,Kugutsu,Guardian}");
						return;
					}
				}
			}
		}
		// Optional actions (skill06/07, SPC1-5) are only assigned when the new XML has them:
		// clear the previous form's ones so a transform never runs stale animations/data.
		for (auto slot : {&skill6Array, &skill7Array, &skillSPC1Array, &skillSPC2Array,
						  &skillSPC3Array, &skillSPC4Array, &skillSPC5Array})
			CC_SAFE_RELEASE_NULL(*slot);
		_sAttackType6.clear();
		_sAttackType7.clear();
		_spcAttackType1.clear();
		_spcAttackType2.clear();
		_spcAttackType3.clear();

		CCArray *animationArray = CCArray::create();
		if (!KTools::readXMLToArray(fpath, animationArray))
			Diagnostics::logUnitError(name.c_str(), "XML could not be parsed; unit will have no animations");
		normalizeActionArray(name, animationArray, kMinHeroActions);

		// init
		CCArray *tmpAction = (CCArray *)(animationArray->objectAtIndex(0));
		CCArray *tmpData = (CCArray *)(tmpAction->objectAtIndex(0));
		retainActionArray(idleArray, (CCArray *)(tmpAction->objectAtIndex(1)));

		string unitName;
		uint32_t maxHP = 0;
		int tmpWidth = 0;
		int tmpHeight = 0;
		uint32_t tmpSpeed = 0;
		int tmpCombatPoint = 0;

		readData(tmpData, unitName, maxHP, tmpWidth, tmpHeight, tmpSpeed, tmpCombatPoint);

		if (getName().empty()) // Set hp and chakra only on initial spawn, preserve across transforms
		{
			setMaxHPValue(maxHP, false);
			setHPValue(maxHP, false);
			setCKR(0);
			setCKR2(0);
			setKillNum(0);
		}
		setHeight(tmpHeight);
		setWalkSpeed(tmpSpeed);
		_originSpeed = tmpSpeed;

		// init WalkFrame
		tmpAction = (CCArray *)(animationArray->objectAtIndex(1));
		retainActionArray(walkArray, (CCArray *)(tmpAction->objectAtIndex(1)));

		// init HurtFrame
		tmpAction = (CCArray *)(animationArray->objectAtIndex(2));
		retainActionArray(hurtArray, (CCArray *)(tmpAction->objectAtIndex(1)));

		// init AirHurtFrame
		tmpAction = (CCArray *)(animationArray->objectAtIndex(3));
		retainActionArray(airHurtArray, (CCArray *)(tmpAction->objectAtIndex(1)));

		// init KnockDownFrame
		tmpAction = (CCArray *)(animationArray->objectAtIndex(4));
		retainActionArray(knockDownArray, (CCArray *)(tmpAction->objectAtIndex(1)));

		// init FloatFrame
		tmpAction = (CCArray *)(animationArray->objectAtIndex(5));
		retainActionArray(floatArray, (CCArray *)(tmpAction->objectAtIndex(1)));

		// init DeadFrame
		tmpAction = (CCArray *)(animationArray->objectAtIndex(6));
		retainActionArray(deadArray, (CCArray *)(tmpAction->objectAtIndex(1)));

		// init nAttack data & Frame Array
		tmpAction = (CCArray *)(animationArray->objectAtIndex(7));
		tmpData = (CCArray *)(tmpAction->objectAtIndex(0));

		uint32_t tmpValue = 0;
		uint32_t tmpCD = 0;
		readData(tmpData, _nAttackType, tmpValue, _nAttackRangeX, _nAttackRangeY, tmpCD, tmpCombatPoint);
		setNAttackValue(tmpValue);

		retainActionArray(nattackArray, (CCArray *)(tmpAction->objectAtIndex(1)));

		// init skill1 data & Frame Array
		tmpAction = (CCArray *)(animationArray->objectAtIndex(8));
		tmpData = (CCArray *)(tmpAction->objectAtIndex(0));

		readData(tmpData, _sAttackType1, tmpValue, _sAttackRangeX1, _sAttackRangeY1, _sAttackCD1, _sAttackCombatPoint1);
		setSAttackValue1(tmpValue);

		retainActionArray(skill1Array, (CCArray *)(tmpAction->objectAtIndex(1)));

		// init skill2 data & Frame Array
		tmpAction = (CCArray *)(animationArray->objectAtIndex(9));
		tmpData = (CCArray *)(tmpAction->objectAtIndex(0));
		readData(tmpData, _sAttackType2, tmpValue, _sAttackRangeX2, _sAttackRangeY2, _sAttackCD2, _sAttackCombatPoint2);
		setSAttackValue2(tmpValue);
		retainActionArray(skill2Array, (CCArray *)(tmpAction->objectAtIndex(1)));

		if (name == "Kakashi")
		{
		}
		else if (name == "MinatoHokage" || name == "HokageMinato")
		{
			_sAttack1isDouble = true;
		}
		else
		{
			_sAttack1isDouble = false;
		}

		// init skill3 data & Frame Array
		tmpAction = (CCArray *)(animationArray->objectAtIndex(10));
		tmpData = (CCArray *)(tmpAction->objectAtIndex(0));
		readData(tmpData, _sAttackType3, tmpValue, _sAttackRangeX3, _sAttackRangeY3, _sAttackCD3, _sAttackCombatPoint3);
		setSAttackValue3(tmpValue);
		retainActionArray(skill3Array, (CCArray *)(tmpAction->objectAtIndex(1)));

		// init skill4 data & Frame Array
		tmpAction = (CCArray *)(animationArray->objectAtIndex(11));
		tmpData = (CCArray *)(tmpAction->objectAtIndex(0));
		readData(tmpData, _sAttackType4, tmpValue, _sAttackRangeX4, _sAttackRangeY4, _sAttackCD4, _sAttackCombatPoint4);
		setSAttackValue4(tmpValue);
		retainActionArray(skill4Array, (CCArray *)(tmpAction->objectAtIndex(1)));

		// init skill5 data & Frame Array
		tmpAction = (CCArray *)(animationArray->objectAtIndex(12));
		tmpData = (CCArray *)(tmpAction->objectAtIndex(0));
		readData(tmpData, _sAttackType5, tmpValue, _sAttackRangeX5, _sAttackRangeY5, _sAttackCD5, _sAttackCombatPoint5);
		setSAttackValue5(tmpValue);
		retainActionArray(skill5Array, (CCArray *)(tmpAction->objectAtIndex(1)));

		// initial optional & special animations
		while (1)
		{
			CC_BREAK_IF(animationArray->count() <= 13);
			tmpAction = (CCArray *)(animationArray->objectAtIndex(13));
			if (tmpAction && tmpAction->count() >= 2)
			{
				tmpData = (CCArray *)(tmpAction->objectAtIndex(0));
				readData(tmpData, _sAttackType6, tmpValue, _sAttackRangeX6, _sAttackRangeY6, _sAttackCD6, tmpCombatPoint);
				if (!_sAttackType6.empty())
				{
					_sAttackValue6 = tmpValue;
					retainActionArray(skill6Array, (CCArray *)(tmpAction->objectAtIndex(1)));
				}
			}

			CC_BREAK_IF(animationArray->count() <= 14);
			tmpAction = (CCArray *)(animationArray->objectAtIndex(14));
			if (tmpAction && tmpAction->count() >= 2)
			{
				tmpData = (CCArray *)(tmpAction->objectAtIndex(0));
				readData(tmpData, _sAttackType7, tmpValue, _sAttackRangeX7, _sAttackRangeY7, _sAttackCD7, tmpCombatPoint);
				if (!_sAttackType7.empty())
				{
					_sAttackValue7 = tmpValue;
					retainActionArray(skill7Array, (CCArray *)(tmpAction->objectAtIndex(1)));
				}
			}

			CC_BREAK_IF(animationArray->count() <= 15);
			tmpAction = (CCArray *)(animationArray->objectAtIndex(15));
			retainActionArray(skillSPC5Array, (CCArray *)(tmpAction->objectAtIndex(1)));

			CC_BREAK_IF(animationArray->count() <= 16);
			tmpAction = (CCArray *)(animationArray->objectAtIndex(16));
			retainActionArray(skillSPC4Array, (CCArray *)(tmpAction->objectAtIndex(1)));

			CC_BREAK_IF(animationArray->count() <= 17);
			tmpAction = (CCArray *)(animationArray->objectAtIndex(17));
			tmpData = (CCArray *)(tmpAction->objectAtIndex(0));
			readData(tmpData, _spcAttackType1, tmpValue, _spcAttackRangeX1, _spcAttackRangeY1, _spcAttackCD1, tmpCombatPoint);
			if (!_spcAttackType1.empty())
			{
				retainActionArray(skillSPC1Array, (CCArray *)(tmpAction->objectAtIndex(1)));
				setSpcAttackValue1(tmpValue);
			}

			CC_BREAK_IF(animationArray->count() <= 18);
			tmpAction = (CCArray *)(animationArray->objectAtIndex(18));
			tmpData = (CCArray *)(tmpAction->objectAtIndex(0));
			readData(tmpData, _spcAttackType2, tmpValue, _spcAttackRangeX2, _spcAttackRangeY2, _spcAttackCD2, tmpCombatPoint);
			if (!_spcAttackType2.empty())
			{
				retainActionArray(skillSPC2Array, (CCArray *)(tmpAction->objectAtIndex(1)));
				setSpcAttackValue2(tmpValue);
			}

			CC_BREAK_IF(animationArray->count() <= 19);
			tmpAction = (CCArray *)(animationArray->objectAtIndex(19));
			tmpData = (CCArray *)(tmpAction->objectAtIndex(0));
			readData(tmpData, _spcAttackType3, tmpValue, _spcAttackRangeX3, _spcAttackRangeY3, _spcAttackCD3, tmpCombatPoint);
			if (!_spcAttackType3.empty())
			{
				retainActionArray(skillSPC3Array, (CCArray *)(tmpAction->objectAtIndex(1)));
				setSpcAttackValue3(tmpValue);
			}
			break;
		}

		_isArmored = false;
		if (name == HeroEnum::Kiba)
		{
			_isArmored = true;
		}

		// Heroes have 50 coins by default
		if (getLV() == 1 && getCoin() == 0) // TODO: Move to game layer
		{
			setCoin(50);
		}

		if (!getName().empty() && isPlayer())
		{
			auto oldCharName = getName();
			bool isUpdateUI = oldCharName != name;
			setName(name);

			if (isUpdateUI)
				getGameLayer()->updateHudSkillButtons();
		}
		else
		{
			setName(name);
		}

		initAction();
		CCNotificationCenter::sharedNotificationCenter()->addObserver(this, callfuncO_selector(CharacterBase::acceptAttack), "acceptAttack", nullptr);
	}

	void initAction()
	{
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setHurtAction(createAnimation(hurtArray, 10, false, false));

		setAirHurtAction(createAnimation(airHurtArray, 10, false, false));
		setKnockDownAction(createAnimation(knockDownArray, 10, false, true));
		setDeadAction(createAnimation(deadArray, 10, false, false));
		setFloatAction(createAnimation(floatArray, 10, false, false));

		setNAttackAction(createAnimation(nattackArray, 10, false, true));
		setSkill1Action(createAnimation(skill1Array, 10, false, true));
		setSkill2Action(createAnimation(skill2Array, 10, false, true));
		setSkill3Action(createAnimation(skill3Array, 10, false, true));
		setSkill4Action(createAnimation(skill4Array, 10, false, true));
		setSkill5Action(createAnimation(skill5Array, 10, false, true));
	}

	void setShadows()
	{
		if (!_shadow)
		{
			_shadow = Sprite::createWithSpriteFrameName("shadows");
			_shadow->setAnchorPoint(Vec2(0.5, 0.5));
			_shadow->setPosition(getPosition());
			getGameLayer()->shadowBatch->addChild(_shadow);
		}
	}

	void setHPbar()
	{
		if (getGameLayer()->playerGroup != getGroup())
		{
			_hpBar = HPBar::create("hp_bar_r.png");
		}
		else if (isCom() || isClone() || isKugutsu() || isSummon())
		{
			_hpBar = HPBar::create("hp_bar_b.png");
		}
		else if (isPlayer())
		{
			_hpBar = HPBar::create("hp_bar.png");
		}
		// the plate shows the level circle from level 1
		_hpBar->setBottomFrame(getSpriteFrame("hp_bottom{}.png", MAX(1, (int)_level)));
		_hpBar->setPositionY(getHeight());
		_hpBar->setDelegate(this);
		addChild(_hpBar);
		changeHPbar();
	}

	virtual void changeHPbar()
	{
		if (_exp >= 500 && _level == 1)
		{
			_level = 2;
			setCKR(getCKR() + 15000);
			_isCanOugis1 = true;
			if (isPlayer())
			{
				getGameLayer()->removeOugisMark(1);
				getGameLayer()->setCKRLose(false);
			}
			setMaxHPValue(getMaxHP() + 500);
			setNAttackValue(getNAttackValue() + 9);
			_rebornTime += 1;
		}
		else if (_exp >= 1000 && _level == 2)
		{
			_level = 3;
			setMaxHPValue(getMaxHP() + 1000);
			setNAttackValue(getNAttackValue() + 18);
			_rebornTime += 2;
		}
		else if (_exp >= 1500 && _level == 3)
		{
			_level = 4;
			setCKR2(getCKR2() + 25000);
			_isCanOugis2 = true;
			if (isPlayer())
			{
				getGameLayer()->removeOugisMark(2);
				getGameLayer()->setCKRLose(true);
			}
			setMaxHPValue(getMaxHP() + 2000);
			setNAttackValue(getNAttackValue() + 27);
			_rebornTime += 3;
		}
		else if (_exp >= 2000 && _level == 4)
		{
			_level = 5;
			setMaxHPValue(getMaxHP() + 2500);
			setNAttackValue(getNAttackValue() + 36);
			_rebornTime += 4;
		}
		else if (_exp >= 2500 && _level == 5)
		{
			_level = 6;
			setMaxHPValue(getMaxHP() + 3000);
			setNAttackValue(getNAttackValue() + 45);
			_rebornTime += 5;
		}

		if (_hpBar)
		{
			auto frame = getSpriteFrame("hp_bottom{}.png", _level);
			_hpBar->setBottomFrame(frame);
		}
	}

	virtual void reborn(float dt)
	{
		if (!enableReborn)
		{
			// TODO: Spectating Mode
			// if (isPlayer())
			// getGameLayer()->getHudLayer()->enableSpectatingMode();
			return;
		}

		CharacterBase::reborn(dt);
		// If the character has changed, then cleanup and return
		if (changeCharId > -1)
		{
			clearRebornIndicator();
			checkRefCount(0);
			return;
		}

		setPosition(getSpawnPoint());

		if (getPosition().equals(getSpawnPoint()))
		{
			_isHealing = false;
			_isRestoreScheduled = false;
			_aiHealState = AIHealState::Normal;
			unschedule(schedule_selector(CharacterBase::disableGear1));
			if (_isGear00SpeedUp)
			{
				_isGear00SpeedUp = false;
				setWalkSpeed(getWalkSpeed() > 96 ? getWalkSpeed() - 96 : _originSpeed);
			}
			CCNotificationCenter::sharedNotificationCenter()->addObserver(this, callfuncO_selector(CharacterBase::acceptAttack), "acceptAttack", nullptr);
			setOpacity(255);
			setHPValue(getMaxHP(), false);
			setHPbar();
			_state = State::HURT;

			if (!isOnlineClientPuppet() && getLV() < 4)
			{
				if (isKonohaGroup())
					setEXP(getEXP() + getGameLayer()->kEXPBound);
				else
					setEXP(getEXP() + getGameLayer()->aEXPBound);

				changeHPbar();

				if (isPlayer())
				{
					getGameLayer()->getHudLayer()->setEXPLose();
				}
			}

			if (isKonohaGroup())
			{
				if (_isFlipped)
				{
					setFlipX(false);
					_isFlipped = false;
				}
			}
			else
			{
				if (!_isFlipped)
				{
					setFlipX(true);
					_isFlipped = true;
				}
			}
			idle();
			clearRebornIndicator();
			if (isPlayer() && getGameLayer())
			{
				getGameLayer()->_spectateTarget = nullptr;
				getGameLayer()->resetCameraPanOffset();
			}
			if (isNotPlayer())
			{
				if (isDummyAIDisabled())
				{
					unschedule(schedule_selector(CharacterBase::setAI));
					idle();
				}
				else
				{
					doAI();
				}
			}
			else
			{
				if (_isAI)
				{
					doAI();
				}
				else
				{
					getGameLayer()->reapplyAutoMode(this);
				}
				getGameLayer()->getHudLayer()->status_hpbar->setOpacity(255);
				getGameLayer()->setHPLose(getHpPercent());
			}
			scheduleUpdate();
		}
		getGameLayer()->reorderChild(this, -getPositionY());
	}

	virtual void dealloc()
	{
		CCNotificationCenter::sharedNotificationCenter()->removeAllObservers(this);
		stopAllActions();
		_state = State::DEAD;

		if (!_monsterArray.empty() && !isHiraishinUser())
		{
			auto mons = _monsterArray;
			for (auto mo : mons)
			{
				if (auto heroMo = dynamic_cast<Hero *>(mo))
				{
					heroMo->dealloc();
				}
				else
				{
					CCNotificationCenter::sharedNotificationCenter()->removeAllObservers(mo);
					mo->stopAllActions();
					mo->unscheduleAllSelectors();
					mo->setState(State::DEAD);
					mo->removeFromParent();
				}
			}
			_monsterArray.clear();
		}

		if (isClone() || isKugutsu() || isSummon())
		{
			unschedule(schedule_selector(CharacterBase::setAI));

			std::erase(getGameLayer()->_CharacterArray, this);
			getGameLayer()->clearAllFlogsMainTarget(this);

			if (_shadow)
				_shadow->removeFromParent();

			if (_master)
				_master->removeMon(this);

			removeFromParent();
		}
		else if (isNotGuardian())
		{
			if (!isOnlineClientPuppet())
			{
				if (rebornLabelTime == 3)
				{
					scheduleOnce(schedule_selector(Hero::reborn), 3.0f);
				}
				else
				{
					rebornLabelTime = getRebornTime();
					scheduleOnce(schedule_selector(Hero::reborn), getRebornTime());
				}
			}
			else if (rebornLabelTime != 3)
			{
				rebornLabelTime = getRebornTime();
			}
			ensureRebornIndicator();
		}
		// Keep the guardian body
	}

	void doAI()
	{
		if (isRemotePlayer() || isOnlineClientPuppet())
		{
			_isAI = false;
			return;
		}
		if (isCom() && isDummyAIDisabled())
		{
			_isAI = false;
			unschedule(schedule_selector(CharacterBase::setAI));
			idle();
			return;
		}
		CharacterBase::doAI();
		// Default AI handler only when the class did not pick one: per-form handlers set in
		// setID (Sasuke/Naruto/Pain/... via setAIHandler) used to be overwritten here on spawn
		// and on every respawn, so transformed forms fell back to the base AI.
		if (!aiHandler)
			aiHandler = std::bind(&Hero::perform, this);
	}

	/** Perform default AI logic (Hero::perform) */
	virtual void setAI(float dt)
	{
		// Not check nullable reference
		aiHandler();
		// proxy->perform(this);
	}

	/** Provide default AI logic */
	virtual void perform() = 0;

	/** Callback */

	/** Call on IGameModeHandler::onCharacterInit()
	 * @call_order:
	 * 	-> CharacterBase::setID()
	 * 	-> IGameModeHandler::onCharacterInit()
	 */

	virtual bool isEnableSkill04() { return true; }
	virtual bool isEnableSkill05() { return true; }

	template <typename THero>
	static typename std::enable_if<std::is_base_of<Hero, THero>::value, THero *>::type
	// typename enable_if<!is_same<Hero, THero>::value && is_base_of<Hero, THero>::value, THero *>::type
	create(const string &name, Role role, Group group)
	{
		THero *hero = new THero();
		if (hero->init())
		{
			hero->setID(name, role, group);
			hero->autorelease();
		}
		else
		{
			CCLOGERROR("Initial Hero %s error", typeof(THero));
			delete hero;
			return nullptr;
		}
		return hero;
	}

	template <typename THero>
	typename std::enable_if<std::is_base_of<Hero, THero>::value, THero *>::type
	createHero(const string &name, Role role) { return create<THero>(name, role, getGroup()); }

	template <typename THero>
	typename std::enable_if<std::is_base_of<Hero, THero>::value, THero *>::type
	createCloneHero(const string &name) { return createHero<THero>(name, Role::Clone); }

	template <typename THero>
	typename std::enable_if<std::is_base_of<Hero, THero>::value, THero *>::type
	createKugutsuHero(const string &name) { return createHero<THero>(name, Role::Kugutsu); }

	template <typename THero>
	typename std::enable_if<std::is_base_of<Hero, THero>::value, THero *>::type
	createSummonHero(const string &name) { return createHero<THero>(name, Role::Summon); }

/** Macros */
// eg.
//
// yourHero.hpp
//
// setAIHandler(yourHero::perform);						// Default	handler
// setAIHandler(yourHero::yourAIHandlerFunctionName);	// Custom	handler
#define setAIHandler(funcName) aiHandler = std::bind(&funcName, this)

	/** Character Macros */

#define match_char_exp(_name, _fn, _name2, _fn2) \
	if (getName() == _name)                      \
		_fn;                                     \
	else if (getName() == _name2)                \
		_fn2;

#define match_char_exp3(_name, _fn, _name2, _fn2, _name3, _fn3)            \
	match_char_exp(_name, _fn, _name2, _fn2) else if (getName() == _name3) \
		_fn3;

#define match_char_exp4(_name, _fn, _name2, _fn2, _name3, _fn3, _name4, _fn4)             \
	match_char_exp3(_name, _fn, _name2, _fn2, _name3, _fn3) else if (getName() == _name4) \
		_fn4;

protected:
	void checkRefCount(float dt)
	{
		CCLOG("[Ref Check] %s has %d references", getName().c_str(), retainCount());
	}

public:
	void syncOnlineRebornSeconds(int sec)
	{
		rebornLabelTime = sec;
		if (rebornSprite && rebornLabel)
			rebornLabel->setString(to_cstr(rebornLabelTime));
	}

	bool hasRebornIndicator() const { return rebornSprite != nullptr; }

	// skull + reborn seconds over a dead hero, counting down every second
	void ensureRebornIndicator()
	{
		if (!rebornSprite)
		{
			rebornSprite = Sprite::create();
			// skull.png comes from UI/NSWOS/hud; if the art is missing the countdown still shows
			float skullW = 0;
			if (Sprite *skullSpirte = Sprite::createWithSpriteFrameName("skull.png"))
			{
				skullSpirte->setPosition(Vec2(0, 0));
				rebornSprite->addChild(skullSpirte);
				skullW = skullSpirte->getContentSize().width;
			}
			else
				Diagnostics::logUnitError(getName().c_str(), "reborn indicator: sprite frame skull.png missing");

			rebornLabel = CCLabelBMFont::create(to_cstr(rebornLabelTime), Fonts::Default);
			rebornLabel->setScale(0.3f);
			rebornLabel->setPosition(Vec2(skullW, 0));
			rebornSprite->addChild(rebornLabel);

			rebornSprite->setPosition(Vec2(getContentSize().width / 2, getContentSize().height / 2));
			addChild(rebornSprite);
		}
		schedule(schedule_selector(Hero::countDown), 1);
	}

	// The reborn label is a child of rebornSprite: both go away together, and the pointers must
	// be cleared together. A dangling rebornLabel crashed online joiners when the next snapshot
	// synced the reborn seconds (Hero::syncOnlineRebornSeconds, 2026-11-29).
	void clearRebornIndicator()
	{
		unschedule(schedule_selector(Hero::countDown));
		if (rebornSprite)
			rebornSprite->removeFromParent();
		rebornSprite = nullptr;
		rebornLabel = nullptr;
	}

protected:
	void countDown(float dt)
	{
		if (rebornLabelTime > 0)
			rebornLabelTime -= 1;
		if (rebornSprite && rebornLabel)
			rebornLabel->setString(to_cstr(rebornLabelTime));
	}

	AIHandler aiHandler = nullptr;
};
