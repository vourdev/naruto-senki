#include "CharacterBase.h"
#include "Core/Provider.hpp"
#include "Core/Mon/MonProvider.hpp"
#include "Core/Projectile/BulletProvider.hpp"
#include "HudLayer.h"
#include "GameLayer.h"
#include "GameMode/GameModeImpl.h"
#include "MyUtils/CCShake.h"
#include "Systems/CommandSystem.hpp"
#include "Utils/Debug/UnitDebug.hpp"
#include "Utils/FormSheets.hpp"
#include "Utils/Diagnostics.hpp"
#include "Data/CharacterRegistry.h"
#include "UI/VoiceSetting.hpp"

bool CharacterBase::isOnlineClientPuppet() const
{
	auto *gl = getGameLayer();
	return gl && gl->isOnlineGame() && !gl->isOnlineHost();
}

bool CharacterBase::isOnlineBattleHost() const
{
	auto *gl = getGameLayer();
	return gl && gl->isOnlineGame() && gl->isOnlineHost();
}

bool CharacterBase::isTrainingMode() const
{
	extern GameMode s_GameMode;
	return s_GameMode == GameMode::Training;
}

static inline void getUnitWallX(const GameLayer *gl, float &minX, float &maxX)
{
	if (GameLayer::isSingleScreenMode())
	{
		GameLayer::getArenaBoundsX(gl, minX, maxX);
	}
	else if (gl && gl->currentMap)
	{
		const float tileW = gl->currentMap->getTileSize().width;
		minX = tileW;
		maxX = (gl->currentMap->getMapSize().width - 1) * tileW;
	}
	else
	{
		minX = 0.0f;
		maxX = winSize.width;
	}
}

static inline void getRetreatBoundsX(const GameLayer *gl, float &minX, float &maxX)
{
	if (GameLayer::isSingleScreenMode())
	{
		GameLayer::getArenaBoundsX(gl, minX, maxX);
		minX += 8.0f;
		maxX -= 8.0f;
	}
	else if (gl && gl->currentMap)
	{
		const float tileW = gl->currentMap->getTileSize().width;
		minX = tileW * 2;
		maxX = (gl->currentMap->getMapSize().width - 2) * tileW;
	}
	else
	{
		minX = 0.0f;
		maxX = winSize.width;
	}
}

CharacterBase::CharacterBase()
{
	_state = State::WALK;

	_idleAction = nullptr;
	_nAttackAction = nullptr;
	_walkAction = nullptr;
	_hurtAction = nullptr;
	_airHurtAction = nullptr;
	_knockDownAction = nullptr;
	_floatAction = nullptr;
	_deadAction = nullptr;
	_skill1Action = nullptr;
	_skill2Action = nullptr;
	_skill3Action = nullptr;
	_skill4Action = nullptr;
	_skill5Action = nullptr;

	gearCKRValue = 0;
	gearRecoverValue = 0;
	isAttackGainCKR = false;
	isGearCD = false;
	hasArmorBroken = false;
	hasArmor = false;
	battleCondiction = 0;
	hearts = 0;
	_deadNum = 0;
	_flogNum = 0;
	isHurtingTower = false;
	damageEffectCount = 0;

	_isSuicide = false;

	_charId = 0;
	_backY = 0;
	_diretionY = 0;

	_isAllAttackLocked = false;
	_isOnlySkillLocked = false;
	_sAttack1isDouble = false;
	_sAttack2isDouble = false;
	_sAttack3isDouble = false;
	_sAttack4isDouble = false;

	_moveAction = nullptr;
	_jumpUPAction = nullptr;
	_floatUPAction = nullptr;

	_hurtFromLeft = false;
	_hurtFromRight = false;
	_isFlipped = false;
	_isHitOne = false;
	_isCatchOne = false;
	_isHealing = false;
	_isRestoreScheduled = false;
	_aiHealState = AIHealState::Normal;
	_isVisable = true;
	_isSticking = false;
	_isControlled = false;

	_isCanSkill1 = true;
	_isCanSkill2 = true;
	_isCanSkill3 = true;
	_isCanItem1 = true;
	_isCanOugis1 = false;
	_isCanOugis2 = false;

	_isCanGear00 = false;
	_isCanGear03 = false;
	_isCanGear06 = false;
	_isCanGear12 = false;
	_isGear00SpeedUp = false;
	_hasVenomGourd = false;
	_hasYouthBodysuit = false;

	enemyCombatPoint = 0;
	// totalCombatPoint = 0;
	friendCombatPoint = 0;

	isBaseDanger = false;

	_sAttackCombatPoint1 = 0;
	_sAttackCombatPoint2 = 0;
	_sAttackCombatPoint3 = 0;
	_sAttackCombatPoint4 = 0;
	_sAttackCombatPoint5 = 0;

	_master = nullptr;
	_controller = nullptr;
	_secmaster = nullptr;
	_slayer = nullptr;
	_sticker = nullptr;

	_mainTarget = nullptr;

	_deadNum = 0;
	_flogNum = 0;

	_knockLength = 0;
	_knockDirection = false;

	_originY = 0;

	_tempAttackValue1 = nullptr;

	_healBuffEffect = nullptr;
	_powerBuffEffect = nullptr;
	_skillBuffEffect = nullptr;
	_healItemEffect = nullptr;
	_speedItemEffect = nullptr;
	_dehealBuffEffect = nullptr;

	_buffStartTime = 0;
	_debuffStartTime = 0;
	_debuffDurationMs = 10000.0f;
	_burnAttackerId = -1;
	_heartEffect = nullptr;

	_shadow = nullptr;

	_healBuffValue = 0;
	_skillUPBuffValue = 0;
	_skillChangeBuffValue = 0;
	_dehealBuffValue = 0;
	_powerUPBuffValue = 0;
	_hpBar = nullptr;

	_defense = 0;
	_exp = 0;
	_level = 1;

	_isInvincible = false;
	_isTaunt = false;
	_isArmored = false;

	_rebornTime = 5;

	_markPoint = Vec2(0, 0);
	_startPoint = Vec2(0, 0);

	rebornLabelTime = 0;

	_isAI = false;

	_actionFlag = ActionFlag::None;

	_affectedByTower = false;
}

void CharacterBase::setID(const string &name, Role role, Group group)
{
}

void CharacterBase::setHPbar()
{
}

void CharacterBase::setShadows()
{
}

void CharacterBase::changeHPbar()
{
}

void CharacterBase::updateDataByLVOnly()
{
	uint32_t maxHP = getMaxHP();
	uint32_t nAtkValue = getNAttackValue();
	if (_level >= 2)
	{
		_isCanOugis1 = true;
		if (isPlayer())
		{
			getGameLayer()->removeOugisMark(1);
			getGameLayer()->setCKRLose(false);
		}
		maxHP += 500;
		nAtkValue += 9;
		_rebornTime += 1;
	}
	if (_level >= 3)
	{
		maxHP += 1000;
		nAtkValue += 18;
		_rebornTime += 2;
	}
	if (_level >= 4)
	{
		_isCanOugis2 = true;
		if (isPlayer())
		{
			getGameLayer()->removeOugisMark(2);
			getGameLayer()->setCKRLose(true);
		}
		maxHP += 2000;
		nAtkValue += 27;
		_rebornTime += 3;
	}
	if (_level >= 5)
	{
		maxHP += 2500;
		nAtkValue += 36;
		_rebornTime += 4;
	}
	if (_level >= 6)
	{
		maxHP += 3000;
		nAtkValue += 45;
		_rebornTime += 5;
	}
	setMaxHPValue(maxHP, false);
	setNAttackValue(nAtkValue);
}

void CharacterBase::readData(CCArray *tmpData, string &attackType, uint32_t &attackValue, int &attackRangeX, int &attackRangeY, uint32_t &cooldown, int &combatPoint)
{
	CCDictionary *tmpDict;

	for (uint32_t i = 0; i < tmpData->count(); ++i)
	{
		tmpDict = (CCDictionary *)(tmpData->objectAtIndex(i));
		switch (i)
		{
		case 0:
			attackType = tmpDict->valueForKey("attackType")->m_sString;
			break;
		case 1:
			attackValue = tmpDict->valueForKey("attackValue")->uintValue();
			break;
		case 2:
			attackRangeX = tmpDict->valueForKey("attackRangeX")->intValue();
			break;
		case 3:
			attackRangeY = tmpDict->valueForKey("attackRangeY")->intValue();
			break;
		case 4:
			cooldown = tmpDict->valueForKey("cd")->uintValue();
			break;
		case 5:
			combatPoint = tmpDict->valueForKey("combatPoint")->intValue();
		}
	}
}

void CharacterBase::update(float dt)
{
	if (_healBuffEffect)
	{
		_healBuffEffect->setPositionX(getContentSize().width / 2 + (_isFlipped ? 2 : -2));
	}
	if (_powerBuffEffect)
	{
		_powerBuffEffect->setPositionX(getContentSize().width / 2 + (_isFlipped ? 2 : -2));
	}
	if (_skillBuffEffect)
	{
		_skillBuffEffect->setPositionX(getContentSize().width / 2);
	}

	if (_heartEffect)
	{
		_heartEffect->setPositionX(getContentSize().width / 2 + (_isFlipped ? 22 : -22));
	}

	if (_healItemEffect)
	{
		_healItemEffect->setPosition(Vec2(_isFlipped ? getContentSize().width / 2 + 16 : getContentSize().width / 2 - 16,
										  _height));
	}

	if (_speedItemEffect)
	{
		_speedItemEffect->setPosition(Vec2(_isFlipped ? getContentSize().width / 2 + 16 : getContentSize().width / 2 - 16,
										   _height));
	}

	/*if(_kaguraEffect){
		_kaguraEffect->setPosition(Vec2(getPositionX(),getPositionY()+getContentSize().height/2));
	}*/

	if (_dehealBuffEffect)
	{
		_dehealBuffEffect->setPositionX(getContentSize().width / 2);
	}

	if (!_activeBuffs.empty() || _buffsDirty)
	{
		bool hudNeedsRefresh = _buffsDirty;
		_buffsDirty = false;
		for (auto it = _activeBuffs.begin(); it != _activeBuffs.end();)
		{
			bool expired = false;
			if (it->timed)
			{
				it->remaining -= dt;
				if (it->remaining <= 0.0f)
					expired = true;
			}
			// Keep HUD indicators strictly synced if an ability cancels/overrides state early
			if (!expired)
			{
				if (it->key == "cBuff" && _skillChangeBuffValue == 0)
					expired = true;
				else if (it->key == "stBuff" && _isVisable)
					expired = true;
				else if ((it->key == "sBuff" || it->key == "rsBuff" || it->key == "hsBuff" || it->key == "dcBuff") &&
						 _skillUPBuffValue == 0 && !_skillBuffEffect)
					expired = true;
				else if ((it->key == "hBuff" || it->key == "GroupHeal" || it->key == "GroupBuff") &&
						 _healBuffValue == 0 && !_healBuffEffect)
					expired = true;
				else if (it->key == "gear00" && getWalkSpeed() == 224)
					expired = true;
			}
			if (expired)
			{
				it = _activeBuffs.erase(it);
				hudNeedsRefresh = true;
			}
			else
			{
				++it;
			}
		}
		if (hudNeedsRefresh && isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
			getGameLayer()->getHudLayer()->refreshBuffIndicators();
	}

	if (_shadow)
	{
		_shadow->setPosition(Vec2(getPositionX(), _originY ? _originY : getPositionY()));
	}

	bool inHealZone = (!isOnlineClientPuppet() && !_isControlled && _state != State::DEAD && isPlayerOrCom() && isNotGuardian() && isInBaseHealZone());
	_isHealing = inHealZone;
	if (inHealZone && getHpPercent() < 1.0f)
	{
		if (!_isRestoreScheduled)
		{
			_isRestoreScheduled = true;
			schedule(schedule_selector(CharacterBase::setRestore), 1.0f);
		}
	}
	else if (_isRestoreScheduled)
	{
		_isRestoreScheduled = false;
		unschedule(schedule_selector(CharacterBase::setRestore));
	}

	if (_state == State::WALK && !(isOnlineClientPuppet() && !isPlayer()))
	{
		_desiredPosition = getPosition() + (_velocity * dt);

		if (isPlayer() && !_isAI && !_isInvincible && !_isArmored)
		{
			// save the stop Area
			for (auto tower : getGameLayer()->_TowerArray)
			{
				if (tower)
				{
					int metaWidth = 96;
					int metaHeight = 128;
					int metaX = tower->getPositionX() - metaWidth / 2;
					int metaY = tower->getPositionY() - metaHeight / 2;
					CCRect rect = CCRect(metaX, metaY + 32, metaWidth, metaHeight - 64);

					if (rect.containsPoint(_desiredPosition))
					{
						_affectedByTower = true;

						float anchorYpoint = metaY + metaHeight / 2;
						if (getPositionY() > anchorYpoint)
						{
							_velocity = Vec2(0, 1 * _walkSpeed * kSpeedBase);
						}
						else
						{
							_velocity = Vec2(0, -1 * _walkSpeed * kSpeedBase);
						}
						_desiredPosition = getPosition() + (_velocity * dt);
					}
				}
			}

			if (_affectedByTower && checkHasMovement())
			{
				_affectedByTower = false;
			}
		}

		float minX = 0.0f;
		float maxX = getGameLayer()->currentMap->getMapSize().width * getGameLayer()->currentMap->getTileSize().width;
		if (GameLayer::isSingleScreenMode() &&
			(isPlayerOrCom() || isClone() || isSummon() || isKugutsu() || isFlog()))
		{
			GameLayer::getArenaBoundsX(getGameLayer(), minX, maxX);
		}
		float posX = clampf(_desiredPosition.x, minX, maxX);

		// map height		: 10
		// backgroud height	: 4.5
		// floor height		: 5.5
		float poxY = MIN(getGameLayer()->currentMap->getTileSize().height * 5.5, MAX(0, _desiredPosition.y));

		setPosition(Vec2(posX, poxY));
		getGameLayer()->reorderChild(this, -getPositionY());
		if (isPlayerOrCom())
		{
			CCNotificationCenter::sharedNotificationCenter()->postNotification("updateMap", this);
		}
	}

	if (_hpBar)
	{
		_hpBar->setPositionX(getContentSize().width / 2 - _hpBar->getDisplayWidth() / 2);
	}
}

void CharacterBase::setPosition(const Vec2 &pos)
{
	Vec2 clamped = pos;
	auto *gl = getGameLayer();
	// In single-screen modes (Training, Musou, 1v1), keep characters, clones, summons, puppets, and flogs inside the 1-screen arena even under knockback/skills.
	if (GameLayer::isSingleScreenMode() && gl && gl->currentMap &&
		(isPlayerOrCom() || isClone() || isSummon() || isKugutsu() || isFlog()))
	{
		float minX = 0.0f, maxX = 0.0f;
		GameLayer::getArenaBoundsX(gl, minX, maxX);
		clamped.x = clampf(clamped.x, minX, maxX);
	}
	Sprite::setPosition(clamped);
}

void CharacterBase::updateHpBarPosition(float dt)
{
	if (_hpBar)
	{
		_hpBar->setPositionX(getContentSize().width / 2 - _hpBar->getDisplayWidth() / 2);
		_hpBar->setPositionY(getHpBarPositionY());
	}
}

void CharacterBase::acceptAttack(Ref *object)
{
	if (isOnlineClientPuppet())
		return;
	auto attacker = (CharacterBase *)object;
	bool isCannotMiss = false;

	if (!onAcceptAttack(attacker))
		return;

	if (attacker->getName() == HeroEnum::Hiruzen && attacker->_state == State::O2ATTACK)
	{
		isCannotMiss = true; // TODO: Add this as a parameter of CharacterBase::acceptAttack
	}

	if (getGroup() != attacker->getGroup() &&
		_isVisable &&
		(!_isInvincible || isCannotMiss) &&
		_state != State::DEAD)
	{
		// Tower
		if (isTower())
		{
			bool isHit = false;
			if (attacker->_attackType == "nAttack" &&
				attacker->_effectType != "f_hit" &&
				attacker->_effectType != "c_hit" &&
				attacker->_effectType != "o_hit" &&
				attacker->_effectType != "b_hit" &&
				attacker->_effectType != "bc_hit")
			{
				if (setHitBox().intersectsRect(attacker->setHalfBox()))
				{
					isHit = true;
				}
			}
			else if (attacker->_effectType == "n_hit")
			{
				bool isHitX = false;
				float distanceX = (attacker->getPosition() - getPosition()).x;

				float atkRangeX = attacker->getAttackReach(true) + getContentSize().width / 2;

				if (!attacker->_isFlipped && distanceX < 0 && -distanceX < atkRangeX)
				{
					_hurtFromLeft = true;
					isHitX = true;
				}
				else if (attacker->_isFlipped && distanceX > 0 && distanceX < atkRangeX)
				{
					_hurtFromRight = true;
					isHitX = true;
				}

				if (isHitX)
				{
					if (abs(getPositionY() - attacker->getPositionY()) <= attacker->_attackRangeY)
					{
						isHit = true;
					}
				}
			}

			if (isHit)
			{
				setDamage(attacker);

				if (!_isHitOne)
				{
					_isHitOne = true;
					auto call = CallFunc::create(std::bind(&CharacterBase::disableShack, this));
					auto delay = DelayTime::create(0.5f);
					auto seq = newSequence(CCShake::createWithStrength(0.1f, 2, 0), delay, call);
					runAction(seq);
				}
			}

			return;
		}
		// Bullet
		else if (attacker->isBullet())
		{
			if (setHitBox().intersectsRect(attacker->setHitBox()))
			{
				if (!onBulletHit(attacker))
					return;
				setDamage(attacker);

				if (attacker->getName() == ProjectileEnum::HiraishinKunai ||
					attacker->getName() == ProjectileEnum::Shintenshin ||
					attacker->getName() == "Shintenshin2")
				{
					if (isPlayerOrCom() && isNotGuardian() && _state != State::DEAD)
					{
						attacker->stopAllActions();
						attacker->dealloc();

						if ((attacker->getName() == ProjectileEnum::Shintenshin || attacker->getName() == "Shintenshin2") &&
							!attacker->_isCatchOne)
						{
							attacker->_isCatchOne = true;
							if (attacker->_master)
							{
								_isControlled = true;
								_controller = attacker->_master;

								if (attacker->_master->_state == State::O2ATTACK)
								{
									attacker->_master->stopAllActions();
									attacker->_master->runAction(createAnimation(attacker->_master->skillSPC1Array, 10, false, false));
									attacker->_master->scheduleOnce(schedule_selector(CharacterBase::resumeAction), 15);
									attacker->_master->_isArmored = true;
									attacker->_master->_isInvincible = false;
								}

								if (_controller->isPlayer())
								{
									unschedule(schedule_selector(CharacterBase::setAI));
									_isAI = false;
									// Set controlled character to player
									getGameLayer()->controlChar = this;
									getGameLayer()->currentPlayer = this;
									getGameLayer()->getHudLayer()->updateSkillButtons();
									idle();
									// AUTO mode blocks manual input: let the AI drive the captured unit
									getGameLayer()->reapplyAutoMode(this);
								}

								if (isPlayer())
								{
									doAI();
									getGameLayer()->getHudLayer()->_isAllButtonLocked = true;
								}
								changeGroup();
							}
						}
					}
				}
			}

			return;
		}
		else
		{
			bool isHitX = false;

			float distanceX = (attacker->getPosition() - getPosition()).x;

			// the attacker faces +x unless flipped; distanceX < 0 puts this unit on its +x side
			const bool inFront = attacker->_isFlipped ? distanceX > 0 : distanceX < 0;
			float atkRangeX = attacker->getAttackReach(inFront) + getContentSize().width / 2;

			if (attacker->_attackType == "aAttack")
			{
				if (abs(distanceX) <= atkRangeX)
				{
					isHitX = true;
				}
			}
			else
			{
				if (!attacker->_isFlipped && distanceX < 0 && -distanceX < atkRangeX)
				{
					_hurtFromLeft = true;
					isHitX = true;
				}
				else if (attacker->_isFlipped && distanceX > 0 && distanceX < atkRangeX)
				{
					_hurtFromRight = true;
					isHitX = true;
				}
			}

			if (isHitX)
			{
				float attackerPosY;
				float currentPosY;
				if (attacker->_state == State::JUMP)
					attackerPosY = attacker->_originY;
				else
					attackerPosY = attacker->getPositionY();

				if (_state == State::FLOAT || _state == State::JUMP || _state == State::AIRHURT)
					currentPosY = _originY;
				else
					currentPosY = getPositionY();

				if (abs(currentPosY - attackerPosY) <= attacker->_attackRangeY)
				{
					string hitType = attacker->_effectType;
					// Hit types from imported (v1.27-era) characters this engine has no branch for.
					// Without an alias they only dealt damage and lost their crowd-control.
					if (hitType == "fb_hit" || hitType == "sf_hit")
						hitType = "f_hit";
					else if (hitType == "po_hit")
						hitType = "o_hit";
					else if (hitType == "ct2_hit" || hitType == "ct3_hit")
						hitType = "o2_hit";
					else if (hitType == "hg_hit")
						hitType = "c_hit";
					else if (hitType == "m_hit")
						hitType = "l_hit";

					// hit or not !
					attacker->_isHitOne = true;

					// record the slayer
					_slayer = attacker;

					// flog hurt
					if (isFlog())
					{
						if (hitType == "o_hit")
						{
							setKnockLength(48);
							setKnockDirection(attacker->_isFlipped);
							hurt();
						}
						else if (hitType == "ac_hit")
						{
							airHurt();
						}
						else if (hitType == "f_hit" || hitType == "bf_hit")
						{
							autoFlip(attacker);
							floatUP(64, true);
						}
						else if (hitType == "f2_hit")
						{
							autoFlip(attacker);
							floatUP(128, true);
						}
						else if (hitType == "b_hit")
						{
							autoFlip(attacker);
							floatUP(16, false);
						}
						else if (hitType == "ab_hit")
						{
							absorb(attacker->getPosition(), true);
						}
						else if (hitType == "s_hit")
						{
							absorb(attacker->getPosition(), false);
						}
					}
					// hero hurt
					else if (isPlayerOrCom() || isClone())
					{
						if (hitType == "l_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(32);
							}
							hurt();
						}
						else if (hitType == "c_hit" ||
								 hitType == "bc_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(1);
							}

							hurt();
						}
						else if (hitType == "ts_hit")
						{
							auto *attMon = dynamic_cast<const Monster *>(attacker);
							auto isMonKind = [attacker, attMon](const char *kind) -> bool {
								return attacker->getName() == kind || (attMon && attMon->getBehaviour() == kind);
							};
							if (!_isArmored)
							{
								setKnockLength(1);
							}
							if (hurt() &&
								(!attacker->_isCatchOne || isMonKind(SkillEnum::FakeMinato)))
							{
								attacker->_isCatchOne = true;
								if (attacker->_master)
								{
									if (isMonKind(SkillEnum::FakeMinato))
									{
										setPosition(Vec2(attacker->_master->_isFlipped ? attacker->_master->getPositionX() - 64 : attacker->_master->getPositionX() + 64,
														 attacker->_master->getPositionY() + 2));
									}
									else
									{
										setPosition(Vec2(attacker->_master->_isFlipped ? attacker->_master->getPositionX() - 48 : attacker->_master->getPositionX() + 48,
														 attacker->_master->getPositionY()));
									}

									CCNotificationCenter::sharedNotificationCenter()->postNotification("updateMap", this);
									getGameLayer()->reorderChild(this, -getPositionY());
								}
							}
						}
						else if (hitType == "sl_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(1);
							}
							hurt();
							if (getWalkSpeed() == 224)
							{
								setWalkSpeed(112);
								schedule(schedule_selector(CharacterBase::disableDebuff), 3);
							}
						}
						else if (hitType == "ac_hit")
						{
							if (_state == State::FLOAT || _state == State::AIRHURT)
							{
								airHurt();
							}
							else
							{
								if (!_isArmored)
								{
									setKnockLength(1);
								}
								hurt();
							}
						}
						else if (hitType == "o_hit")
						{
							if (_state != State::OATTACK ||
								(_state == State::OATTACK &&
								 (attacker->_state == State::O2ATTACK ||
								  attacker->_state == State::OATTACK)))
							{
								if (!_isArmored)
								{
									setKnockLength(48);
								}
								setKnockDirection(attacker->_isFlipped);
								hardHurt(500, true, false, false, false);
							}
						}
						else if (hitType == "o2_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(1);
							}
							setKnockDirection(attacker->_isFlipped);
							hardHurt(1000, true, false, false, true);
						}
						else if (hitType == "ob_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(1);
							}
							setKnockDirection(attacker->_isFlipped);
							hardHurt(2000, true, false, false, true);

							if (_dehealBuffEffect)
							{
								_dehealBuffValue += 1000;
							}
							else
							{
								_dehealBuffValue = 1000;
								setBuffEffect("dhBuff");
								schedule(schedule_selector(CharacterBase::dehealBuff), 1);
							}
							scheduleOnce(schedule_selector(CharacterBase::disableBuff), 5);
						}
						else if (hitType == "ct_hit")
						{
							if (_state != State::OATTACK ||
								(_state == State::OATTACK &&
								 (attacker->_state == State::O2ATTACK ||
								  attacker->_state == State::OATTACK)))
							{
								auto *attMon = dynamic_cast<const Monster *>(attacker);
								auto isMonKind = [attacker, attMon](const char *kind) -> bool {
									return attacker->getName() == kind || (attMon && attMon->getBehaviour() == kind);
								};
								if (attacker->_isCatchOne == false ||
									isMonKind(SkillEnum::Shenwei))
								{
									if (attacker->_master)
									{
										if (isMonKind(SkillEnum::Kuroari) ||
											isMonKind(SkillEnum::Shenwei) ||
											isMonKind(SkillEnum::Sabaku) ||
											isMonKind(SkillEnum::Shenwei2))
										{
											if (hardHurt(3000, false, true, false, false))
											{
												attacker->_isCatchOne = true;
												scheduleOnce(schedule_selector(CharacterBase::reCatched), 2.9f);
											}
										}
										else if (isMonKind(SkillEnum::SandBall))
										{
											if (hardHurt(1000, false, true, false, false))
											{
												attacker->_isCatchOne = true;
												scheduleOnce(schedule_selector(CharacterBase::reCatched), 0.9f);
											}
										}
										else if (attacker->_master->getName() == HeroEnum::Shikamaru)
										{
											bool underAttack = false;
											if (isMonKind(SkillEnum::KageHand))
											{
												underAttack = hardHurt(6000, false, false, true, false);
												if (underAttack)
												{
													attacker->stopAllActions();
													attacker->schedule(schedule_selector(CharacterBase::getSticker), 0.1f);
													lbAttackerId = attacker->_master->getCharId();
													schedule(schedule_selector(CharacterBase::lostBlood), 1.0f);
													lostBloodValue = 400;
													scheduleOnce(schedule_selector(CharacterBase::removeLostBlood), 6.0f);
												}
											}
											else if (isMonKind(SkillEnum::QuanRen) ||
													 isMonKind(SkillEnum::KageBom))
											{
												underAttack = hardHurt(3000, false, false, true, false);
											}

											if (underAttack)
											{
												attacker->_isCatchOne = true;
												setPosition(Vec2(attacker->getPositionX(), attacker->getPositionY() + 1));
												getGameLayer()->reorderChild(this, -getPositionY());
											}
										}
										else if (attacker->_master->getName() == HeroEnum::Itachi ||
												 HeroEnum::isGuardianMaster(attacker->_master->getName()))
										{
											bool underAttack = false;

											if (HeroEnum::isGuardianMaster(attacker->_master->getName()))
											{
												underAttack = hardHurt(2000, false, false, true, false);
											}
											else
											{
												underAttack = hardHurt(3000, false, false, true, false);
											}
											if (underAttack)
											{
												attacker->_isCatchOne = true;
												setPosition(Vec2(attacker->getPositionX() + 2, attacker->getPositionY() - 2));
												getGameLayer()->reorderChild(this, -getPositionY());
											}
										}
									}
									else
									{
										if (attacker->getName() == HeroEnum::Lee ||
											attacker->getName() == HeroEnum::RockLee)
										{
											if (hardHurt(1000, false, true, false, false))
											{
												attacker->_isCatchOne = true;
												scheduleOnce(schedule_selector(CharacterBase::reCatched), 1.1f);
											}
										}
										else if (attacker->getName() == HeroEnum::Tobi)
										{
											if (!_isArmored)
											{
												setKnockLength(1);
											}
											hardHurt(1000, true, false, false, false);
										}
									}
								}
							}
						}
						else if (hitType == "f_hit" || hitType == "bf_hit")
						{
							autoFlip(attacker);
							if (_state != State::OATTACK ||
								(_state == State::OATTACK &&
								 (attacker->_state == State::O2ATTACK ||
								  attacker->_state == State::OATTACK)))
							{
								floatUP(64, true);
							}
						}
						else if (hitType == "f2_hit")
						{
							autoFlip(attacker);
							if (_state != State::OATTACK ||
								(_state == State::OATTACK &&
								 (attacker->_state == State::O2ATTACK ||
								  attacker->_state == State::OATTACK)))
							{
								floatUP(128, true);
							}
						}
						else if (hitType == "b_hit")
						{
							autoFlip(attacker);

							if (_state != State::OATTACK ||
								(_state == State::OATTACK &&
								 (attacker->_state == State::O2ATTACK ||
								  attacker->_state == State::OATTACK)))
							{
								floatUP(16, false);
							}
						}
						else if (hitType == "ab_hit")
						{
							absorb(attacker->getPosition(), true);
						}
						else if (hitType == "s_hit")
						{
							absorb(attacker->getPosition(), false);
						}
					}

					if (onHit(attacker))
					{
						setDamage(attacker);
						if (attacker->getName() == HeroEnum::SasukeRinnegan &&
							attacker->_skillChangeBuffValue == 17 &&
							attacker->_state == State::NATTACK &&
							(isPlayerOrCom() || isClone()) &&
							!_isInvincible &&
							_state != State::DEAD)
						{
							applyBurn(attacker, 200, 3.0f);
						}
					}
				}
			}
		}
	}
}

FiniteTimeAction *CharacterBase::createAnimation(CCArray *ationArray, uint8_t fps, bool isLoop, bool isReturnToIdle)
{
	if (ationArray == nullptr || ationArray->count() == 0)
		return nullptr;

	Vector<SpriteFrame *> spriteFrames;
	Vector<FiniteTimeAction *> list;
	Animation *tempAnimation;

	// An action that transforms starts loading the form's textures on the loader thread right
	// away, so setTransform at its end finds them ready (Utils/FormSheets.hpp).
	{
		Ref *scanObject;
		CCARRAY_FOREACH(ationArray, scanObject)
		{
			auto scanDic = (CCDictionary *)scanObject;
			if (scanDic->objectForKey("setTransform"))
			{
				if (auto target = CharacterRegistry::getTransformTarget(getName()))
				{
					const string form(target);
					list.pushBack(CallFunc::create([form]() { formsheets::prefetch(form); }));
				}
				break;
			}
		}
	}
	FiniteTimeAction *tempAction;
	FiniteTimeAction *seq;
	Ref *tObject;

	CCARRAY_FOREACH(ationArray, tObject)
	{
		auto dic = (CCDictionary *)tObject;
		CCDictElement *ele = nullptr;

		CCDICT_FOREACH(dic, ele)
		{
			const string key(ele->getStrKey());
			const string keyValue(dic->valueForKey(key)->m_sString);
			if (key == "f")
			{
				auto frame = getSpriteFrame(keyValue);
				if (frame)
				{
					spriteFrames.pushBack(frame);
				}
				else
				{
					Diagnostics::logMissingFrame(getName().c_str(), keyValue.c_str());
				}
			}
			else
			{
				if (key == "setDelay")
				{
					float delayTime = dic->valueForKey(key)->floatValue();
					if (delayTime < 0.0f)
					{
						if (!spriteFrames.empty())
						{
							float customDelay = std::max(0.01f, (1.0f / fps) + (delayTime / 100.0f));
							tempAnimation = Animation::createWithSpriteFrames(spriteFrames, customDelay);
							if (tempAnimation)
							{
								tempAction = Animate::create(tempAnimation);
								if (tempAction)
									list.pushBack(tempAction);
							}
							spriteFrames.clear();
						}
						continue;
					}
					if (!spriteFrames.empty())
					{
						tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 1.0f / fps);
						if (tempAnimation)
						{
							tempAction = Animate::create(tempAnimation);
							if (tempAction)
								list.pushBack(tempAction);
						}
						spriteFrames.clear();
					}
					if (delayTime > 0.0f)
					{
						auto delay = DelayTime::create(delayTime / 100.0f);
						list.pushBack(delay);
					}
					continue;
				}
				if (!spriteFrames.empty())
				{
					tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 1.0f / fps);
					if (tempAnimation)
					{
						tempAction = Animate::create(tempAnimation);
						if (tempAction)
							list.pushBack(tempAction);
					}
					spriteFrames.clear();
				}
				if (key == "setAttackBox")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setAttackBox, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setSound")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setSound, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setDSound")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setDSound, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setRandomSound")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setRandomSound, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setMove")
				{
					int moveLength = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setMove, this, moveLength));
					list.pushBack(call);
				}
				else if (key == "setSkillEffect")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setSkillEffect, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setJump")
				{
					bool jumpDirection = dic->valueForKey(key)->boolValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setJump, this, jumpDirection));
					list.pushBack(call);
				}
				else if (key == "setCharge" || key == "setChargeM")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::getCollider, this));
					list.pushBack(call);
					int moveLength = dic->valueForKey(key)->intValue();
					call = CallFunc::create(std::bind(&CharacterBase::setCharge, this, moveLength));
					list.pushBack(call);
				}
				else if (key == "setChargeB" || key == "setChargeMB")
				{
					int moveLength = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setChargeB, this, moveLength));
					list.pushBack(call);
				}
				else if (key == "setSlideL")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setSlideL, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setClone")
				{
					int cloneTime = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setClone, this, cloneTime));
					list.pushBack(call);
				}
				else if (key == "setSpawn")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setSpawnHero, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setMon")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setMon, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setDMon")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setMon, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setFont")
				{
					// const char *split = ",";
					// char *p;
					// char str[] = char[strlen(keyValue)];
					// strcpy(str, keyValue);
					// p = strtok(str, split);
					// vector<string> valueVector;
					// while (p != nullptr)
					// {
					// 	valueVector.push_back(p);
					// 	p = strtok(nullptr, split);
					// }

					// auto call = CallFunc::create(std::bind(&CharacterBase::setFontEffect, this, valueVector));
					// list.pushBack(call);
				}
				else if (key == "setBuff")
				{
					int buffValue = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setBuff, this, buffValue));
					list.pushBack(call);
				}
				else if (key == "setCommand")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setCommand, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setDetonation")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::dealloc, this));
					list.pushBack(call);
				}
				else if (key == "setBullet")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setBullet, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setMonAttack")
				{
					int skillNum = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setMonAttack, this, skillNum));
					list.pushBack(call);
				}
				else if (key == "setTrap")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setTrap, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setActionResume")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setActionResume, this));
					list.pushBack(call);
				}
				else if (key == "setActionResume2")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setActionResume2, this));
					list.pushBack(call);
				}
				else if (key == "setShadow")
				{
					if (!spriteFrames.empty())
					{
						auto frame = spriteFrames.at(spriteFrames.size() - 1);
						auto call = CallFunc::create(std::bind(&CharacterBase::setShadow, this, frame));
						list.pushBack(call);
					}
				}
				else if (key == "setTransform")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setTransform, this));
					list.pushBack(call);
				}
				else if (key == "setOugis")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setOugis, this));
					list.pushBack(call);
				}
				else if (key == "stopJump" || key == "stopFall")
				{
					int stopTime = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::stopJump, this, stopTime));
					list.pushBack(call);
				}
				else if (key == "setFlipped")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setCharFlip, this));
					list.pushBack(call);
				}
			}
		}
	}
	if (!spriteFrames.empty())
	{
		tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 1.0f / fps);
		if (tempAnimation)
		{
			tempAction = Animate::create(tempAnimation);
			if (tempAction)
				list.pushBack(tempAction);
		}
		spriteFrames.clear();
	}

	if (list.empty())
		return nullptr;

	if (isLoop)
	{
		seq = RepeatForever::create(Sequence::create(list));
	}
	else
	{
		if (isReturnToIdle)
		{
			auto call = CallFunc::create(std::bind(&CharacterBase::idle, this));
			list.pushBack(call);
		}

		seq = Sequence::create(list);
	}

	return seq;
}

void CharacterBase::setCharFlip()
{
	if (_isFlipped)
	{
		setFlipX(false);
		_isFlipped = false; // TODO: Upgrade to V4 then use Sprite::_isFlippedX instead
	}
	else
	{
		setFlipX(true);
		_isFlipped = true;
	}
}

void CharacterBase::setShadow(SpriteFrame *frame)
{
	auto charN = Sprite::createWithSpriteFrame(frame);
	charN->setVisible(false);
	if (isKonohaGroup())
	{
		charN->setColor(ccGREEN);
	}
	else
	{
		charN->setColor(ccRED);
	}

	charN->setOpacity(180);
	charN->setAnchorPoint(Vec2(0.5, 0));
	charN->setFlipX(_isFlipped);
	charN->setPosition(getPosition());
	auto delay = DelayTime::create(0.1f);
	auto call = CallFunc::create(std::bind(&CharacterBase::enableShadow, this, charN));
	auto seq = newSequence(delay, call);
	charN->runAction(seq);
	getGameLayer()->addChild(charN, -getPositionY() - 1);
}

void CharacterBase::enableShadow(Sprite *charN)
{
	charN->setVisible(true);
	auto delay = DelayTime::create(0.1f);
	auto call = CallFunc::create(std::bind(&CharacterBase::disableShadow, this, charN));
	auto seq = newSequence(delay, call);
	charN->runAction(seq);
}

void CharacterBase::disableShadow(Sprite *charN)
{
	charN->stopAllActions();
	charN->removeFromParent();
}

void CharacterBase::setOugis()
{
	getGameLayer()->setOugis(this);
}

CCRect CharacterBase::setHalfBox()
{
	CCRect halfbox = CCRect(_isFlipped ? getPositionX() - getContentSize().width / 2 : getPositionX(),
						getPositionY() + getContentSize().height / 2,
						getContentSize().width / 2,
						getContentSize().height / 2);
	return halfbox;
}

CCRect CharacterBase::setHitBox()
{
	CCRect hitbox = boundingBox();
	return hitbox;
}

void CharacterBase::disableHpBar(float dt)
{
	if (_hpBar)
		_hpBar->setVisible(false);
}

void CharacterBase::setDamage(CharacterBase *attacker)
{
	setDamage(attacker, attacker->_effectType, attacker->_attackValue, _isFlipped);
}

void CharacterBase::setDamage(CharacterBase *attacker, const string &effectType, int attackValue, bool isFlipped)
{
	if (isTower())
	{
		if (auto *gl = getGameLayer())
			gl->recordTowerDamage(getGroup());

		if (_hpBar)
			_hpBar->setVisible(true);

		unschedule(schedule_selector(CharacterBase::disableHpBar));
		scheduleOnce(schedule_selector(CharacterBase::disableHpBar), 2.0f);
	}

	int criticalValue;
	uint32_t realValue;

	_slayer = attacker;
	CharacterBase *currentAttacker;
	if (attacker->_master)
		currentAttacker = attacker->_master;
	else
		currentAttacker = attacker;

	if (attacker->isGearCD || (attacker->_master && attacker->_master->isGearCD))
		criticalValue = rand() % 60 + 10;
	else
		criticalValue = rand() % 50;

	if (attacker->getName() == HeroEnum::Hidan && attacker->_skillChangeBuffValue)
	{
		realValue = attackValue + criticalValue;
	}
	else
	{
		bool isCannotMiss = false; // is this attack has 100 percent accuracy
		if (attacker->getName() == HeroEnum::Hiruzen && attacker->_state == State::O2ATTACK)
		{
			isCannotMiss = true;
		}

		if (isCannotMiss)
		{
			realValue = attackValue + criticalValue;
		}
		else if ((attacker->_master ||
				  attacker->_state == State::NATTACK) &&
				 attacker->hasArmorBroken)
		{
			realValue = attackValue + criticalValue;
		}
		else
		{
			if (attackValue <= _defense)
			{
				realValue = criticalValue;
			}
			else
			{
				realValue = attackValue - _defense + criticalValue;
				float decreaseRating = 0;
				if (hasArmor)
					decreaseRating += 0.25f;

				if (HeroEnum::isGuardianMaster(getName()))
				{
					for (auto mo : _monsterArray)
					{
						if (KugutsuEnum::isGuardianCompanion(mo->getName()) && !mo->_skillChangeBuffValue && mo->_state != State::SATTACK)
						{
							Vec2 sp = mo->getPosition() - getPosition();
							if (sp.x <= 48)
								decreaseRating += 0.25f;
						}
					}
				}

				if (realValue < realValue * decreaseRating)
					realValue = 0;
				else
					realValue -= realValue * decreaseRating;
			}
		}
	}

#if COCOS2D_DEBUG
	Debug::PrintDamgeInfo(this, attacker, currentAttacker, attackValue, realValue, effectType);
#endif
	setHPValue(getHP() <= realValue ? 0 : getHP() - realValue);

	if (isClone() && _master && !_master->_isControlled)
	{
		uint32_t boundValue = 0;
		if (getName() == HeroEnum::Naruto)
			boundValue = realValue * 15 / 100;
		else if (getName() == HeroEnum::SageNaruto)
			boundValue = realValue * 25 / 100;
		else if (getName() == HeroEnum::RikudoNaruto)
			boundValue = realValue * 35 / 100;

		// 4v4
		if (Cheats >= kMaxCheats)
			boundValue = boundValue / 2;

		if (currentAttacker->isAttackGainCKR)
		{
			if (boundValue > boundValue * 25 / 100)
				boundValue -= boundValue * 25 / 100;
			else
				boundValue = 0;
		}
		if (currentAttacker->_hasVenomGourd && currentAttacker->getGroup() != getGroup() && boundValue > 0)
			boundValue = boundValue * 67 / 100;

		_master->increaseAllCkrs(boundValue);
	}
	else if (!_isControlled)
	{
		uint32_t boundValue;

		if (_level == 5)
			boundValue = realValue + realValue * 5 / 100;
		else if (_level == 6)
			boundValue = realValue + realValue * 10 / 100;
		else
			boundValue = realValue;

		boundValue += realValue * gearCKRValue / 100;

		// 4v4
		if (Cheats >= kMaxCheats)
			boundValue = boundValue / 2;

		if (currentAttacker->isAttackGainCKR)
		{
			if (boundValue > boundValue * 25 / 100)
				boundValue -= boundValue * 25 / 100;
			else
				boundValue = 0;
		}
		if (currentAttacker->_hasVenomGourd && currentAttacker->getGroup() != getGroup() && boundValue > 0)
			boundValue = boundValue * 67 / 100;

		bool isGainable = true;
		if (getName() == HeroEnum::Tsunade && _skillChangeBuffValue)
			isGainable = false;
		if (attacker->getName() == HeroEnum::Hinata && attacker->_skillUPBuffValue)
			isGainable = false;

		if (isGainable)
			increaseAllCkrs(boundValue);
	}

	if (isPlayerOrCom() && !currentAttacker->_isControlled)
	{
		uint32_t gainValue = 0;

		if (currentAttacker->isAttackGainCKR)
		{
			gainValue = realValue * 15 / 100;
		}

		if (_hasVenomGourd && currentAttacker->getGroup() != getGroup() && gainValue > 0)
			gainValue = gainValue * 67 / 100;

		if (gainValue != 0)
			currentAttacker->increaseAllCkrs(gainValue);
	}

	if (isNotTower() && realValue > 0)
	{
		if (auto *gl = getGameLayer())
			gl->onUnitDamaged(this, attacker, realValue, criticalValue);
	}

	auto *gl = getGameLayer();
	const float viewRadius = (gl && gl->isOnlineGame()) ? winSize.width : (winSize.width / 2);
	if (isPlayer() || (isNotTower() && gl && gl->currentPlayer &&
					   abs((getPosition() - gl->currentPlayer->getPosition()).x) < viewRadius))
	{
		// create damage value display
		bool _isDisplay = false;

		if (attacker->isPlayer() || isPlayer())
		{
			_isDisplay = true;
		}
		if (attacker->_master)
		{
			if (attacker->_master->isPlayer())
				_isDisplay = true;
		}
		if (gl && gl->isOnlineHost())
		{
			CharacterBase *src = attacker->_master ? attacker->_master : attacker;
			if (isHumanPlayer() || (src && src->isHumanPlayer()))
				_isDisplay = true;
		}

		if (_isDisplay)
		{
			if (criticalValue <= 20)
				setDamgeDisplay(realValue, Fonts::White);
			else if (criticalValue <= 40)
				setDamgeDisplay(realValue, Fonts::Yellow);
			else
				setDamgeDisplay(realValue, Fonts::Red);
		}

		// create damage effect
		if (isFlog() && attacker->isNotFlog())
		{
			if (effectType == "a_hit")
			{
				setDamgeEffect("a_hit");
			}
		}
		else if (attacker->isNotFlog())
		{
			setDamgeEffect(effectType);
		}
	}
}

void CharacterBase::setCoinDisplay(int num)
{
	Sprite *coinDisplay = Sprite::create();

	Sprite *coinSprite = Sprite::createWithSpriteFrameName("coin");
	coinSprite->setPosition(Vec2(14, 0));
	coinDisplay->addChild(coinSprite);

	auto rewardLabel = CCLabelBMFont::create(format("+{}", num).c_str(), Fonts::Yellow);
	rewardLabel->setPosition(Vec2(0, 0));
	rewardLabel->setScale(0.3f);
	coinDisplay->addChild(rewardLabel);

	coinDisplay->setPosition(Vec2(getPositionX(), getPositionY() + getContentSize().height / 2));
	getGameLayer()->addChild(coinDisplay, 5000);

	auto mv = MoveBy::create(0.5f, Vec2(0, 12));
	auto fadeOut = FadeOut::create(0.8f);
	auto call = CallFunc::create(std::bind(&CharacterBase::removeCoinDisplay, this, coinDisplay));
	auto sp = Spawn::create(fadeOut, mv, nullptr);
	auto seq = newSequence(sp, call);
	coinDisplay->runAction(seq);
}

void CharacterBase::removeCoinDisplay(Sprite *coinDisplay)
{
	coinDisplay->removeFromParent();
}

void CharacterBase::setDamgeDisplay(int value, const char *font)
{
	if (_damageDisplayCount < 6)
	{
		auto damageFont = CCLabelBMFont::create(to_cstr(value), font);
		damageFont->setAnchorPoint(Vec2(0.5, 0.5));

		if (isFlog())
		{
			damageFont->setScale(0.6f);
			damageFont->setPosition(Vec2(getPositionX() + rand() % 16, getPositionY() + getHeight() + rand() % 4));
		}
		else
		{
			damageFont->setScale(0.8f);
			damageFont->setPosition(Vec2(getPositionX() + rand() % 16, getPositionY() + getHeight() + rand() % 16));
		}

		getGameLayer()->addChild(damageFont, kNumberOrder);
		_damageDisplayCount++;

		auto sd = ScaleBy::create(0.2f, 0.5f);
		auto call = CCCallFuncN::create(this, callfuncN_selector(CharacterBase::removeDamageDisplay));
		auto mv = MoveBy::create(0.4f, Vec2(0, 12));
		auto fadeOut = FadeOut::create(0.4f);
		auto sp = Spawn::create(fadeOut, mv, nullptr);
		auto seq = newSequence(sd, sp, call);
		damageFont->runAction(seq);
	}
}

void CharacterBase::removeDamageDisplay(CCNode *damageDisplay)
{
	if (damageDisplay)
	{
		damageDisplay->removeFromParent();
	}

	if (_damageDisplayCount > 0)
	{
		_damageDisplayCount--;
	}
}

void CharacterBase::setDamgeEffect(const string &type)
{
	if (isPlayer() || abs((getPosition() - getGameLayer()->currentPlayer->getPosition()).x) < winSize.width / 2)
	{
		if (damageEffectCount < 2)
		{
			Effect *ef = Effect::create(type, this);
			if (!ef)
				return;

			if (getGameLayer()->damageEffectBatch && ef->getTexture() == getGameLayer()->damageEffectBatch->getTexture())
			{
				if (isNotFlog())
					getGameLayer()->damageEffectBatch->addChild(ef, 5000);
				else
					getGameLayer()->damageEffectBatch->addChild(ef);
			}
			else
			{
				getGameLayer()->addChild(ef, 5000);
			}

			damageEffectCount++;
		}
	}
}

void CharacterBase::setSkillEffect(const string &type)
{
	if (type == "wscreen" || type == "wscreen2" || type == "wscreen3" ||
		type == "bscreen" || type == "bscreen3" || type == "pscreen")
	{
		if (isPlayer() || abs((getPosition() - getGameLayer()->currentPlayer->getPosition()).x) < winSize.width / 2)
		{
			const bool isBlack = (type[0] == 'b');
			const bool isPurple = (type[0] == 'p');
			const float dur = (type.back() == '3') ? 0.35f : 0.22f;
			ccColor4B flashColor = isPurple ? ccc4(140, 60, 220, 160) :
								   (isBlack ? ccc4(0, 0, 0, 180) : ccc4(255, 255, 255, 140));
			// GameLayer scrolls with the camera: cover the visible area, not the map origin
			auto layer = getGameLayer();
			const Vec2 bl = layer->convertToNodeSpace(Vec2(0, 0));
			const Vec2 tr = layer->convertToNodeSpace(Vec2(winSize.width, winSize.height));
			auto flash = LayerColor::create(flashColor, tr.x - bl.x, tr.y - bl.y);
			flash->setPosition(bl);
			layer->addChild(flash, 5000);
			flash->runAction(newSequence(FadeOut::create(dur), CCRemoveSelf::create()));
		}
		return;
	}

	if (isPlayer() ||
		abs((getPosition() - getGameLayer()->currentPlayer->getPosition()).x) < winSize.width / 2)
	{
		Effect *ef = Effect::create(type, this);
		if (!ef)
		{
			CCLOG("[CharacterBase] Warning: Effect '%s' could not be created", type.c_str());
			return;
		}

		if (type == "Bagua" ||
			type == "Kujiyose")
		{
			getGameLayer()->addChild(ef, -500);
		}
		else if (type == "DarkFlame")
		{
			getGameLayer()->addChild(ef, -ef->getPositionY());
		}
		else
		{
			if (getGameLayer()->skillEffectBatch && ef->getTexture() == getGameLayer()->skillEffectBatch->getTexture())
			{
				getGameLayer()->skillEffectBatch->addChild(ef);
			}
			else
			{
				getGameLayer()->addChild(ef, -ef->getPositionY());
			}
		}
	}
}

void CharacterBase::setItem(ABType type)
{
	if (_isControlled)
		return;

	if (getName() == HeroEnum::Kankuro ||
		HeroEnum::isGuardianMaster(getName()) ||
		getName() == HeroEnum::Kiba ||
		getName() == HeroEnum::OugaYatsume)
	{
		if (hasMonsterArrayAny())
		{
			for (auto mo : _monsterArray)
			{
				if (mo->getName() != "Traps")
				{
					mo->setItem(Item1);
				}
			}
		}
	}
	extern GameMode s_GameMode;
	const bool noCooldown = (s_GameMode == GameMode::Training && isPlayer());
	_isCanItem1 = noCooldown;
	if (isPlayer())
	{
		if (_isAI && getGameLayer() && getGameLayer()->getHudLayer())
		{
			getGameLayer()->getHudLayer()->offCoin(to_cstr(50));
			getGameLayer()->getHudLayer()->notifySkillUsed(Item1);
		}
	}
	else
	{
		minusCoin(50);
	}
	if (!noCooldown)
		scheduleOnce(schedule_selector(Hero::enableItem1), 5.0f);

	if (_hpBar)
	{
		uint32_t hpRestore = 3000 + gearRecoverValue;
		increaseHpAndUpdateUI(hpRestore);

		if (!_isHealing && !_healItemEffect)
		{
			_healItemEffect = Effect::create("hp_restore", this);
			if (_healItemEffect)
			{
				_healItemEffect->setPosition(Vec2(_isFlipped ? getContentSize().width / 2 + 16 : getContentSize().width / 2 - 16,
												  _height));
				addChild(_healItemEffect);
			}
			//_isHealing=true;
		}
	}
}

bool CharacterBase::setGear(GearType type)
{
	uint32_t gearCost;
	// The cost of [ 00 03 06 ] is 500
	if (static_cast<uint32_t>(type) % 3 == 0)
		gearCost = 500;
	else
		gearCost = 1000;

	if (getGearArray().size() <= 2 && getCoin() >= gearCost)
	{
		getGearArray().push_back(type);

		if (isPlayer())
			getGameLayer()->getHudLayer()->offCoin(to_cstr(gearCost));
		else
			minusCoin(gearCost);

		switch (type)
		{
		case GearType::Gear00:
			_isCanGear00 = true;
			break;
		case GearType::Gear01:
			gearCKRValue += 25;
			break;
		case GearType::Gear02:
			isAttackGainCKR = true;
			break;
		case GearType::Gear03:
			_isCanGear03 = true;
			break;
		case GearType::Gear04:
			if (hasTempAttackValue1())
			{
				setTempAttackValue1(getTempAttackValue1() + 160);
			}
			setNAttackValue(getNAttackValue() + 160);
			hasArmorBroken = true;
			break;
		case GearType::Gear05:
			isGearCD = true;
			_sAttackCD1 = gearReducedCD(_sAttackCD1);
			_sAttackCD2 = gearReducedCD(_sAttackCD2);
			_sAttackCD3 = gearReducedCD(_sAttackCD3);

			if (isPlayer())
			{
				getGameLayer()->getHudLayer()->skill1Button->setCD(_sAttackCD1 * 1000);
				getGameLayer()->getHudLayer()->skill2Button->setCD(_sAttackCD2 * 1000);
				getGameLayer()->getHudLayer()->skill3Button->setCD(_sAttackCD3 * 1000);

				getGameLayer()->getHudLayer()->skill1Button->_isColdChanged = true;
				getGameLayer()->getHudLayer()->skill2Button->_isColdChanged = true;
				getGameLayer()->getHudLayer()->skill3Button->_isColdChanged = true;
			}
			break;
		case GearType::Gear06:
			_isCanGear06 = true;
			break;
		case GearType::Gear07:
			gearRecoverValue += 3000;
			if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer() && getGameLayer()->getHudLayer()->item1Button)
			{
				getGameLayer()->getHudLayer()->item1Button->setCD(3000);
				getGameLayer()->getHudLayer()->item1Button->_isColdChanged = true;
			}
			break;
		case GearType::Gear08:
			setMaxHPValue(getMaxHP() + 6000);
			hasArmor = true;
			break;
		case GearType::Gear09:
			setMaxHPValue(getMaxHP() + 4000);
			gearRecoverValue += 1500;
			break;
		case GearType::Gear10:
			setWalkSpeed(getWalkSpeed() + 40);
			if (hasTempAttackValue1())
				setTempAttackValue1(getTempAttackValue1() + 120);
			setNAttackValue(getNAttackValue() + 120);
			break;
		case GearType::Gear11:
			gearCKRValue += 15;
			setSAttackValue1(getSAttackValue1() + 200);
			setSAttackValue2(getSAttackValue2() + 200);
			setSAttackValue3(getSAttackValue3() + 200);
			break;
		case GearType::Gear12:
			_isCanGear12 = true;
			break;
		case GearType::Gear13:
			_hasVenomGourd = true;
			break;
		case GearType::Gear14:
			_hasYouthBodysuit = true;
			setWalkSpeed(getWalkSpeed() + 40);
			break;
		default:
			break;
		}

		if (isPlayer() && _isAI && getGameLayer() && getGameLayer()->getHudLayer())
			getGameLayer()->getHudLayer()->updateGears();

		return true;
	}
	else
	{
		return false;
	}
}

bool CharacterBase::removeGear(GearType type, bool refundGold)
{
	auto &gears = getGearArray();
	auto it = std::find(gears.begin(), gears.end(), type);
	if (it == gears.end())
		return false;

	gears.erase(it);

	uint32_t gearCost = (static_cast<uint32_t>(type) % 3 == 0) ? 500 : 1000;
	if (refundGold)
	{
		addCoin(gearCost);
		if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
			getGameLayer()->getHudLayer()->setCoin(to_cstr(gearCost));
	}

	switch (type)
	{
	case GearType::Gear00:
		_isCanGear00 = false;
		break;
	case GearType::Gear01:
		gearCKRValue = (gearCKRValue >= 25 ? gearCKRValue - 25 : 0);
		break;
	case GearType::Gear02:
		isAttackGainCKR = false;
		break;
	case GearType::Gear03:
		_isCanGear03 = false;
		break;
	case GearType::Gear04:
		if (hasTempAttackValue1())
		{
			setTempAttackValue1(getTempAttackValue1() - 160);
		}
		setNAttackValue(getNAttackValue() - 160);
		hasArmorBroken = false;
		break;
	case GearType::Gear05:
		isGearCD = false;
		_sAttackCD1 += 5;
		_sAttackCD2 += 5;
		_sAttackCD3 += 5;
		if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
		{
			getGameLayer()->getHudLayer()->skill1Button->setCD(_sAttackCD1 * 1000);
			getGameLayer()->getHudLayer()->skill2Button->setCD(_sAttackCD2 * 1000);
			getGameLayer()->getHudLayer()->skill3Button->setCD(_sAttackCD3 * 1000);
			getGameLayer()->getHudLayer()->skill1Button->_isColdChanged = true;
			getGameLayer()->getHudLayer()->skill2Button->_isColdChanged = true;
			getGameLayer()->getHudLayer()->skill3Button->_isColdChanged = true;
		}
		break;
	case GearType::Gear06:
		_isCanGear06 = false;
		break;
	case GearType::Gear07:
		gearRecoverValue = (gearRecoverValue >= 3000 ? gearRecoverValue - 3000 : 0);
		if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer() && getGameLayer()->getHudLayer()->item1Button)
		{
			getGameLayer()->getHudLayer()->item1Button->setCD(5000);
			getGameLayer()->getHudLayer()->item1Button->_isColdChanged = true;
		}
		break;
	case GearType::Gear08:
		if (getMaxHP() > 6000)
			setMaxHPValue(getMaxHP() - 6000);
		if (getHP() > getMaxHP())
			setHPValue(getMaxHP());
		hasArmor = false;
		break;
	case GearType::Gear09:
		if (getMaxHP() > 4000)
			setMaxHPValue(getMaxHP() - 4000);
		if (getHP() > getMaxHP())
			setHPValue(getMaxHP());
		gearRecoverValue = (gearRecoverValue >= 1500 ? gearRecoverValue - 1500 : 0);
		break;
	case GearType::Gear10:
		if (getWalkSpeed() > 40)
			setWalkSpeed(getWalkSpeed() - 40);
		if (hasTempAttackValue1())
			setTempAttackValue1(getTempAttackValue1() - 120);
		setNAttackValue(getNAttackValue() - 120);
		break;
	case GearType::Gear11:
		gearCKRValue = (gearCKRValue >= 15 ? gearCKRValue - 15 : 0);
		setSAttackValue1(getSAttackValue1() - 200);
		setSAttackValue2(getSAttackValue2() - 200);
		setSAttackValue3(getSAttackValue3() - 200);
		break;
	case GearType::Gear12:
		_isCanGear12 = false;
		unschedule(schedule_selector(CharacterBase::enableGear12));
		break;
	case GearType::Gear13:
		_hasVenomGourd = false;
		break;
	case GearType::Gear14:
		_hasYouthBodysuit = false;
		if (getWalkSpeed() > 40)
			setWalkSpeed(getWalkSpeed() - 40);
		break;
	default:
		break;
	}

	if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
	{
		getGameLayer()->getHudLayer()->updateGears();
	}

	return true;
}

void CharacterBase::useGear(GearType type)
{
	if (_isControlled)
		return;

	extern GameMode s_GameMode;
	const bool noCooldown = (s_GameMode == GameMode::Training && isPlayer());

	if (type == GearType::Gear00)
	{
		if (_state == State::NATTACK ||
			_state == State::WALK ||
			_state == State::IDLE)
		{
			if (!_isGear00SpeedUp)
			{
				_isGear00SpeedUp = true;
				setWalkSpeed(getWalkSpeed() + 96);

				_isCanGear00 = noCooldown;

				_speedItemEffect = Effect::create("speedUp", this);
				if (_speedItemEffect)
					addChild(_speedItemEffect);

				if (!noCooldown)
					scheduleOnce(schedule_selector(CharacterBase::enableGear00), 15.0f);
				if (isPlayer() || getGroup() == getGameLayer()->currentPlayer->getGroup())
					setOpacity(150);
				else
					setVisible(false);

				if (_hpBar)
					_hpBar->setVisible(false);
				if (_shadow)
					_shadow->setVisible(false);

				_isVisable = false;

				setSound("Audio/Effect/suzou_effect.ogg");
				schedule(schedule_selector(CharacterBase::disableGear1), 3.0f);
				upsertActiveBuff("gear00", "gear_00.png", 6.0f, true,
								 "SPD+", "Ninja Boots: Stealth 3s & +96 Move Speed for 6s.", BuffCategory::SpeedUp);
				if (isPlayer() && _isAI && getGameLayer() && getGameLayer()->getHudLayer())
					getGameLayer()->getHudLayer()->notifyGearUsed(GearType::Gear00);
			}
		}
	}
	else if (type == GearType::Gear03)
	{
		_isCanGear03 = noCooldown;
		setMon("Traps");
		if (!noCooldown)
			scheduleOnce(schedule_selector(CharacterBase::enableGear03), 15.0f);
		if (isPlayer() && _isAI && getGameLayer() && getGameLayer()->getHudLayer())
			getGameLayer()->getHudLayer()->notifyGearUsed(GearType::Gear03);
	}
	else if (type == GearType::Gear06)
	{
		_isCanGear06 = noCooldown;
		if (!noCooldown)
			scheduleOnce(schedule_selector(CharacterBase::enableGear06), 15.0f);
		if (isPlayer() && _isAI && getGameLayer() && getGameLayer()->getHudLayer())
			getGameLayer()->getHudLayer()->notifyGearUsed(GearType::Gear06);

		if (!_isInvincible && !_isArmored)
		{
			if (_state == State::IDLE ||
				_state == State::WALK ||
				_state == State::FLOAT ||
				_state == State::AIRHURT ||
				_state == State::HURT ||
				_state == State::KNOCKDOWN)
			{
				if (_isSticking)
				{
					_isSticking = false;
				}
				if (_state == State::FLOAT ||
					_state == State::AIRHURT)
				{
					setPositionY(_originY);
					_originY = 0;
					getGameLayer()->reorderChild(this, -getPositionY());
				}

				idle();

				setSkillEffect("tishen");
				scheduleOnce(schedule_selector(CharacterBase::disableGear2), 1.0f);
				setSound("Audio/Effect/poof2.ogg");

				if (isPlayer() || getGroup() == getGameLayer()->currentPlayer->getGroup())
					setOpacity(150);
				else
					setVisible(false);

				if (_hpBar)
					_hpBar->setVisible(false);
				if (_shadow)
					_shadow->setVisible(false);

				_isVisable = false;
			}
		}
	}
	else if (type == GearType::Gear12)
	{
		_isCanGear12 = noCooldown;
		if (!noCooldown)
			scheduleOnce(schedule_selector(CharacterBase::enableGear12), 15.0f);
		if (isPlayer() && _isAI && getGameLayer() && getGameLayer()->getHudLayer())
			getGameLayer()->getHudLayer()->notifyGearUsed(GearType::Gear12);

		if (_state == State::IDLE || _state == State::WALK || _state == State::NATTACK ||
			_state == State::HURT || _state == State::KNOCKDOWN)
		{
			if (_state != State::IDLE && _state != State::WALK)
				idle();

			const float dist = 160.0f;
			float minX = 16.0f, maxX = getGameLayer()->currentMap->getMapSize().width * getGameLayer()->currentMap->getTileSize().width - 16.0f;
			if (GameLayer::isSingleScreenMode())
				GameLayer::getArenaBoundsX(getGameLayer(), minX, maxX);
			float nx = clampf(getPositionX() + (_isFlipped ? -dist : dist), minX, maxX);
			setSkillEffect("tishen");
			setPositionX(nx);
			setSound("Audio/Effect/poof2.ogg");
			_isInvincible = true;
			unschedule(schedule_selector(CharacterBase::endGear12Invincible));
			scheduleOnce(schedule_selector(CharacterBase::endGear12Invincible), 0.35f);
			upsertActiveBuff("gear12", "gear_12.png", 0.35f, true,
							 "INV", "Flying Raijin Seal: flicker forward invincible & -5s fastest skill CD.", BuffCategory::DefenseUp);

			if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
				getGameLayer()->getHudLayer()->reduceClosestSkillCD(5000);
		}
	}
}

void CharacterBase::disableGear1(float dt)
{
	if (!_isVisable && _state != State::HURT)
	{
		setOpacity(255);
		setVisible(true);
		_isVisable = true;

		if (_hpBar)
			_hpBar->setVisible(true);
		if (_shadow)
			_shadow->setVisible(true);
	}
	else
	{
		unschedule(schedule_selector(CharacterBase::disableGear1));
		if (_isGear00SpeedUp)
		{
			_isGear00SpeedUp = false;
			setWalkSpeed(getWalkSpeed() > 96 ? getWalkSpeed() - 96 : _originSpeed);
		}
		removeActiveBuff("gear00");
	}
}

void CharacterBase::disableGear2(float dt)
{
	setOpacity(255);
	setVisible(true);
	_isVisable = true;

	if (_hpBar)
		_hpBar->setVisible(true);
	if (_shadow)
		_shadow->setVisible(true);
}

void CharacterBase::disableGear3(float dt)
{
}

void CharacterBase::enableGear00(float dt)
{
	_isCanGear00 = true;
}

void CharacterBase::enableGear03(float dt)
{
	_isCanGear03 = true;
}

void CharacterBase::enableGear06(float dt)
{
	_isCanGear06 = true;
}

void CharacterBase::enableGear12(float dt)
{
	_isCanGear12 = true;
}

void CharacterBase::endGear12Invincible(float dt)
{
	_isInvincible = false;
	removeActiveBuff("gear12");
}

void CharacterBase::addCoin(uint32_t num)
{
	setCoin(getCoin() + num);
}

void CharacterBase::minusCoin(uint32_t num)
{
	if (getCoin() > num)
		setCoin(getCoin() - num);
	else
		setCoin(0);
}

void CharacterBase::setRestore(float dt)
{
	if (_state == State::DEAD || !isInBaseHealZone() || getHpPercent() >= 1.0f)
	{
		_isRestoreScheduled = false;
		unschedule(schedule_selector(CharacterBase::setRestore));
		if (getHpPercent() >= 1.0f && _aiHealState == AIHealState::Healing)
		{
			_aiHealState = AIHealState::Normal;
			_isHealing = false;
		}
		return;
	}

	if (_hpBar)
	{
		uint32_t healAmount = 800;
		auto *gl = getGameLayer();
		if (gl && gl->hasTowersForGroup(getGroup()) && gl->getTowerCount(getGroup()) == 1)
		{
			healAmount = 2000;
		}
		increaseHpAndUpdateUI(healAmount);
		CCLOG("[NARSEN_HEAL] setRestore %s (%s) x=%.0f hp=%u/%u heal=%u",
			  getName().c_str(), isKonohaGroup() ? "Konoha" : "Akatsuki",
			  getPositionX(), getHP(), getMaxHP(), healAmount);

		if (!_healItemEffect)
		{
			_healItemEffect = Effect::create("hp_restore", this);
			if (_healItemEffect)
			{
				_healItemEffect->setPosition(Vec2(_isFlipped ? getContentSize().width / 2 + 16 : getContentSize().width / 2 - 16,
												  _height));
				addChild(_healItemEffect);
			}
		}

		if (getHpPercent() >= 1.0f)
		{
			_isRestoreScheduled = false;
			unschedule(schedule_selector(CharacterBase::setRestore));
			if (_aiHealState == AIHealState::Healing)
			{
				_aiHealState = AIHealState::Normal;
				_isHealing = false;
			}
		}
	}
}

void CharacterBase::setRestore2(float dt)
{
	// Only enforce enemy spawn-fountain hazard; global passive idle regen was removed so Base
	// healing is handled exclusively by setRestore() inside the friendly Base Heal Zone.
	if (_hpBar && getGameLayer() && getGameLayer()->currentMap)
	{
		float tileW = getGameLayer()->currentMap->getTileSize().width;
		float mapW = getGameLayer()->currentMap->getMapSize().width * tileW;
		bool isZone = false;
		if (isAkatsukiGroup() && getPositionX() <= tileW * 2)
			isZone = true;
		else if (isKonohaGroup() && getPositionX() >= mapW - tileW * 2)
			isZone = true;

		if (isZone)
			setHPValue(getHP() > 1000 ? getHP() - 1000 : 100);
	}
}

void CharacterBase::disableEffect()
{
	if (_healItemEffect)
	{
		_healItemEffect->removeFromParent();
		_healItemEffect = nullptr;
	}

	if (_speedItemEffect)
	{
		_speedItemEffect->removeFromParent();
		_speedItemEffect = nullptr;
	}
}

void CharacterBase::setSound(const string &file)
{
	if (nswos::options::isVoiceEnabled())
	{
		bool _isPlayable = false;
		if (isPlayer() ||
			abs((getPosition() - getGameLayer()->currentPlayer->getPosition()).x) < winSize.width / 2)
		{
			_isPlayable = true;
		}
		if (getGameLayer()->controlChar)
		{
			if (abs((getPosition() - getGameLayer()->controlChar->getPosition()).x) < winSize.width / 2)
			{
				_isPlayable = true;
			}
		}

		if (_isPlayable)
		{
			if (FileUtils::sharedFileUtils()->isFileExist(file.c_str()))
			{
				SimpleAudioEngine::sharedEngine()->playEffect(file.c_str());
			}
			else
			{
				Diagnostics::logMissingAudio(getName().c_str(), file.c_str());
			}
		}
	}
}

void CharacterBase::setDSound(const string &file)
{
	if (nswos::options::isVoiceEnabled())
	{
		bool _isPlayable = false;
		if (isPlayer() ||
			abs((getPosition() - getGameLayer()->currentPlayer->getPosition()).x) < winSize.width / 2)
		{
			_isPlayable = true;
		}
		if (getGameLayer()->controlChar)
		{
			if (abs((getPosition() - getGameLayer()->controlChar->getPosition()).x) < winSize.width / 2)
			{
				_isPlayable = true;
			}
		}

		if (_isPlayable && _isHitOne)
		{
			if (FileUtils::sharedFileUtils()->isFileExist(file.c_str()))
			{
				SimpleAudioEngine::sharedEngine()->playEffect(file.c_str());
			}
			else
			{
				Diagnostics::logMissingAudio(getName().c_str(), file.c_str());
			}
		}
	}
}

void CharacterBase::setRandomSound(const string &files)
{
	std::vector<string> options;
	size_t start = 0;
	string baseDir = "";
	while (start < files.size())
	{
		size_t comma = files.find(',', start);
		string item = (comma == string::npos) ? files.substr(start) : files.substr(start, comma - start);
		if (!item.empty())
		{
			size_t lastSlash = item.rfind('/');
			if (lastSlash != string::npos)
			{
				baseDir = item.substr(0, lastSlash + 1);
				options.push_back(item);
			}
			else if (!baseDir.empty())
			{
				options.push_back(baseDir + item);
			}
			else
			{
				options.push_back(item);
			}
		}
		if (comma == string::npos)
			break;
		start = comma + 1;
	}
	if (!options.empty())
		setSound(options[rand() % options.size()]);
}

void CharacterBase::setAttackBox(const string &effectType)
{
	const size_t comma = effectType.find(',');
	_effectType = (comma != string::npos) ? effectType.substr(0, comma) : effectType;

	if (_state == State::HURT)
	{
		if (getName() == HeroEnum::Sasuke ||
			getName() == HeroEnum::NarakaPath)
		{
			if (!isOnlineClientPuppet())
				increaseHpAndUpdateUI(260);

			if (isPlayer() && !isOnlineClientPuppet())
			{
				getGameLayer()->setHPLose(getHpPercent());
			}

			_attackType = _spcAttackType1;
			_attackValue = getSpcAttackValue1();
			_attackRangeX = _spcAttackRangeX1;
			_attackRangeY = _spcAttackRangeY1;
		}
	}

	if (!isOnlineClientPuppet())
		CCNotificationCenter::sharedNotificationCenter()->postNotification("acceptAttack", this);

	if (isPlayer())
	{
		if ((_state == State::OATTACK || _state == State::O2ATTACK) && _isHitOne == true && !getGameLayer()->_isShacking)
		{
			getGameLayer()->_isShacking = true;
			Scene *f = Director::sharedDirector()->getRunningScene();
			auto call = CallFunc::create(std::bind(&CharacterBase::disableShack, this));
			f->runAction(newSequence(CCShake::create(0.05f, 12), call));
		}
	}
	if ((!isOnlineClientPuppet() || isPlayer()) && isHumanPlayer() && _isAttackButtonRelease && _state == State::NATTACK && !_isOnlySkillLocked && !_isAI && canCancelNAttackOnRelease())
	{
		idle();
		return;
	}
}

void CharacterBase::getSticker(float dt)
{
	for (auto hero : getGameLayer()->_CharacterArray)
	{
		CharacterBase *tempSticker = nullptr;
		if (hero->_sticker)
		{
			tempSticker = hero->_sticker;
		}
		if (tempSticker && tempSticker->getName() == getName() && hero->_isSticking)
		{
			return;
		}
	}

	unschedule(schedule_selector(CharacterBase::getSticker));
	dealloc();
}

void CharacterBase::disableShack()
{
	getGameLayer()->_isShacking = false;
	if (isTower())
	{
		_isHitOne = false;
	}
}

void CharacterBase::setMove(int moveLength)
{
	if (getKnockLength())
	{
		if (getKnockLength() == 1)
			return;

		moveLength = getKnockLength();
	}

	float wallMinX = 0.0f, wallMaxX = 0.0f;
	getUnitWallX(getGameLayer(), wallMinX, wallMaxX);
	if (GameLayer::isSingleScreenMode() ||
		(getPositionX() > wallMinX && getPositionX() < wallMaxX))
	{
		ActionInterval *mv;
		if (_state == State::HURT)
		{
			if (!_knockDirection)
				mv = MoveBy::create(0.1f, Vec2(_hurtFromRight ? -moveLength : moveLength, 0));
			else
				mv = MoveBy::create(0.1f, Vec2(_knockDirection ? -moveLength : moveLength, 0));
			runAction(mv);
		}
		else
		{
			mv = MoveBy::create(0.1f, Vec2(_isFlipped ? -moveLength : moveLength, 0));
			runAction(mv);
		}
	}
}

void CharacterBase::setJump(bool jumpDirection)
{
	if (_state != State::FLOAT &&
		_state != State::AIRHURT &&
		_state != State::HURT &&
		_state != State::DEAD)
	{
		_state = State::JUMP;

		float posX = getPositionX();
		float posY = getPositionY();
		_originY = posY;

		if (jumpDirection) // Jump forward
		{
			_jumpUPAction = JumpTo::create(0.8f, Vec2(posX + (_isFlipped ? -64 : 64), posY), 64, 1);
		}
		else // Jump back
		{
			_jumpUPAction = JumpTo::create(0.8f, Vec2(posX + (_isFlipped ? 64 : -64), posY), 64, 1);
		}

		runAction(_jumpUPAction);
	}
}

void CharacterBase::setCharge(int moveLength)
{
	float wallMinX = 0.0f, wallMaxX = 0.0f;
	getUnitWallX(getGameLayer(), wallMinX, wallMaxX);
	const float dx = _isFlipped ? -moveLength * kSpeedBase : moveLength * kSpeedBase;
	if ((getPositionX() <= wallMinX && dx < 0) ||
		(getPositionX() >= wallMaxX && dx > 0))
	{
		return;
	}
	else
	{
		_moveAction = MoveBy::create(0.1f, Vec2(dx, 0));
		runAction(_moveAction);
	}
}

// without getCollider
void CharacterBase::setChargeB(int moveLength)
{
	float wallMinX = 0.0f, wallMaxX = 0.0f;
	getUnitWallX(getGameLayer(), wallMinX, wallMaxX);
	const float dx = _isFlipped ? -moveLength * kSpeedBase : moveLength * kSpeedBase;
	if ((getPositionX() <= wallMinX && dx < 0) ||
		(getPositionX() >= wallMaxX && dx > 0))
	{
		return;
	}
	else
	{
		float delay = (_state == State::OATTACK || _state == State::O2ATTACK)
						  ? 0.4f
						  : 0.1f;
		_moveAction = MoveBy::create(delay, Vec2(dx, 0));
		runAction(_moveAction);
	}
}

void CharacterBase::setSlideL(const string &param)
{
	float wallMinX = 0.0f, wallMaxX = 0.0f;
	getUnitWallX(getGameLayer(), wallMinX, wallMaxX);
	int moveLength = std::atoi(param.c_str());
	const float dx = _isFlipped ? -moveLength * kSpeedBase : moveLength * kSpeedBase;
	if ((getPositionX() <= wallMinX && dx < 0) ||
		(getPositionX() >= wallMaxX && dx > 0))
	{
		return;
	}
	float duration = 0.2f;
	const size_t comma = param.find(',');
	if (comma != string::npos)
	{
		float parsed = static_cast<float>(std::atof(param.c_str() + comma + 1));
		if (parsed > 0.01f)
			duration = parsed;
	}
	_moveAction = MoveBy::create(duration, Vec2(_isFlipped ? -moveLength * kSpeedBase : moveLength * kSpeedBase, 0));
	runAction(_moveAction);
}

void CharacterBase::setCommand(const string &cmd)
{
	CommandSystem::invoke(cmd, this);
}

static void describeActiveBuff(const std::string &key,
							   const std::string &heroName,
							   int skillUpValue,
							   std::string &outTag,
							   std::string &outDetail,
							   BuffCategory &outCategory)
{
	if (!outTag.empty() && !outDetail.empty())
		return;

	auto assign = [&](const char *tag, const std::string &desc, BuffCategory cat) {
		if (outTag.empty()) outTag = tag;
		if (outDetail.empty()) outDetail = desc;
		outCategory = cat;
	};

	if (key == "hBuff" || key == "GroupHeal")
	{
		assign("HEAL", "Regenerates HP every second.", BuffCategory::Heal);
	}
	else if (key == "hsBuff" && (heroName == HeroEnum::Neji || heroName == HeroEnum::Hizashi))
	{
		assign("DEF+", skillUpValue > 0
			? format("Skill DMG +{} & Super Armor active.", skillUpValue)
			: "Skill DMG Boost & Super Armor active.", BuffCategory::DefenseUp);
	}
	else if (key == "sBuff" || key == "rsBuff" || key == "hsBuff" || key == "dcBuff")
	{
		assign("SKL+", skillUpValue > 0
			? format("Skill 1-3 Damage increased by +{}.", skillUpValue)
			: "Skill Damage boosted for duration.", BuffCategory::AttackUp);
	}
	else if (key == "cBuff")
	{
		if (heroName == HeroEnum::Lee || heroName == HeroEnum::RockLee)
			assign("GATE+", "Eight Gates: Basic Attack & Move Speed boosted.", BuffCategory::SpeedUp);
		else if (heroName == HeroEnum::Kankuro || HeroEnum::isGuardianMaster(heroName))
			assign("STANCE", "Puppet Stance: Ranged basic attacks active.", BuffCategory::Special);
		else if (heroName == HeroEnum::Tsunade)
			assign("PWR+", "Chakra Strength: Basic Attacks heavily boosted.", BuffCategory::AttackUp);
		else if (heroName == HeroEnum::NarutoKuramaLink)
			assign("KURAMA", "Kurama Mode: Super Armor, ATK+ & Beast Claws.", BuffCategory::AttackUp);
		else
			assign("ATK+", "Basic Attack combo & power enhanced.", BuffCategory::AttackUp);
	}
	else if (key == "nAttackEX" || key == "gBuff")
	{
		assign("ATK+", "Empowers Basic Attack range & damage.", BuffCategory::AttackUp);
	}
	else if (key == "tBuff")
	{
		assign("FORM+", "Battle Form active: boosted stats & attacks.", BuffCategory::AttackUp);
	}
	else if (key == "stBuff")
	{
		assign("HIDE", "Stealth: Invisible to enemies until attacking.", BuffCategory::Stealth);
	}
	else if (key == "GroupBuff" || key.rfind("ally_", 0) == 0)
	{
		std::string sourceHero = (key.rfind("ally_", 0) == 0) ? key.substr(5) : heroName;
		assign("TEAM+", format("Allied aura buff from {}.", sourceHero), BuffCategory::AttackUp);
	}
	else
	{
		assign("BUFF+", "Active combat enhancement.", BuffCategory::Special);
	}
}

void CharacterBase::upsertActiveBuff(const std::string &key, const std::string &iconFrame, float duration, bool timed,
									 const std::string &shortTag, const std::string &detail, BuffCategory category)
{
	if (key.empty())
		return;

	std::string resolvedTag = shortTag;
	std::string resolvedDetail = detail;
	BuffCategory resolvedCat = category;
	if (resolvedTag.empty() || resolvedDetail.empty())
		describeActiveBuff(key, getName(), _skillUPBuffValue, resolvedTag, resolvedDetail, resolvedCat);

	for (auto &b : _activeBuffs)
	{
		if (b.key == key)
		{
			if (!iconFrame.empty())
				b.iconFrame = iconFrame;
			b.duration = duration;
			b.remaining = duration;
			b.timed = timed;
			b.shortTag = resolvedTag;
			b.detail = resolvedDetail;
			b.category = resolvedCat;
			_buffsDirty = true;
			if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
				getGameLayer()->getHudLayer()->refreshBuffIndicators();
			return;
		}
	}

	ActiveBuff entry;
	entry.key = key;
	entry.iconFrame = iconFrame;
	entry.duration = duration;
	entry.remaining = duration;
	entry.timed = timed;
	entry.shortTag = std::move(resolvedTag);
	entry.detail = std::move(resolvedDetail);
	entry.category = resolvedCat;
	_activeBuffs.push_back(std::move(entry));
	_buffsDirty = true;

	if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
		getGameLayer()->getHudLayer()->refreshBuffIndicators();
}

void CharacterBase::removeActiveBuff(const std::string &key)
{
	if (_activeBuffs.empty())
		return;

	const size_t before = _activeBuffs.size();
	std::erase_if(_activeBuffs, [&key](const ActiveBuff &b) { return b.key == key; });
	if (_activeBuffs.size() != before)
	{
		_buffsDirty = false;
		if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
			getGameLayer()->getHudLayer()->refreshBuffIndicators();
	}
}

void CharacterBase::clearActiveBuffs()
{
	if (_activeBuffs.empty())
		return;
	_activeBuffs.clear();
	_buffsDirty = false;
	if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
		getGameLayer()->getHudLayer()->refreshBuffIndicators();
}

std::string CharacterBase::resolveBuffIconFrame(int skillSlot) const
{
	const CharacterBase *caster = _master ? _master : this;
	std::string casterName = caster->_name;
	if (casterName == HeroEnum::SasukeImmortal)
		casterName = HeroEnum::ImmortalSasuke;

	int slot = skillSlot;
	if (slot <= 0)
		slot = _currentActionSlot > 0 ? _currentActionSlot : (_masterSkillSlot > 0 ? _masterSkillSlot : caster->_currentActionSlot);

	if (slot >= 1 && slot <= 5)
	{
		std::string frameName = format("{}_skill{}.png", casterName, slot);
		if (getSpriteFrame(frameName))
			return frameName;
	}

	for (int s = 1; s <= 5; ++s)
	{
		std::string frameName = format("{}_skill{}.png", casterName, s);
		if (getSpriteFrame(frameName))
			return frameName;
	}

	// no skill icons (summons, towers...): the caster's HasSlain portrait, else no icon at all
	const std::string slainFrame = casterName + "_buff_slain.png";
	if (!getSpriteFrame(slainFrame))
		addSingleSprite("UI/NSWOS/hero/slain/" + casterName + ".png", slainFrame);
	return getSpriteFrame(slainFrame) ? slainFrame : std::string();
}

void CharacterBase::setBuff(int buffValue)
{
	float buffStayTime = _attackRangeY;

	if (_attackType == "hBuff")
	{
		_healBuffValue = buffValue;
		schedule(schedule_selector(CharacterBase::healBuff), 1);
		setBuffEffect("hBuff");
	}
	else if (_attackType == "sBuff" ||
			 _attackType == "rsBuff" ||
			 _attackType == "hsBuff" ||
			 _attackType == "dcBuff")
	{
		_skillUPBuffValue = buffValue;
		scheduleOnce(schedule_selector(CharacterBase::disableBuff), buffStayTime);
		setBuffEffect(_attackType);

		setSAttackValue1(getSAttackValue1() + _skillUPBuffValue);
		setSAttackValue2(getSAttackValue2() + _skillUPBuffValue);
		setSAttackValue3(getSAttackValue3() + _skillUPBuffValue);

		if (_attackType == "hsBuff")
		{
			for (auto hero : getGameLayer()->_CharacterArray)
			{
				if (getGroup() != hero->getGroup() && hero->isPlayerOrCom() && hero->_state != State::HURT && hero->_state != State::DEAD)
				{
					float distanceX = (hero->getPosition() - getPosition()).x;
					if (distanceX < kAttackRange)
					{
						if (!hero->_isVisable)
						{
							if (hero->getName() == HeroEnum::Konan ||
								hero->getName() == HeroEnum::Deidara)
							{
								hero->unschedule(schedule_selector(CharacterBase::disableBuff));
							}

							hero->setOpacity(255);
							hero->setVisible(true);
							hero->_isVisable = true;

							if (hero->_hpBar)
								hero->_hpBar->setVisible(true);
							if (hero->_shadow)
								hero->_shadow->setVisible(true);
						}
					}
				}
			}
			if (getName() == HeroEnum::Neji || getName() == HeroEnum::Hizashi)
			{
				_isArmored = true;
			}
		}
	}
	else if (_attackType == "cBuff")
	{
		_skillChangeBuffValue = buffValue;

		if (getName() == HeroEnum::Shino ||
			getName() == HeroEnum::Sai ||
			getName() == HeroEnum::Deidara)
		{
			if (_skillChangeBuffValue == 17)
			{
				scheduleOnce(schedule_selector(CharacterBase::resumeAction), buffStayTime);
			}
			else if (_skillChangeBuffValue == 18)
			{
				unschedule(schedule_selector(CharacterBase::resumeAction));
				setNAttackAction(createAnimation(nattackArray, 10, false, true));
				scheduleOnce(schedule_selector(CharacterBase::resumeAction), buffStayTime);
			}
		}
		else if (getName() == HeroEnum::Kiba || getName() == HeroEnum::OugaYatsume)
		{
			// rider + summoned beast (Kiba/Akamaru, OugaYatsume/OugaYatsumeDog): buff 17 is the
			// dismount, which lasts until the beast dies (setActionResume), only 18 is timed
			if (_skillChangeBuffValue == 18)
			{
				scheduleOnce(schedule_selector(CharacterBase::resumeAction), buffStayTime);
			}
		}
		else if ((getName() == HeroEnum::ImmortalSasuke ||
				  getName() == HeroEnum::Sasuke ||
				  getName() == HeroEnum::ShindenSasuke ||
				  getName() == HeroEnum::Kakashi) &&
				 _skillChangeBuffValue == 18)
		{
			unschedule(schedule_selector(CharacterBase::resumeAction));
			unschedule(schedule_selector(CharacterBase::disableBuff));

			_isTaunt = false;
			setHurtAction(createAnimation(hurtArray, 10, false, true));
			disableBuff(0);

			scheduleOnce(schedule_selector(CharacterBase::resumeAction), buffStayTime);
		}
		else if (isHiraishinUser())
		{
			if (_skillChangeBuffValue == 18)
			{
				scheduleOnce(schedule_selector(CharacterBase::resumeAction), buffStayTime);
			}
		}
		else
		{
			if (isNotGuardian() &&
				getName() != HeroEnum::Kankuro &&
				!HeroEnum::isGuardianMaster(getName()) &&
				getName() != HeroEnum::Hiruzen &&
				getName() != HeroEnum::Suigetsu &&
				getName() != HeroEnum::Zetsu &&
				getName() != HeroEnum::Jugo &&
				!KugutsuEnum::isGuardianCompanion(getName()) &&
				getName() != HeroEnum::Lee &&
				getName() != HeroEnum::RockLee)
			{
				unschedule(schedule_selector(CharacterBase::resumeAction));
				scheduleOnce(schedule_selector(CharacterBase::resumeAction), buffStayTime);
			}
		}

		changeAction();
	}
	else if (_attackType == "tBuff")
	{
		_skillChangeBuffValue = buffValue;
		scheduleOnce(schedule_selector(CharacterBase::resumeAction), buffStayTime);
		scheduleOnce(schedule_selector(CharacterBase::disableBuff), buffStayTime);
		setBuffEffect(_attackType);

		changeAction();
	}
	else if (_attackType == "nAttackEX")
	{
		_skillChangeBuffValue = buffValue;
		changeAction();
	}
	else if (buffValue == 19 && _skillChangeBuffValue)
	{
		_skillChangeBuffValue = buffValue;
		changeAction();
	}
	else if (_attackType == "gBuff")
	{
		_skillChangeBuffValue = buffValue;
		changeAction2();
	}
	else if (_attackType == "stBuff")
	{
		if (isPlayer() || getGroup() == getGameLayer()->currentPlayer->getGroup())
			setOpacity(150);
		else
			setVisible(false);

		if (_hpBar)
			_hpBar->setVisible(false);

		if (_shadow)
			_shadow->setVisible(false);

		_isVisable = false;
		scheduleOnce(schedule_selector(CharacterBase::disableBuff), buffStayTime);
	}
	else if (_attackType == "GroupHeal" ||
			 _attackType == "GroupBuff")
	{
		if (_healBuffValue)
			_healBuffValue += buffValue;
		else
			_healBuffValue = buffValue;

		schedule(schedule_selector(CharacterBase::healBuff), 1);
	}

	if (isPlayer() || (_attackType == "GroupHeal" || _attackType == "GroupBuff"))
	{
		float displayDuration = buffStayTime;
		bool isTimed = buffStayTime > 0.0f;
		if (getName() == HeroEnum::Jugo && _attackType == "cBuff")
		{
			isTimed = false;
		}
		else if (_attackType == "hBuff" || _attackType == "GroupHeal" || _attackType == "GroupBuff")
		{
			displayDuration = (buffStayTime > 0.0f) ? buffStayTime : ((getName() == HeroEnum::Tsunade) ? 15.0f : 10.0f);
			isTimed = true;
		}
		if (isPlayer())
		{
			upsertActiveBuff(_attackType, resolveBuffIconFrame(), displayDuration, isTimed);
		}
	}
}

void CharacterBase::setBuffEffect(const string &type)
{
	if (_skillBuffEffect)
	{
		_skillBuffEffect->removeFromParent();
		_skillBuffEffect = nullptr;
	}

	if (_healBuffEffect)
	{
		_healBuffEffect->removeFromParent();
		_healBuffEffect = nullptr;
	}

	if (type == "hBuff")
	{
		_healBuffEffect = Effect::create(type, this);
		if (_healBuffEffect)
			addChild(_healBuffEffect);
	}
	else if (type == "hsBuff")
	{
		_skillBuffEffect = Effect::create(type, this);
		if (_skillBuffEffect)
		{
			_skillBuffEffect->setPositionY(14);
			addChild(_skillBuffEffect);
		}
	}
	else if (type == "tBuff" ||
			 type == "dcBuff" ||
			 type == "jdBuff" ||
			 type == "bmBuff")
	{
		_skillBuffEffect = Effect::create(type, this);
		if (_skillBuffEffect)
			addChild(_skillBuffEffect);
	}
	else if (type == "dhBuff")
	{
		_dehealBuffEffect = Effect::create(type, this);
		if (_dehealBuffEffect)
			addChild(_dehealBuffEffect);
	}
	else if (type == "sBuff")
	{
		_skillBuffEffect = Effect::create(type, this);
		if (_skillBuffEffect)
			addChild(_skillBuffEffect);
	}
}

void CharacterBase::removeBuffEffect(const string &type)
{
	if (type == "hBuff" && _healBuffEffect)
	{
		_healBuffEffect->removeFromParent();
		_healBuffEffect = nullptr;
		removeActiveBuff("hBuff");
	}
	else if (type == "sBuff" && _skillBuffEffect)
	{
		_skillBuffEffect->removeFromParent();
		_skillBuffEffect = nullptr;
		removeActiveBuff("sBuff");
		removeActiveBuff("rsBuff");
		removeActiveBuff("hsBuff");
		removeActiveBuff("dcBuff");
		removeActiveBuff("tBuff");
	}
	else if (type == "dhBuff" && _dehealBuffEffect)
	{
		_dehealBuffEffect->removeFromParent();
		_dehealBuffEffect = nullptr;
	}

	else if (type == "all")
	{
		if (_healBuffEffect)
		{
			_healBuffEffect->removeFromParent();
			_healBuffEffect = nullptr;
			_healBuffValue = 0;
			_buffStartTime = 0;
		}
		if (_powerBuffEffect)
		{
			_powerBuffEffect->removeFromParent();
			_powerBuffEffect = nullptr;
		}
		if (_skillBuffEffect)
		{
			_skillBuffEffect->removeFromParent();
			_skillBuffEffect = nullptr;
		}
		if (_dehealBuffEffect)
		{
			_dehealBuffEffect->removeFromParent();
			_dehealBuffValue = 0;
			_dehealBuffEffect = nullptr;
			_debuffStartTime = 0;
			_debuffDurationMs = 10000.0f;
			_burnAttackerId = -1;
		}
	}
}

void CharacterBase::disableBuff(float dt)
{
	if (_skillUPBuffValue)
	{
		setSAttackValue1(getSAttackValue1() - _skillUPBuffValue);
		setSAttackValue2(getSAttackValue2() - _skillUPBuffValue);
		setSAttackValue3(getSAttackValue3() - _skillUPBuffValue);
		_skillUPBuffValue = 0;

		if (getName() == HeroEnum::Neji || getName() == HeroEnum::Hizashi)
		{
			_isArmored = false;
		}
		removeBuffEffect("sBuff");
	}
	else if (_skillBuffEffect)
	{
		removeBuffEffect("sBuff");
	}
	else if (!_isVisable && _state != State::HURT)
	{
		setOpacity(255);
		setVisible(true);
		_isVisable = true;
		removeActiveBuff("stBuff");

		if (_hpBar)
			_hpBar->setVisible(true);
		if (_shadow)
			_shadow->setVisible(true);
	}
	else if (_skillChangeBuffValue && getName() == HeroEnum::Tobi)
	{
		setOpacity(255);
	}
}

void CharacterBase::disableDebuff(float dt)
{
	if ((getName() == HeroEnum::ImmortalSasuke ||
		 getName() == HeroEnum::Itachi ||
		 getName() == HeroEnum::ShindenSasuke ||
		 getName() == HeroEnum::Kakashi) && _isArmored)
	{
		return;
	}

	if (getWalkSpeed() == 112)
		setWalkSpeed(224);
}

void CharacterBase::healBuff(float dt)
{
	cc_timeval timeVal;
	CCTime::gettimeofdayCocos2d(&timeVal, 0);
	float curTime = timeVal.tv_sec * 1000 + timeVal.tv_usec / 1000;

	if (!_buffStartTime)
	{
		_buffStartTime = curTime;
	}
	int limitTime = 10000;

	if (getName() == HeroEnum::Tsunade)
	{
		limitTime = 15000;
	}

	if (_buffStartTime && curTime - _buffStartTime >= limitTime)
	{
		unschedule(schedule_selector(CharacterBase::healBuff));
		removeBuffEffect("hBuff");
		_healBuffValue = 0;
		_buffStartTime = 0;
		removeActiveBuff("hBuff");
		removeActiveBuff("GroupHeal");
		removeActiveBuff("GroupBuff");
		return;
	}

	if (getName() == HeroEnum::Karin)
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() == hero->getGroup() && hero->isPlayerOrCom() && hero->_state != State::DEAD)
			{
				float distanceX = (hero->getPosition() - getPosition()).x;
				float atkRangeX = 128 + getContentSize().width / 2;
				if (abs(distanceX) <= atkRangeX &&
					abs(hero->getPositionY() - getPositionY()) <= 128)
				{
					hero->increaseHpAndUpdateUI(_healBuffValue);

					if (hero->isPlayer())
					{
						getGameLayer()->setHPLose(hero->getHpPercent());
						if (hero != this)
						{
							float rem = MAX(1.0f, (limitTime - (curTime - _buffStartTime)) / 1000.0f);
							hero->upsertActiveBuff("ally_" + getName(), resolveBuffIconFrame(), MIN(rem, 1.8f), true);
						}
					}

					if (hero->_isVisable)
					{
						Effect *tmpEffect = Effect::create("Kagura", hero);
						if (tmpEffect)
						{
							if (hero->isPlayer())
							{
								tmpEffect->setOpacity(150);
							}
							tmpEffect->setPosition(Vec2(hero->getContentSize().width / 2, hero->getContentSize().height / 2));
							hero->addChild(tmpEffect);
						}
					}
				}
			}
		}
	}
	else if (HeroEnum::isGuardianMaster(getName()))
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() == hero->getGroup() &&
				hero->isPlayerOrCom() &&
				hero->getName() != getName())
			{
				Vec2 sp = hero->getPosition() - getPosition();
				if (abs(sp.x) <= kAttackRange)
				{
					hero->increaseAllCkrs(_healBuffValue);
					if (hero->isPlayer() && hero != this) // caster already shows its own buff icon
					{
						float rem = MAX(1.0f, (limitTime - (curTime - _buffStartTime)) / 1000.0f);
						hero->upsertActiveBuff("ally_" + getName(), resolveBuffIconFrame(), MIN(rem, 1.8f), true);
					}

					if (hero->_isVisable)
					{
						Effect *tmpEffect = Effect::create("Hupo", hero);
						if (tmpEffect)
						{
							if (hero->isPlayer())
							{
								tmpEffect->setOpacity(150);
							}
							tmpEffect->setPosition(Vec2(hero->getContentSize().width / 2, hero->getContentSize().height / 2 + 6));
							hero->addChild(tmpEffect);
						}
					}
				}
			}
		}
	}
	else if (getName() == SummonEnum::Slug)
	{
		auto list = isAkatsukiGroup()
						? getGameLayer()->_AkatsukiFlogArray
						: getGameLayer()->_KonohaFlogArray;
		for (auto flog : list)
		{
			if (getGroup() == flog->getGroup() && flog->_state != State::DEAD)
			{
				float distanceX = (flog->getPosition() - getPosition()).x;
				float atkRangeX = 128 + getContentSize().width / 2;
				if (abs(distanceX) <= atkRangeX &&
					abs(flog->getPositionY() - getPositionY()) <= 128)
				{
					flog->increaseHpAndUpdateUI(_healBuffValue);
				}
			}
		}
	}
	else if (getName() == HeroEnum::Sakura ||
			 getName() == HeroEnum::Tsunade)
	{
		increaseHpAndUpdateUI(_healBuffValue);
	}
}

void CharacterBase::applyBurn(CharacterBase *attacker, uint32_t dps, float durationSec)
{
	if (!attacker || _state == State::DEAD)
		return;

	_slayer = attacker;
	_burnAttackerId = attacker->getCharId();

	cc_timeval timeVal;
	CCTime::gettimeofdayCocos2d(&timeVal, 0);
	_debuffStartTime = timeVal.tv_sec * 1000 + timeVal.tv_usec / 1000;
	_debuffDurationMs = durationSec * 1000.0f;
	_dehealBuffValue = dps;

	if (!_dehealBuffEffect)
	{
		setBuffEffect("dhBuff");
		schedule(schedule_selector(CharacterBase::dehealBuff), 1);
	}
}

void CharacterBase::dehealBuff(float dt)
{
	if (_state == State::DEAD)
	{
		unschedule(schedule_selector(CharacterBase::dehealBuff));
		return;
	}

	cc_timeval timeVal;
	CCTime::gettimeofdayCocos2d(&timeVal, 0);
	float curTime = timeVal.tv_sec * 1000 + timeVal.tv_usec / 1000;

	if (!_debuffStartTime)
		_debuffStartTime = curTime;

	const float limitMs = _debuffDurationMs > 0.0f ? _debuffDurationMs : 10000.0f;
	if (_debuffStartTime && abs(_debuffStartTime - curTime) > limitMs)
	{
		unschedule(schedule_selector(CharacterBase::dehealBuff));
		setWalkSpeed(_originSpeed);
		removeBuffEffect("dhBuff");
		_dehealBuffValue = 0;
		_debuffStartTime = 0;
		_debuffDurationMs = 10000.0f;
		_burnAttackerId = -1;
		return;
	}

	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (_burnAttackerId != -1)
		{
			if (hero->getCharId() == _burnAttackerId)
			{
				_slayer = hero;
				break;
			}
		}
		else if (hero->getName() == HeroEnum::Asuma)
		{
			_slayer = hero;
		}
	}

	if (getHP() <= _dehealBuffValue)
		setDamage(_slayer, "c_hit", _dehealBuffValue, false);
	else
		setDamage(_slayer, "c_hit", _dehealBuffValue, false);

	if (isPlayer())
	{
		getGameLayer()->setHPLose(getHpPercent());
		getGameLayer()->setCKRLose(false);
		getGameLayer()->setCKRLose(true);
	}
}

// FIXME: Only for Shikamaru's KageHand
void CharacterBase::lostBlood(float dt)
{
	if (lbAttackerId == -1)
		return;

	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (hero->getCharId() == lbAttackerId && hero->getName() == HeroEnum::Shikamaru)
		{
			_slayer = hero;
			lbAttackerId = -1;
		}
	}

	CCAssert(lbAttackerId == -1, "Not found Shikamaru");
	if (lbAttackerId != -1)
		return;

	setDamage(_slayer, "c_hit", lostBloodValue, false);

	if (isPlayer())
	{
		getGameLayer()->setHPLose(getHpPercent());
		getGameLayer()->setCKRLose(false);
		getGameLayer()->setCKRLose(true);
	}
}

void CharacterBase::removeLostBlood(float dt)
{
	lostBloodValue = 0;
	lbAttackerId = -1;
	unschedule(schedule_selector(CharacterBase::lostBlood));
}

void CharacterBase::changeAction()
{
}

void CharacterBase::changeAction2()
{
	if (isHiraishinUser() && skillSPC2Array)
	{
		_attackValue = getSpcAttackValue2();
		setAttackType(getSpcAttack2Type());
		_attackRangeX = _spcAttackRangeX2;
		_attackRangeY = _spcAttackRangeY2;

		setSkill2Action(createAnimation(skillSPC2Array, 10, false, true));
	}
}

// Release catched characters
void CharacterBase::reCatched(float dt)
{
	setVisible(true);
	_isVisable = true;

	if (_shadow)
		_shadow->setVisible(true);
}

void CharacterBase::resumeAction(float dt)
{
	_skillChangeBuffValue = 0;
	removeActiveBuff("cBuff");
	removeActiveBuff("tBuff");
	removeActiveBuff("gBuff");
	removeActiveBuff("nAttackEX");
}

void CharacterBase::setActionResume()
{
}

void CharacterBase::setActionResume2()
{
	if (isHiraishinUser())
	{
		setSkill2Action(createAnimation(skill2Array, 10, false, true));
	}
}

void CharacterBase::getCollider()
{
	schedule(schedule_selector(CharacterBase::stopMove), 0.0f);
}

void CharacterBase::stopMove(float dt)
{
	float wallMinX = 0.0f, wallMaxX = 0.0f;
	getUnitWallX(getGameLayer(), wallMinX, wallMaxX);
	if (getPositionX() <= wallMinX || getPositionX() >= wallMaxX)
	{
		unschedule(schedule_selector(CharacterBase::stopMove));
		getActionManager()->removeAction(_moveAction);
		return;
	}

	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (getGroup() != hero->getGroup() && hero->_isVisable && hero->_state != State::DEAD && hero->_state != State::JUMP && !hero->_isInvincible)
		{
			float distanceX = (hero->getPosition() - getPosition()).x;
			float atkRangeX = _attackRangeX + getContentSize().width / 2;
			if (abs(distanceX) <= atkRangeX &&
				abs(hero->getPositionY() - getPositionY()) <= _attackRangeY)
			{
				unschedule(schedule_selector(CharacterBase::stopMove));
				getActionManager()->removeAction(_moveAction);
				return;
			}
		}
	}
}

void CharacterBase::stopJump(int stopTime)
{
	if (_state == State::JUMP)
	{
		getActionManager()->pauseTarget(this);
		scheduleOnce(schedule_selector(CharacterBase::resumePauseStuff), stopTime / 100.0f);
	}
}

CharacterBase *CharacterBase::getPersistentOwner()
{
	CharacterBase *cur = this;
	for (int depth = 0; depth < 8 && cur; ++depth)
	{
		if (cur->isNotMon() && cur->isNotBullet())
			return cur;
		CharacterBase *next = cur->getSecMaster() ? cur->getSecMaster() : cur->getMaster();
		if (!next || next == cur)
			break;
		cur = next;
	}
	return cur;
}

CharacterBase *CharacterBase::getControllingHero()
{
	CharacterBase *cur = getPersistentOwner();
	for (int depth = 0; depth < 8 && cur; ++depth)
	{
		if (!(cur->isClone() || cur->isSummon() || cur->isKugutsu()))
			break;
		CharacterBase *master = cur->getMaster();
		if (!master || master == cur)
			break;
		cur = master;
	}
	return cur;
}

bool CharacterBase::isOwnedByLocalPlayer()
{
	auto layer = getGameLayer();
	if (!layer || !layer->currentPlayer)
		return false;
	return getControllingHero() == layer->currentPlayer;
}

void CharacterBase::clearDanglingRefs(CharacterBase *deadUnit)
{
	if (!deadUnit)
		return;
	auto layer = getGameLayer();
	if (!layer)
		return;

	auto clear = [deadUnit](CharacterBase *unit) {
		if (!unit || unit == deadUnit)
			return;
		if (unit->_slayer == deadUnit)
			unit->_slayer = nullptr;
		if (unit->_sticker == deadUnit)
			unit->_sticker = nullptr;
		if (unit->getSecMaster() == deadUnit)
			unit->setSecMaster(nullptr);
		if (unit->getMaster() == deadUnit)
			unit->setMaster(nullptr);
		if (unit->_mainTarget && unit->_mainTarget == deadUnit)
			unit->_mainTarget = nullptr;
	};

	for (auto *u : layer->_CharacterArray)
		clear(u);
	for (auto *u : layer->_KonohaFlogArray)
		clear(u);
	for (auto *u : layer->_AkatsukiFlogArray)
		clear(u);
	for (auto *u : layer->_TowerArray)
		clear(u);
	// Mons and bullets are tracked by their caster, not by GameLayer.
	for (auto *u : layer->_CharacterArray)
	{
		if (!u)
			continue;
		for (auto *mo : u->_monsterArray)
			clear(mo);
	}
}

void CharacterBase::setBullet(const string &bulletName)
{
	auto bullet = BulletProvider::create(bulletName);
	bullet->setID(bulletName, Role::Bullet, _group);
	bullet->idle();
	CharacterBase *bulletOwner = _master ? _master : this;
	if (bulletOwner->isMon() || bulletOwner->isBullet())
	{
		CharacterBase *persistent = bulletOwner->getPersistentOwner();
		if (persistent)
			bulletOwner = persistent;
	}
	bullet->_master = bulletOwner;
	bullet->_masterSkillSlot = _currentActionSlot ? _currentActionSlot : _masterSkillSlot;

	if (_isFlipped)
	{
		bullet->setFlipX(true);
		bullet->_isFlipped = true;
	}

	getGameLayer()->addChild(bullet, -getPositionY());
	bullet->onSpawn(this);
}

void CharacterBase::setBulletGroup(float dt)
{
	for (int i = 0; i < 2; i++)
	{
		auto bullet = BulletProvider::create("HugeSRK");
		float rangeX = 0;

		bullet->setID("HugeSRK", Role::Bullet, _group);
		rangeX = 76;

		bullet->_master = _master ? _master : this;
		bullet->setScale(0.8f);

		if (_isFlipped)
		{
			bullet->setFlipX(true);
			bullet->_isFlipped = true;
		}
		if (i == 0)
		{
			Vec2 location = Vec2(getPositionX() + (_isFlipped ? -rangeX : rangeX), getPositionY() + (getHeight() / 2 + 23));
			bullet->setPosition(location);
		}
		else
		{
			Vec2 location = Vec2(getPositionX() + (_isFlipped ? -rangeX : rangeX), getPositionY() + (getHeight() / 2 - 23));
			bullet->setPosition(location);
		}
		getGameLayer()->addChild(bullet, kSkillEffectOrder);
		bullet->idle();
		if (_skillUPBuffValue)
		{
			bullet->setNAttackValue(bullet->getNAttackValue() + _skillUPBuffValue);
		}

		bullet->scheduleOnce(schedule_selector(Bullet::setAttack), 0.5f);
		bullet->setEaseIn(352, 5.0f);
	}
}

Hero *CharacterBase::createClone(int cloneTime)
{
	return nullptr;
}

void CharacterBase::setClone(int cloneTime)
{
	Hero *clone = createClone(cloneTime);
	if (clone == nullptr)
	{
		CCLOG("Current character %s can not create clone", getName().c_str());
		return;
	}

	if (_master)
	{
		clone->setMaster(this);
		clone->setSecMaster(_master);
	}
	else
	{
		clone->setMaster(this);
	}
	clone->_masterSkillSlot = _currentActionSlot ? _currentActionSlot : _masterSkillSlot;

	clone->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32), getPositionY() - 1));

	if ((getName() == HeroEnum::SageNaruto || getName() == HeroEnum::Naruto) ||
		(getName() == HeroEnum::RikudoNaruto && cloneTime == 10))
	{
		clone->setHPValue(getHP(), false);
	}
	else
	{
		clone->setHPValue(getMaxHP(), false);
	}

	clone->setMaxHPValue(getMaxHP(), false);
	clone->_exp = _exp;
	clone->setNAttackValue(getNAttackValue());
	clone->_defense = _defense;
	clone->_level = _level;
	initSummon(clone);
	clone->setHPbar();
	if (clone->_hpBar)
		clone->_hpBar->getHPBAR()->setScaleX(clone->getHpPercent());

	if (getName() == HeroEnum::RikudoNaruto && cloneTime == 9)
	{
		if (clone->_hpBar)
		{
			clone->_hpBar->setPositionY(120);
		}
		clone->setNAttackValue(1060);
	}

	if (hasArmorBroken)
	{
		clone->hasArmorBroken = true;
	}

	if (hasArmor)
	{
		clone->hasArmor = true;
	}

	clone->setFlipX(_isFlipped);
	clone->_isFlipped = _isFlipped;
	clone->setSkillEffect("smk");
	clone->idle();
	getGameLayer()->_CharacterArray.push_back(clone);
	getGameLayer()->addChild(clone, -clone->getPositionY());
	clone->doAI();

	if (cloneTime > 0)
	{
		clone->scheduleOnce(schedule_selector(Hero::removeClone), cloneTime);
	}
}

void CharacterBase::removeClone(float dt)
{
	dead();
}

// `setSpawn <Unit>,<seconds>` — spawn a *named* unit (a Kuchiyose summon that is not the caster's
// own clone template). 0 or missing seconds = stays until killed. Used by PainChikusudo skill05
// (PainChikusudoNaraka + PainDevaPath). The unit XML must be preloaded by
// LoadLayer::perloadCharIMG for the caster. The unit copies the caster's stats like setClone and
// is tracked in the caster's _monsterArray, so it dies with the caster (Hero::dealloc) and a
// recast replaces it instead of stacking. Online: it is a Role::Clone unit with this caster as
// master, so the host mirrors it to joiners through UnitSnap (GameLayer::isOnlineExtraUnit).
void CharacterBase::setSpawnHero(const string &spec)
{
	auto *gameLayer = getGameLayer();
	if (gameLayer == nullptr || _state == State::DEAD)
		return;

	string name = spec;
	int stayTime = 0;

	auto comma = spec.find(',');
	if (comma != string::npos)
	{
		name = spec.substr(0, comma);
		stayTime = atoi(spec.substr(comma + 1).c_str());
	}

	while (!name.empty() && (name.front() == ' ' || name.front() == '\t'))
		name.erase(name.begin());
	while (!name.empty() && (name.back() == ' ' || name.back() == '\t'))
		name.pop_back();

	if (name.empty())
		return;

	replaceSummon(name);

	Hero *spawn = Provider::create(name, Role::Clone, _group);
	if (spawn == nullptr)
	{
		Diagnostics::logUnitError(getName().c_str(), format("setSpawn: unknown unit '{}'", name).c_str());
		return;
	}

	spawn->setMaster(this);
	if (_master)
		spawn->setSecMaster(_master);
	spawn->_masterSkillSlot = _currentActionSlot ? _currentActionSlot : _masterSkillSlot;

	spawn->setPosition(Vec2(getPositionX() + (_isFlipped ? -40 : 40), getPositionY() - 1));
	spawn->setMaxHPValue(getMaxHP(), false);
	spawn->setHPValue(getMaxHP(), false);
	spawn->setNAttackValue(getNAttackValue());
	spawn->_exp = _exp;
	spawn->_defense = _defense;
	spawn->_level = _level;
	if (hasArmorBroken)
		spawn->hasArmorBroken = true;
	if (hasArmor)
		spawn->hasArmor = true;
	initSummon(spawn);
	spawn->setHPbar();
	if (spawn->_hpBar)
		spawn->_hpBar->getHPBAR()->setScaleX(spawn->getHpPercent());
	spawn->setFlipX(_isFlipped);
	spawn->_isFlipped = _isFlipped;
	spawn->setSkillEffect("smk");
	spawn->idle();
	_monsterArray.push_back(spawn);
	gameLayer->_CharacterArray.push_back(spawn);
	gameLayer->addChild(spawn, -spawn->getPositionY());
	spawn->doAI();

	if (stayTime > 0)
	{
		spawn->scheduleOnce(schedule_selector(Hero::removeClone), stayTime);
	}
}

void CharacterBase::replaceSummon(const string &name)
{
	// collect first: dead() -> dealloc() erases the unit from _monsterArray
	vector<CharacterBase *> previous;
	for (auto mo : _monsterArray)
	{
		if (mo && mo->getName() == name && mo->getState() != State::DEAD)
			previous.push_back(mo);
	}
	for (auto mo : previous)
		mo->dead();
}

void CharacterBase::removeAllClones()
{
	auto &unitArray = getGameLayer()->_CharacterArray;
	// erase-remove: erasing inside a range-for invalidates the iterator.
	std::erase_if(unitArray, [this](Hero *c) { return c->getMaster() == this; });
}

void CharacterBase::setMon(const string &monFile)
{
	float monsterStayTime = _attackRangeY;

	auto monster = MonProvider::create(monFile);
	monster->setID(monFile, Role::Mon, _group);
	// Behaviour key (file name, or <p type="behaviour"> for imported/renamed Mons).
	const string monName = monster->getBehaviour();

	// A transient Mon/Bullet must never become another entity's master or secMaster: it can call
	// setDetonation(0) and free itself while the child it just spawned is still alive.
	CharacterBase *monOwner = this;
	CharacterBase *monSecOwner = nullptr;
	if (isMon() || isBullet())
	{
		CharacterBase *persistent = getPersistentOwner();
		monOwner = (persistent && persistent != this) ? persistent : (_master ? _master : this);
		monSecOwner = getSecMaster();
		if (monSecOwner == this)
			monSecOwner = nullptr;
	}
	else if (getSecMaster())
	{
		monOwner = this;
		monSecOwner = getSecMaster();
	}
	else if (_master)
	{
		monOwner = _master;
		monSecOwner = this;
	}
	monster->setMaster(monOwner);
	if (monSecOwner && monSecOwner != monOwner)
		monster->setSecMaster(monSecOwner);
	monster->_masterSkillSlot = _currentActionSlot ? _currentActionSlot : _masterSkillSlot;

	monster->idle();
	monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32), _originY ? _originY : getPositionY()));
	monster->setFlipX(_isFlipped);
	monster->_isFlipped = _isFlipped;

	if (monster->hasCustomSpawn())
	{
		monster->onSpawn(this);
		return;
	}

	if (monName == "FakeDeidara" ||
		monName == "FakeKisame" ||
		monName == "DeidaraBom" ||
		monName == "ChuiDi" ||
		monName == "SakuraBom" ||
		monName == "SasukeRinneganSakuraBom" ||
		monName == "Shoryu" ||
		monName == "Stream" ||
		monName == "FakeMinato" ||
		monName == "FakeTorune" ||
		monName == "FakeTorune1" ||
		monName == "FakeUkon" ||
		monName == "FakeUkon2" ||
		monName == "FakeJirobo" ||
		monName == "WhiteZetsu" ||
		monName == "Narikitari")
	{
		monster->setPosition(Vec2(getPositionX(), _originY ? _originY : getPositionY()));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "LeeBom" ||
			 monName == "GuyBom")
	{
		// monster->setAnchorPoint(Vec2(0.5,0.5f));
		monster->setPosition(Vec2(getPositionX(), getPositionY()));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "FakeItachi")
	{
		monster->setPosition(Vec2(getPositionX(), _originY ? _originY : getPositionY() - 4));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "Tenmu")
	{
		monster->setPosition(Vec2(getPositionX(), _originY));
		monster->setAnchorPoint(Vec2(0.5, -0.1f));
		monster->attack(NAttack);
	}
	else if (monName == "Kaiten")
	{
		monster->setPosition(Vec2(getPositionX(), getPositionY()));
		monster->setAnchorPoint(Vec2(0.5, 0.25f));
		monster->attack(NAttack);
	}
	else if (monName == "Crash" ||
			 monName == "Crash2")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32), _originY ? _originY : getPositionY()));
		monster->setAnchorPoint(Vec2(0.5, 0.25f));
		monster->attack(NAttack);
	}
	else if (monName == "SansyoRed")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 240 : getPositionX() + 240, getPositionY() - 32));
		monster->attack(NAttack);
	}
	else if (monName == "SansyoGreen")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 144 : getPositionX() + 144, getPositionY() - 32 + 1));
		monster->attack(NAttack);
	}
	else if (monName == "SansyoBlue")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 48 : getPositionX() + 48, getPositionY() - 32 + 2));
		monster->attack(NAttack);
	}
	else if (monName == "Kuroari")
	{
		monster->setSkillEffect("smk");
		_monsterArray.push_back(monster);
		monster->doAI();
	}
	else if (monName == "PaperRain" ||
			 monName == "OnokiRain" ||
			 monName == "Steam")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 16 : getPositionX() + 16, _originY));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "FireRain" ||
			 monName == "IzunaFireRain")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 75 : getPositionX() + 75, _originY - 1));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "Tuji" ||
			 monName == "Tuji2" ||
			 monName == "Suiji")
	{
		monster->setPositionY(getPositionY() - 24);
		monster->setPositionX(getPositionX() + (_isFlipped ? -64 : 64));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "Jibaku" ||
			 monName == "JibakuEX")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -96 : 96), getPositionY()));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "Bikyu")
	{
		monster->setFlipX(_isFlipped);
		monster->hasArmorBroken = true;
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -(16 + getContentSize().width) : (16 + getContentSize().width)), getPositionY() - 32));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "Qilin")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -4 : 4), getPositionY() - 6));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "Laser")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -100 : 100), getPositionY()));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "MagicDragon")
	{
		monster->hasArmorBroken = true;
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
		monster->setDirectMove(156, 2.0f, false);
	}
	else if (monName == "Chameleon" ||
			 monName == "Naraka" ||
			 monName == "Roar" ||
			 monName == "Smoke" ||
			 monName == "BannShou" ||
			 monName == "Bull" ||
			 monName == "Raintiger")
	{
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "SuiRyuDan" ||
			 monName == "DotonPillar" ||
			 monName == "Yataikuzu" ||
			 monName == "MadaraYataikuzu" ||
			 monName == "Yominuma" ||
			 monName == "Sanbao" ||
			 monName == "Tsukuyomi" ||
			 monName == "Shark")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -48 : 48), getPositionY() - 4));
		monster->attack(NAttack);
	}
	else if (monName == "Suijin")
	{
		// Water-burst sphere is a tall frame (~458px). Bottom anchor erupts far
		// above the caster; full-centre (0.5) sinks it below ground. ~0.3 keeps
		// the burst level with the characters.
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -64 : 64), getPositionY() + 1));
		monster->setAnchorPoint(Vec2(0.5f, 0.3f));
		monster->attack(NAttack);
	}
	else if (monName == "BugPillar")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -64 : 64), getPositionY() + 1));
		monster->attack(NAttack);
	}
	else if (monName == "Mine")
	{
		monster->setSkillEffect("smk");
		_monsterArray.push_back(monster);
		monster->doAI();
		if (getGroup() != getGameLayer()->currentPlayer->getGroup())
		{
			monster->setVisible(false);
		}
	}
	else if (monName == "QuanRen")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 64 : getPositionX() + 64, _originY));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "CircleMark")
	{
		monster->setPosition(Vec2(getPositionX(), getPositionY()));
		monster->setAnchorPoint(Vec2(0.5f, 0.5f));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);

		if (isPlayer())
		{
			getGameLayer()->getHudLayer()->skill1Button->setLock();
		}
	}
	else if (monName == "BugTomado")
	{
		monster->attack(NAttack);
		monster->setDirectMove(128, 2.0f, false);
	}
	else if (monName == "FutonSRK2" ||
			 monName == "FutonSRK")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -48 : 48), getPositionY()));

		monster->attack(NAttack);
		bool isFollow = false;
		Vec2 moveDirection;
		if (_mainTarget)
		{
			if (_mainTarget->getPositionX() > getPositionX() && !_isFlipped)
			{
				isFollow = true;
			}
			else if (_mainTarget->getPositionX() <= getPositionX() && _isFlipped)
			{
				isFollow = true;
			}
		}

		if (isFollow)
		{
			monster->_mainTarget = _mainTarget;
			monster->doAI();
		}
		else
		{
			if (_isFlipped)
				moveDirection = Vec2(-1, 0).getNormalized();
			else
				moveDirection = Vec2(1, 0).getNormalized();
			monster->setState(State::WALK);
			monster->walk(moveDirection);
		}
	}
	else if (monName == "Kubi")
	{
		monster->attack(NAttack);
		monster->setDirectMove(128, 0.8f, true);
	}
	else if (monName == "Shark2")
	{
		monster->attack(NAttack);
		monster->setEaseIn(224, 3.0f);
	}
	else if (monName == "WaterBullet" ||
			 monName == "BoneBullet" ||
			 monName == "WaterBom")
	{
		monster->attack(NAttack);
		monster->setEaseIn(224, 1.0f);
	}
	else if (monName == "Hasan" ||
			 monName == "MeiHasan")
	{
		monster->attack(NAttack);
		monster->setAnchorPoint(Vec2(0.5f, 0.28f));
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -24 : 24), getPositionY()));
		monster->setEaseIn(224, 1.0f);
	}
	else if (monName == "Wave")
	{
		monster->attack(NAttack);
		monster->setAnchorPoint(Vec2(0.5f, 0.1f));
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -24 : 24), getPositionY()));
		monster->setEaseIn(224, 1.0f);
	}
	else if (monName == "FakeTobirama" ||
			 monName == "TamaBomb" ||
			 monName == "Shenwei2" ||
			 monName == "FakeFuu" ||
			 monName == "YugitoEdoSlash" ||
			 monName == "\xE6\x98\x8E\xE7\xA5\x9E\xE9\x97\xA8") // UTF-8 "Myojinmon" (SageHashirama)
	{
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "Asakujaku")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -64 : 64), _originY ? _originY : getPositionY()));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "Aura_01" ||
			 monName == "Aura_02")
	{
		monster->setPosition(getPosition());
		monster->dead();
	}
	else if (monName == "AshuraShark" ||
			 monName == "Madara_Mokuton" ||
			 monName == "YugitoEdoApiBiru" ||
			 monName == "YugitoEdoMatatabiBom" ||
			 monName == "SasukeRinneganBom" ||
			 monName == "Gokakyu" ||
			 monName == "SatetsuShigure" ||
			 monName == "SatetsuKaihou" ||
			 monName == "ThirdKazekage")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -48 : 48), _originY ? _originY : getPositionY()));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "BijuuBubble" ||
			 monName == "CB" ||
			 monName == "DR" ||
			 monName == "GD" ||
			 monName == "HGSL" ||
			 monName == "KaguyaBom" ||
			 monName == "KaguyaCrack" ||
			 monName == "KaguyaIce" ||
			 monName == "MifuneGrass_1" ||
			 monName == "MifuneGrass_2" ||
			 monName == "MifuneGrass_3" ||
			 monName == "NABuffEntry" ||
			 monName == "NABuffEntry2" ||
			 monName == "NABuffEntry3" ||
			 monName == "NABuffEntry4" ||
			 monName == "NAttackEntry" ||
			 monName == "NAttackEntry2" ||
			 monName == "NAttackEntry3" ||
			 monName == "NP" ||
			 monName == "SK2Entry" ||
			 monName == "SK3Entry" ||
			 monName == "SK4Entry" ||
			 monName == "SK4Entry2" ||
			 monName == "Shexxxgh" ||
			 monName == "UtaBubble" ||
			 monName == "UtaTuji" ||
			 // 2.01 batch entities
			 monName == "FakeMizuki" ||
			 monName == "LightningFX" ||
			 monName == "Lightning" ||
			 monName == "IronMaiden" ||
			 monName == "ChainEffect" ||
			 monName == "KunaiTrap" ||
			 monName == "Owl1" ||
			 // v1.27 official batch entities
			 monName == "Taigyoku" ||
			 monName == "Baku" ||
			 monName == "DanzoRoot" ||
			 monName == "FuKunai" ||
			 monName == "FuKunaiDamage" ||
			 monName == "FuStraw" ||
			 monName == "Kodoku" ||
			 monName == "Tuji3" ||
			 monName == "MudSmash" ||
			 monName == "Tetsuzan" ||
			 monName == "TodonPillar" ||
			 monName == "StoneBolt" ||
			 monName == "Monkey" ||
			 monName == "KidomaruTuji2" ||
			 monName == "Spiderweb" ||
			 monName == "KidomaruJibakuEX" ||
			 monName == "KidomaruJibaku" ||
			 monName == "KidomaruTuji3" ||
			 monName == "Punch" ||
			 monName == "Punch1" ||
			 monName == "Punch2" ||
			 monName == "CurseMark" ||
			 monName == "RedRashomon" ||
			 monName == "RedRashomon1" ||
			 monName == "SakonBom" ||
			 monName == "UkonHead" ||
			 monName == "OtoWave" ||
			 monName == "GreenDoki" ||
			 monName == "RedDoki" ||
			 monName == "Hobaku" ||
			 monName == "Zetsu1" ||
			 monName == "Zetsu2" ||
			 monName == "Zetsu3" ||
			 monName == "Effect") // generic one-shot effect Mon (behaviour=Effect)
	{
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (monName == "AutoAI") // explicit homing/proximity Monster AI (behaviour=AutoAI)
	{
		_monsterArray.push_back(monster);
		monster->doAI();
	}
	else
	{
		_monsterArray.push_back(monster);
		monster->doAI();
	}

	if (monName == "CircleMark" ||
		monName == "Yominuma")
	{
		getGameLayer()->addChild(monster, -5000);
	}
	else
	{
		getGameLayer()->addChild(monster, -monster->getPositionY());
	}
}

void CharacterBase::setMonPer(float dt)
{
	Monster *monster = nullptr;

	if (getName() == HeroEnum::Deidara)
	{
		monster = MonProvider::create("Spider");
		monster->setID("Spider", Role::Mon, _group);
	}
	else if (getName() == HeroEnum::Sai)
	{
		// the imported Sai kit ships its rats as SaiMouse (Sai_Mouse_* frames, behaviour Mouse);
		// the stock "Mouse" frames are gone with the old sheet
		monster = MonProvider::create("SaiMouse");
		monster->setID("SaiMouse", Role::Mon, _group);
		setSound("Audio/Sai/ink_mouse.ogg");
	}
	else
	{
		return;
	}

	monster->setMaster(this);

	monster->idle();
	monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32), _originY ? _originY : getPositionY()));
	monster->setFlipX(_isFlipped);
	monster->_isFlipped = _isFlipped;

	_monsterArray.push_back(monster);
	monster->doAI();

	getGameLayer()->addChild(monster, -monster->getPositionY());
}

void CharacterBase::setTrap(const string &trapName)
{
	if (trapName == "Amaterasu")
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() != hero->getGroup() && hero->isPlayerOrCom() && hero->_state != State::HURT && hero->_state != State::DEAD)
			{
				float distanceX = (hero->getPosition() - getPosition()).x;
				if (distanceX < kAttackRange)
				{
					if (!hero->_isVisable)
					{
						if (hero->getName() == HeroEnum::Konan ||
							hero->getName() == HeroEnum::Deidara)
						{
							hero->unschedule(schedule_selector(CharacterBase::disableBuff));
						}

						hero->setOpacity(255);
						hero->setVisible(true);
						hero->_isVisable = true;

						if (hero->_hpBar)
							hero->_hpBar->setVisible(true);
						if (hero->_shadow)
							hero->_shadow->setVisible(true);
					}
				}
			}
		}

		if (getName() == HeroEnum::ImmortalSasuke)
		{
			Vec2 targetPoint = _mainTarget ? _mainTarget->getPosition() : getPosition();

			for (int z = 0; z < 3; z++)
			{
				if (z == 0)
				{
					auto trap = BulletProvider::create(trapName);
					trap->_master = this;
					trap->setID(trapName, Role::Mon, _group);
					trap->setAnchorPoint(Vec2(0.5, 0));
					trap->setPosition(Vec2(targetPoint.x, targetPoint.y + 32));
					trap->idle();
					trap->attack(NAttack);
					trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 4.0f);
					getGameLayer()->addChild(trap, -trap->getPositionY());
				}
				else if (z == 1)
				{
					for (int i = 0; i < 3; i++)
					{
						auto trap = BulletProvider::create(trapName);
						trap->_master = this;
						trap->setID(trapName, Role::Mon, _group);
						trap->setAnchorPoint(Vec2(0.5, 0));
						trap->setPosition(Vec2(targetPoint.x + (i - 1) * 60, targetPoint.y));
						trap->idle();
						trap->attack(NAttack);
						trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 4.0f);
						getGameLayer()->addChild(trap, -trap->getPositionY());
					}
				}
				else if (z == 2)
				{
					auto trap = BulletProvider::create(trapName);
					trap->_master = this;
					trap->setID(trapName, Role::Mon, _group);
					trap->setAnchorPoint(Vec2(0.5, 0));
					trap->setPosition(Vec2(targetPoint.x, targetPoint.y - 32));
					trap->idle();
					trap->attack(NAttack);
					trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 4.0f);
					getGameLayer()->addChild(trap, -trap->getPositionY());
				}
			}
		}
		else
		{
			for (int z = 0; z < 3; z++)
			{
				if (z == 0)
				{
					for (int i = 0; i < 3; i++)
					{
						auto trap = BulletProvider::create(trapName);
						trap->_master = this;
						trap->setID(trapName, Role::Mon, _group);
						trap->setPosition(Vec2(getPositionX() + (_isFlipped ? -112 : 112), getPositionY() + (48 - i * 24)));
						trap->idle();
						trap->attack(NAttack);
						trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 2.5f);
						getGameLayer()->addChild(trap, -trap->getPositionY());
					}
				}
				else if (z == 1)
				{
					for (int i = 0; i < 2; i++)
					{
						auto trap = BulletProvider::create(trapName);
						trap->_master = this;
						trap->setID(trapName, Role::Mon, _group);
						trap->setPosition(Vec2(getPositionX() + (_isFlipped ? -80 : 80), getPositionY() + (32 - i * 24)));
						trap->idle();
						trap->attack(NAttack);
						trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 2.5f);
						getGameLayer()->addChild(trap, -trap->getPositionY());
					}
				}
				else
				{
					auto trap = BulletProvider::create(trapName);
					trap->_master = this;
					trap->setID(trapName, Role::Mon, _group);
					trap->setPosition(Vec2(getPositionX() + (_isFlipped ? -48 : 48), getPositionY() + 22));
					trap->idle();
					trap->attack(NAttack);
					trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 2.5f);
					getGameLayer()->addChild(trap, -trap->getPositionY());
				}
			}
		}
	}
	else
	{
		onSetTrap(trapName);
		if (trapName == "FuStraw")
		{
			setMon(trapName);
		}
	}
}

void CharacterBase::removeSelf(float dt)
{
	dealloc();
}

void CharacterBase::setMonAttack(int skillNum)
{
	for (auto mo : _monsterArray)
	{
		if (mo->getName() != "Traps")
		{
			if (getName() == HeroEnum::Kiba || getName() == HeroEnum::OugaYatsume)
			{
				mo->attack(SKILL1);
			}
			else if (getName() == HeroEnum::Kankuro)
			{
				if (mo->getName() == KugutsuEnum::Karasu)
				{
					if (skillNum == 1)
					{
						// mo->attack(SKILL1);
					}
					else if (skillNum == 2)
					{
						mo->attack(SKILL2);
					}
				}
			}
			else if (HeroEnum::isGuardianMaster(getName()))
			{
				if (KugutsuEnum::isGuardianCompanion(mo->getName()))
				{
					if (skillNum == 1 && !mo->_skillChangeBuffValue && mo->_isCanSkill1)
					{
						mo->attack(SKILL1);
					}
					else if (skillNum == 2)
					{
						mo->attack(SKILL2);
					}
				}
			}
			else if (getName() == HeroEnum::Itachi ||
					 getName() == HeroEnum::ImmortalSasuke ||
					 getName() == HeroEnum::ShindenSasuke)
			{
				if (_state == State::NATTACK)
				{
					if (mo->getName() == "ShindenSusano" && getContentSize().width > 0.0f)
						mo->setPositionX(getContentSize().width * 0.5f);
					mo->attack(NAttack);
				}
			}
		}
	}
}

void CharacterBase::setTransform()
{
	CCNotificationCenter::sharedNotificationCenter()->removeObserver(this, "acceptAttack");
	unschedule(schedule_selector(CharacterBase::dehealBuff));
	unschedule(schedule_selector(CharacterBase::disableGear1));
	_isGear00SpeedUp = false;
	clearActiveBuffs();

	if (getName() == HeroEnum::Lee ||
		getName() == HeroEnum::RockLee)
	{
		removeBuffEffect("dhBuff");
	}
	else
	{
		if (_skillUPBuffValue)
		{
			unschedule(schedule_selector(CharacterBase::disableBuff));
			disableBuff(0.1f);
		}
		if (_skillChangeBuffValue)
		{
			unschedule(schedule_selector(CharacterBase::resumeAction));
			resumeAction(0.0f);
		}

		removeBuffEffect("all");
	}

	auto oldNAttackValue = getNAttackValue();
	auto oldMaxHP = getMaxHP();
	auto oldHP = getHP();

	auto targetHero = CharacterRegistry::getTransformTarget(getName());
	if (targetHero)
	{
		Diagnostics::logTransform(getName().c_str(), targetHero);
		if (isOnlineBattleHost() && isPlayerOrCom())
			getGameLayer()->notifyOnlineTransform(this, targetHero);
		setID(targetHero, _role, _group);
	}

	setNAttackValue(oldNAttackValue);
	setMaxHPValue(oldMaxHP, false);
	setHPValue(oldHP);

	if (_hpBar)
	{
		_hpBar->setPositionY(getHpBarPositionY());
	}

	if (isGearCD)
	{
		_sAttackCD1 = gearReducedCD(_sAttackCD1);
		_sAttackCD2 = gearReducedCD(_sAttackCD2);
		_sAttackCD3 = gearReducedCD(_sAttackCD3);
	}

	for (auto gear : _gearArray)
	{
		if (gear == GearType::Gear10)
		{
			setWalkSpeed(getWalkSpeed() + 40);
		}
		else if (gear == GearType::Gear11)
		{
			setSAttackValue1(getSAttackValue1() + 200);
			setSAttackValue2(getSAttackValue2() + 200);
			setSAttackValue3(getSAttackValue3() + 200);
		}
	}

	if (isPlayer())
	{
		getGameLayer()->setHPLose(getHpPercent());
		if (getGameLayer()->getHudLayer())
		{
			getGameLayer()->getHudLayer()->updateSkillButtons();
		}
		else
		{
			getGameLayer()->setCKRLose(false);
			getGameLayer()->setCKRLose(true);
		}
	}
}

float CharacterBase::getHpPercent()
{
	const uint32_t maxHp = getMaxHP();
	return maxHp > 0 ? (1.0f * getHP() / maxHp) : 0.0f;
}

bool CharacterBase::isHudDriven()
{
	// The local player's hero, or the unit the player currently drives through mind control
	// (Fu/Ino Shintenshin): both own the HUD's skill-finish gate and ougi chakra.
	if (isPlayer())
		return true;
	auto gl = getGameLayer();
	return gl && gl->controlChar == this && gl->currentPlayer == this;
}

void CharacterBase::attack(ABType type)
{
	// Debug builds only: trace COM attacks (skills and basic nAttack) to verify each
	// character's AI in gameplay (adb logcat | grep NARSEN_AI). Stripped from release
	// (COCOS2D_DEBUG=0).
	if (isCom())
	{
		const char *slot = type == SKILL1 ? "skill1" : type == SKILL2 ? "skill2" : type == SKILL3 ? "skill3" :
						   type == OUGIS1 ? "ougi1" : type == OUGIS2 ? "ougi2" :
						   type == NAttack ? "nAttack" : "other";
		if (_aiCastReason)
			CCLOG("[NARSEN_AI] %s uses %s (%s)", getName().c_str(), slot, _aiCastReason);
		else
			CCLOG("[NARSEN_AI] %s uses %s", getName().c_str(), slot);
	}

	if (isHudDriven() && type == NAttack)
	{
		if (!getGameLayer()->getSkillFinish() && !_isOnlySkillLocked)
			return;
	}

	switch (type)
	{
	case NAttack:
		_attackValue = getNAttackValue();
		_attackType = _nAttackType;
		_attackRangeX = _nAttackRangeX;
		_attackRangeY = _nAttackRangeY;
		nAttack();
		break;
	case SKILL1:
		_currentActionSlot = 1;
		if (isPlayer())
		{
			if (_isControlled)
				getGameLayer()->getHudLayer()->skill1Button->click();
		}

		_attackValue = getSAttackValue1();
		_attackType = _sAttackType1;
		_attackRangeX = _sAttackRangeX1;
		_attackRangeY = _sAttackRangeY1;
		{
			bool syncHud = isPlayer() && _isAI && isFreeState() && _isCanSkill1;
			sAttack(SKILL1);
			if (syncHud && getGameLayer() && getGameLayer()->getHudLayer())
				getGameLayer()->getHudLayer()->notifySkillUsed(SKILL1);
		}
		break;
	case SKILL2:
		_currentActionSlot = 2;
		if (isPlayer())
		{
			if (_isControlled)
				getGameLayer()->getHudLayer()->skill2Button->click();
		}

		_attackValue = getSAttackValue2();
		_attackType = _sAttackType2;
		_attackRangeX = _sAttackRangeX2;
		_attackRangeY = _sAttackRangeY2;
		{
			bool syncHud = isPlayer() && _isAI && isFreeState() && _isCanSkill2;
			sAttack(SKILL2);
			if (syncHud && getGameLayer() && getGameLayer()->getHudLayer())
				getGameLayer()->getHudLayer()->notifySkillUsed(SKILL2);
		}
		break;
	case SKILL3:
		_currentActionSlot = 3;
		if (isPlayer())
		{
			if (_isControlled)
				getGameLayer()->getHudLayer()->skill3Button->click();
		}

		_attackValue = getSAttackValue3();
		_attackType = _sAttackType3;
		_attackRangeX = _sAttackRangeX3;
		_attackRangeY = _sAttackRangeY3;
		{
			bool syncHud = isPlayer() && _isAI && isFreeState() && _isCanSkill3;
			sAttack(SKILL3);
			if (syncHud && getGameLayer() && getGameLayer()->getHudLayer())
				getGameLayer()->getHudLayer()->notifySkillUsed(SKILL3);
		}
		break;
	case OUGIS1:
		_currentActionSlot = 4;
		if (!isHudDriven() || _isAI)
		{
			extern GameMode s_GameMode;
			if (s_GameMode != GameMode::Training)
			{
				uint32_t ckr = getCKR();
				if (ckr >= 15000)
				{
					ckr -= 15000;
					setCKR(ckr);
				}
				else
				{
					setCKR(0);
				}
				if (ckr < 15000)
				{
					_isCanOugis1 = false;
				}
				if (isHudDriven() && getGameLayer())
					getGameLayer()->setCKRLose(false);
			}
		}

		_attackValue = getSAttackValue4();
		_attackType = _sAttackType4;
		_attackRangeX = _sAttackRangeX4;
		_attackRangeY = _sAttackRangeY4;
		oAttack(OUGIS1);
		break;
	case OUGIS2:
		_currentActionSlot = 5;
		if (!isHudDriven() || _isAI)
		{
			extern GameMode s_GameMode;
			if (s_GameMode != GameMode::Training)
			{
				uint32_t ckr2 = getCKR2();
				if (ckr2 >= 25000)
				{
					ckr2 -= 25000;
					setCKR2(ckr2);
				}
				else
				{
					setCKR2(0);
				}
				if (ckr2 < 25000)
				{
					_isCanOugis2 = false;
				}
				if (isHudDriven() && getGameLayer())
					getGameLayer()->setCKRLose(true);
			}
		}

		_attackValue = getSAttackValue5();
		_attackType = _sAttackType5;
		_attackRangeX = _sAttackRangeX5;
		_attackRangeY = _sAttackRangeY5;
		oAttack(OUGIS2);
		break;
	default:
		return;
	}
}

static void emitOnlineActionCast(CharacterBase *unit, ABType type)
{
	// guardians are COM; clones, puppets and summons carry their casts in UnitSnap
	if (!unit || !(unit->isPlayerOrCom() || unit->isClone() || unit->isKugutsu() || unit->isSummon()) ||
		!unit->isOnlineBattleHost())
		return;
	if (auto *gl = getGameLayer())
		gl->notifyOnlineActionCast(unit, type);
}

void CharacterBase::nAttack()
{
	if (_state == State::IDLE || _state == State::WALK)
	{
		if (!_isAllAttackLocked || _isOnlySkillLocked)
		{
			if (isHudDriven())
			{
				getGameLayer()->setSkillFinish(false);
			}
			if (isNotBullet())
			{
				stopAllActions();
			}
			_state = State::NATTACK;
			if (_nAttackAction)
			{
				Action *actionToRun = _nAttackAction;
				if (_hasYouthBodysuit)
				{
					if (auto *interval = dynamic_cast<ActionInterval *>(_nAttackAction.get()))
						actionToRun = CCSpeed::create(interval, 1.3f);
				}
				runAction(actionToRun);
				if (isOnlineClientPuppet() && isPlayer() && _onlineLocalPredNAttack < 250)
					++_onlineLocalPredNAttack;
				emitOnlineActionCast(this, NAttack);
			}
			else
			{
				CCLOG("Warning: _nAttackAction is null for %s", getName().c_str());
				if (isHudDriven())
				{
					getGameLayer()->setSkillFinish(true);
				}
				idle();
			}
		}
	}
}

void CharacterBase::sAttack(ABType type)
{
	if (_state == State::IDLE || _state == State::WALK || _state == State::NATTACK)
	{
		if (!_isVisable)
		{
			if (getName() == HeroEnum::Konan ||
				getName() == HeroEnum::Deidara)
			{
				unschedule(schedule_selector(CharacterBase::disableBuff));
			}

			setOpacity(255);
			setVisible(true);
			_isVisable = true;
			removeActiveBuff("stBuff");

			if (_hpBar)
				_hpBar->setVisible(true);
			if (_shadow)
				_shadow->setVisible(true);
		}

		extern GameMode s_GameMode;
		const bool noCooldown = (s_GameMode == GameMode::Training && isPlayer());

		stopAllActions();

		switch (type)
		{
		case SKILL1:
			if (_isCanSkill1)
			{
				_state = State::SATTACK;
				if (isHudDriven())
				{
					getGameLayer()->setSkillFinish(false);
				}
				if (_skill1Action)
				{
					runAction(_skill1Action);
					emitOnlineActionCast(this, SKILL1);
				}
				else
				{
					CCLOG("Warning: _skill1Action is null for %s", getName().c_str());
					if (isHudDriven())
					{
						getGameLayer()->setSkillFinish(true);
					}
					idle();
				}
			}
			_isCanSkill1 = noCooldown;
			if (!noCooldown)
				scheduleOnce(schedule_selector(CharacterBase::enableSkill1), _sAttackCD1);
			break;
		case SKILL2:
			if (_isCanSkill2)
			{
				_state = State::SATTACK;
				if (isHudDriven())
				{
					getGameLayer()->setSkillFinish(false);
				}
				if (_skill2Action)
				{
					runAction(_skill2Action);
					emitOnlineActionCast(this, SKILL2);
				}
				else
				{
					CCLOG("Warning: _skill2Action is null for %s", getName().c_str());
					if (isHudDriven())
					{
						getGameLayer()->setSkillFinish(true);
					}
					idle();
				}
			}
			_isCanSkill2 = noCooldown;
			if (!noCooldown)
				scheduleOnce(schedule_selector(CharacterBase::enableSkill2), _sAttackCD2);

			break;
		case SKILL3:
			if (_isCanSkill3)
			{
				_state = State::SATTACK;
				if (isHudDriven())
				{
					getGameLayer()->setSkillFinish(false);
				}
				if (_skill3Action)
				{
					runAction(_skill3Action);
					emitOnlineActionCast(this, SKILL3);
				}
				else
				{
					CCLOG("Warning: _skill3Action is null for %s", getName().c_str());
					if (isHudDriven())
					{
						getGameLayer()->setSkillFinish(true);
					}
					idle();
				}
			}
			_isCanSkill3 = noCooldown;
			if (!noCooldown)
				scheduleOnce(schedule_selector(CharacterBase::enableSkill3), _sAttackCD3);
			break;
		default:
			break;
		}
	}
}

void CharacterBase::oAttack(ABType type)
{
	if (_state == State::IDLE || _state == State::WALK || _state == State::NATTACK)
	{
		if (isHudDriven())
		{
			getGameLayer()->setSkillFinish(false);
		}
		if (!_isVisable)
		{
			if (getName() == HeroEnum::Konan ||
				getName() == HeroEnum::Deidara)
			{
				unschedule(schedule_selector(CharacterBase::disableBuff));
			}

			setOpacity(255);
			setVisible(true);
			_isVisable = true;
			removeActiveBuff("stBuff");

			if (_hpBar)
				_hpBar->setVisible(true);
			if (_shadow)
				_shadow->setVisible(true);
		}

		stopAllActions();
		switch (type)
		{
		case OUGIS1:
			_state = State::OATTACK;
			if (_skill4Action)
			{
				runAction(_skill4Action);
				emitOnlineActionCast(this, OUGIS1);
			}
			else
			{
				CCLOG("Warning: _skill4Action is null for %s", getName().c_str());
				if (isHudDriven())
				{
					getGameLayer()->setSkillFinish(true);
				}
				idle();
			}
			break;
		case OUGIS2:
			_state = State::O2ATTACK;
			if (_skill5Action)
			{
				runAction(_skill5Action);
				emitOnlineActionCast(this, OUGIS2);
			}
			else
			{
				CCLOG("Warning: _skill5Action is null for %s", getName().c_str());
				if (isHudDriven())
				{
					getGameLayer()->setSkillFinish(true);
				}
				idle();
			}
			break;
		default:
			break;
		}
	}
}

bool CharacterBase::checkHasMovement()
{
	return getGameLayer()->checkHasAnyMovement();
}

void CharacterBase::idle()
{
	if (_state != State::IDLE && _state != State::DEAD)
	{
		_state = State::IDLE;
		stopAllActions();
		_backY = 0;
		_hurtFromLeft = false;
		_hurtFromRight = false;
		_isHitOne = false;
		_isCatchOne = false;
		_isSticking = false;
		_knockLength = 0;
		_originY = 0;
		_sticker = nullptr;
		_knockDirection = false;

		unschedule(schedule_selector(CharacterBase::stopMove));

		bool _isPlayer = isHudDriven();

		if (_isPlayer)
		{
			if (!_isAllAttackLocked && !_isOnlySkillLocked)
			{
				getGameLayer()->setSkillFinish(true);
			}
		}

		if (isOnlineClientPuppet() && _onlineQueuedNAttack && !_attackType.empty() && !_isAllAttackLocked)
		{
			_onlineQueuedNAttack = false;
			if (_isPlayer)
				getGameLayer()->setSkillFinish(true);
			attack(NAttack);
		}
		else if ((!isOnlineClientPuppet() || isPlayer()) &&
			!_isAttackButtonRelease &&
			isHumanPlayer() &&
			!_isAI &&
			!_attackType.empty() &&
			!_isAllAttackLocked)
		{
			if (_isPlayer)
				getGameLayer()->setSkillFinish(true);
			attack(NAttack);
		}
		else
		{
			if (_isPlayer && !_isAI && checkHasMovement())
				return;

			if (_idleAction)
				runAction(_idleAction);
		}
	}
}

void CharacterBase::walk(Vec2 direction)
{
	if (_state == State::IDLE || _state == State::WALK || (_state == State::NATTACK && !isHumanPlayer()))
	{
		isHurtingTower = false;

		if (_state == State::NATTACK &&
			_isOnlySkillLocked &&
			(getName() == HeroEnum::Suigetsu ||
			 getName() == HeroEnum::Zetsu ||
			 getName() == HeroEnum::Jugo ||
			 getName() == HeroEnum::Hiruzen))
		{
			if (!isHumanPlayer())
			{
				return;
			}
		}
		else if (_state == State::IDLE || _state == State::NATTACK)
		{
			stopAllActions();
			if (_walkAction)
				runAction(_walkAction);
		}

		_state = State::WALK;

		// NOTE: FIXED when direction.x is zero but still set to flipped
		if (direction.x != 0)
		{
			_isFlipped = direction.x > 0 ? false : true;
			setFlipX(_isFlipped);
			if (_healBuffEffect)
			{
				_healBuffEffect->setFlipX(_isFlipped);
			}
		}

		if (getName() == HeroEnum::Itachi ||
			getName() == HeroEnum::ImmortalSasuke ||
			getName() == HeroEnum::ShindenSasuke ||
			HeroEnum::isGuardianMaster(getName()))
		{
			for (auto mo : _monsterArray)
			{
				if (mo->getName() == "ItachiSusano" ||
					mo->getName() == "SasukeSusano" ||
					mo->getName() == "ShindenSusano")
				{
					mo->setFlipX(_isFlipped);
					if (mo->getName() == "ShindenSusano" && getContentSize().width > 0.0f)
						mo->setPositionX(getContentSize().width * 0.5f);
				}
				else if (KugutsuEnum::isGuardianCompanion(mo->getName()))
				{
					if (mo->_state == State::IDLE)
					{
						mo->setFlipX(_isFlipped);
						mo->_isFlipped = _isFlipped;
					}
				}
			}
		}

		_velocity = Vec2(direction.x * _walkSpeed * kSpeedBase, direction.y * _walkSpeed * kSpeedBase);
	}
}

bool CharacterBase::hurt()
{
	if (_state != State::SATTACK &&
		_state != State::JUMP &&
		_state != State::OATTACK &&
		_state != State::O2ATTACK &&
		_state != State::FLOAT &&
		_state != State::DEAD &&
		_state != State::KNOCKDOWN &&
		_state != State::AIRHURT &&
		!_isSticking &&
		!_isCatchOne &&
		!_isArmored)
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() == hero->getGroup() &&
				HeroEnum::isGuardianMaster(hero->getName()) &&
				hero->_state != State::DEAD &&
				hero->_buffStartTime)
			{
				Vec2 sp = hero->getPosition() - getPosition();
				if (abs(sp.x) <= kAttackRange)
				{
					return false;
				}
			}
		}
		if (HeroEnum::isGuardianMaster(getName()))
		{
			for (auto mo : _monsterArray)
			{
				if (KugutsuEnum::isGuardianCompanion(mo->getName()) && !mo->_skillChangeBuffValue && mo->_state != State::SATTACK && mo->_state != State::DEAD)
				{
					Vec2 sp = mo->getPosition() - getPosition();
					if (sp.x <= 48)
					{
						return false;
					}
				}
			}
		}

		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}

		_state = State::HURT;
		stopAllActions();
		if (_hurtAction)
		{
			auto call = CallFunc::create(std::bind(&CharacterBase::idle, this));
			auto seq = newSequence(_hurtAction, call);
			runAction(seq);
		}
		return true;
	}
	return false;
}

bool CharacterBase::hardHurt(int delayTime, bool isHurtAction, bool isCatch, bool isStick, bool isStun)
{
	if ((_state != State::JUMP || isStick) &&
		_state != State::O2ATTACK &&
		(_state != State::FLOAT || isStick) &&
		_state != State::DEAD &&
		(_state != State::KNOCKDOWN || isStick) &&
		_state != State::AIRHURT &&
		!_isSticking &&
		!_isCatchOne &&
		!_isArmored)
	{
		if (_state == State::FLOAT ||
			_state == State::AIRHURT ||
			_state == State::JUMP)
		{
			setPositionY(_originY);
			_originY = 0;
			getGameLayer()->reorderChild(this, -getPositionY());
		}

		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() == hero->getGroup() &&
				HeroEnum::isGuardianMaster(hero->getName()) &&
				hero->_state != State::DEAD &&
				hero->_buffStartTime)
			{
				Vec2 sp = hero->getPosition() - getPosition();
				if (abs(sp.x) <= kAttackRange)
				{
					return false;
				}
			}
		}

		if (HeroEnum::isGuardianMaster(getName()))
		{
			for (auto mo : _monsterArray)
			{
				if (KugutsuEnum::isGuardianCompanion(mo->getName()) && !mo->_skillChangeBuffValue && mo->_state != State::SATTACK && mo->_state != State::DEAD)
				{
					Vec2 sp = mo->getPosition() - getPosition();
					if (sp.x <= 48)
					{
						if (mo->_isCanSkill3)
						{
							mo->attack(SKILL3);
						}
						return false;
					}
				}
			}
		}

		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}
		if (isStick)
		{
			_sticker = _slayer;
		}

		if (isCatch)
		{
			setVisible(false);
			_isVisable = false;

			if (_shadow)
			{
				_shadow->setVisible(false);
			}
		}

		_state = State::HURT;
		stopAllActions();

		Vector<FiniteTimeAction *> list;
		if (isHurtAction)
		{
			list.pushBack(_hurtAction);
		}
		else
		{
			_isSticking = true;
			string path = getName();
			if (isStick && isStun) // TODO: Use HardHurtState::CatchAir instead
				path += "_AirHurt_02";
			else
				path += "_Hurt_02";

			auto frame = getSpriteFrame(path);
			if (frame == nullptr)
			{ // Try use xxx_AirHurt_01 instead of xxx_AirHurt_02
				path = getName() + "_AirHurt_01";
				frame = getSpriteFrame(path);

				if (frame == nullptr)
					CCMessageBox(path.c_str(), "Not found hard hurt frame");
			}

			Vector<SpriteFrame *> spriteFrames;
			spriteFrames.pushBack(frame);
			auto tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 0.1f);
			auto tempAction = Animate::create(tempAnimation);
			list.pushBack(tempAction);
		}

		if (isStun)
		{
			auto call = CallFunc::create(std::bind(&CharacterBase::setSkillEffect, this, "stun"));
			list.pushBack(call);
		}

		auto delay = DelayTime::create(delayTime / 1000.0f);
		list.pushBack(delay);

		auto call = CallFunc::create(std::bind(&CharacterBase::idle, this));
		list.pushBack(call);

		auto seq = Sequence::create(list);
		runAction(seq);

		return true;
	}

	return false;
}

void CharacterBase::airHurt()
{
	if (_state == State::FLOAT || _state == State::AIRHURT)
	{
		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}

		if (_state == State::AIRHURT)
		{
			getActionManager()->removeAction(_airHurtAction);
			unschedule(schedule_selector(CharacterBase::resumePauseStuff));
		}
		_state = State::AIRHURT;
		runAction(_airHurtAction);
		getActionManager()->pauseTarget(this);
		scheduleOnce(schedule_selector(CharacterBase::resumePauseStuff), 0.2f);
	}
}

void CharacterBase::resumePauseStuff(float dt)
{
	getActionManager()->resumeTarget(this);
}

void CharacterBase::absorb(Vec2 position, bool isImmediate)
{
	// Pull hits (ab_hit / s_hit) usually follow other hits in the same skill
	// (o2_hit, c_hit, f_hit ...), so the target is already HURT or airborne by
	// the time the pull frame lands. Only accepting IDLE/WALK/NATTACK made most
	// pull skills (SasukeRinnegan skill03/04, Tobi, Kisame, ...) never pull.
	if (_state == State::IDLE ||
		_state == State::WALK ||
		_state == State::NATTACK ||
		_state == State::HURT ||
		_state == State::FLOAT ||
		_state == State::AIRHURT ||
		_state == State::KNOCKDOWN)
	{
		if (_isArmored || _isSticking || _isCatchOne)
			return;

		if (_state == State::FLOAT || _state == State::AIRHURT)
		{
			// drop to the ground first, like hardHurt() does
			getActionManager()->resumeTarget(this);
			unschedule(schedule_selector(CharacterBase::resumePauseStuff));
			if (_originY)
			{
				setPositionY(_originY);
				_originY = 0;
				getGameLayer()->reorderChild(this, -getPositionY());
			}
			stopAllActions();
			isImmediate = true; // the non-immediate nudge below is relative to the current (airborne) position
		}

		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}
		_state = State::HURT;

		Vector<FiniteTimeAction *> list;
		if (isImmediate)
		{
			stopAllActions();
			auto mv = MoveTo::create(0.2f, position);
			list.pushBack(_hurtAction);
			runAction(mv);
		}
		else
		{
			Vec2 direction = getPosition() - position;
			position.x = direction.x > 0 ? getPositionX() - 16 : getPositionX() + 16;
			position.y = direction.y > 0 ? getPositionY() - 8 : getPositionY() + 8;
			auto mv = MoveTo::create(0.2f, position);
			list.pushBack(mv);
		}

		auto call = CallFunc::create(std::bind(&CharacterBase::idle, this));
		list.pushBack(call);
		auto seq = Sequence::create(list);
		runAction(seq);
	}
}

void CharacterBase::floatUP(float floatHeight, bool isCancelSkill)
{
	if (_state == State::SATTACK && !isCancelSkill)
	{
		return;
	}

	if (_state != State::JUMP &&
		_state != State::FLOAT &&
		_state != State::O2ATTACK &&
		_state != State::OATTACK &&
		_state != State::AIRHURT &&
		_state != State::DEAD &&
		!_isSticking &&
		!_isCatchOne &&
		!_isArmored)
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() == hero->getGroup() &&
				HeroEnum::isGuardianMaster(hero->getName()) &&
				hero->_state != State::DEAD &&
				hero->_buffStartTime)
			{
				Vec2 sp = hero->getPosition() - getPosition();
				if (abs(sp.x) <= kAttackRange)
				{
					return;
				}
			}
		}

		if (HeroEnum::isGuardianMaster(getName()))
		{
			for (auto mo : _monsterArray)
			{
				if (KugutsuEnum::isGuardianCompanion(mo->getName()) && !mo->_skillChangeBuffValue && mo->_state != State::SATTACK && mo->_state != State::DEAD)
				{
					Vec2 sp = mo->getPosition() - getPosition();
					if (sp.x <= 48)
					{
						if (mo->_isCanSkill3)
						{
							mo->attack(SKILL3);
						}
						return;
					}
				}
			}
		}

		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}
		_state = State::FLOAT;
		stopAllActions();

		float posX = getPositionX();
		float posY = getPositionY();
		_originY = posY;
		ActionInterval *_floatAwayAction;

		if (floatHeight == 64)
			_floatAwayAction = JumpTo::create(0.8f, Vec2(posX + (_isFlipped ? 64 : -64), posY), 64, 1);
		else if (floatHeight == 128)
			_floatAwayAction = JumpTo::create(1.0f, Vec2(posX + (_isFlipped ? 128 : -128), posY), 64, 1);
		else
			_floatAwayAction = JumpTo::create(0.3f, Vec2(posX + (_isFlipped ? 8 : -8), posY), 16, 1);

		auto call = CallFunc::create(std::bind(&CharacterBase::knockDown, this));
		_floatUPAction = newSequence(_floatAwayAction, call);

		runAction(_floatUPAction);
		runAction(_floatAction);
	}
}

void CharacterBase::knockDown()
{
	if (_state != State::KNOCKDOWN && _state != State::DEAD)
	{
		_state = State::KNOCKDOWN;
		stopAllActions();

		runAction(_knockDownAction);
	}
}

void CharacterBase::syncOnlineVisualState(State targetState, bool flipX)
{
	if (!isOnlineClientPuppet() || _state == State::DEAD)
		return;
	setFlipX(flipX);
	_isFlipped = flipX;
	if (_state == targetState)
		return;

	_onlineQueuedNAttack = false;
	_onlineLocalPredNAttack = 0;
	if (isPlayer())
		getGameLayer()->setSkillFinish(false);

	stopAllActions();
	_state = targetState;
	switch (targetState)
	{
	case State::HURT:
		if (_hurtAction)
			runAction(_hurtAction);
		break;
	case State::AIRHURT:
		if (_airHurtAction)
			runAction(_airHurtAction);
		break;
	case State::FLOAT:
		if (_floatAction)
			runAction(_floatAction);
		break;
	case State::KNOCKDOWN:
		if (_knockDownAction)
			runAction(_knockDownAction);
		break;
	default:
		break;
	}
}

void CharacterBase::dead()
{
	getGameModeHandler()->onCharacterDead(this);
	CCNotificationCenter::sharedNotificationCenter()->removeObserver(this, "acceptAttack");

	_isHitOne = false;
	_isCatchOne = false;
	_isSticking = false;
	_isInvincible = false;
	_isHealing = false;
	_isRestoreScheduled = false;
	isHurtingTower = false;
	_aiHealState = AIHealState::Normal;
	_startPoint = Vec2(0, 0);
	_markPoint = Vec2(0, 0);

	_sticker = nullptr;

	setWalkSpeed(224);
	_originSpeed = 224;

	unschedule(schedule_selector(CharacterBase::setRestore));
	disableEffect();
	clearActiveBuffs();
	unscheduleUpdate();

	if (_isControlled)
	{
		_isControlled = false;
		if (_controller->isPlayer())
		{
			if (_controller->getName() == HeroEnum::Ino || _controller->getName() == HeroEnum::Fu)
			{
				_isAI = true;
				_isControlled = false;
				doAI();

				getGameLayer()->currentPlayer = _controller;
				getGameLayer()->getHudLayer()->updateSkillButtons();
			}

			getGameLayer()->controlChar = nullptr;
		}

		changeGroup();

		if (isPlayer())
		{
			_isAI = false;
			getGameLayer()->getHudLayer()->_isAllButtonLocked = false;
			getGameLayer()->reapplyAutoMode(this);
		}

		if (_controller->_state != State::DEAD)
		{
			_controller->unschedule(schedule_selector(CharacterBase::resumeAction));
			_controller->idle();
			_controller->_isArmored = false;
		}

		_controller = nullptr;
	}

	if (isHiraishinUser())
	{
		setActionResume2();
	}
	else
	{
		setActionResume();
	}

	removeLostBlood(0.1f);
	unschedule(schedule_selector(CharacterBase::stopMove));
	unschedule(schedule_selector(CharacterBase::setAI));
	unschedule(schedule_selector(CharacterBase::disableHpBar));

	if (isPlayer())
	{
		getGameLayer()->setSkillFinish(false);
		getGameLayer()->getHudLayer()->hpLabel->setString("0");
		getGameLayer()->getHudLayer()->status_hpbar->setOpacity(0);
	}

	// kill all buffEffect
	if (isPlayerOrCom())
	{
		unschedule(schedule_selector(CharacterBase::healBuff));
		_buffStartTime = 0;
		unschedule(schedule_selector(CharacterBase::dehealBuff));

		if (getName() != HeroEnum::RockLee &&
			getName() != HeroEnum::Lee)
		{
			removeBuffEffect("all");
		}
		else
		{
			removeBuffEffect("dhBuff");
		}

		if (_isSuicide)
		{
			_isSuicide = false;
			rebornLabelTime = 3;
		}
		else if (!isOnlineClientPuppet())
		{
			rebornLabelTime = 0;
			_deadNum++;

			if (isPlayer())
			{
				auto deadStr = getGameLayer()->getHudLayer()->deadLabel->getString();
				int deads = to_int(deadStr) + 1;
				getGameLayer()->getHudLayer()->deadLabel->setString(to_cstr(deads));
			}
		}

		if (!_isVisable)
		{
			setOpacity(255);
			setVisible(true);
			_isVisable = true;
			removeActiveBuff("stBuff");

			if (_hpBar)
				_hpBar->setVisible(true);
			if (_shadow)
				_shadow->setVisible(true);
		}
	}

	if (_hpBar)
	{
		_hpBar->removeFromParent();
		_hpBar = nullptr;
	}

	if (hearts < 1)
	{
		hearts += 1;
	}

	if (_state == State::FLOAT || _state == State::AIRHURT)
	{
		_state = State::DEAD;
		unschedule(schedule_selector(CharacterBase::removeClone));
		schedule(schedule_selector(CharacterBase::checkActionFinish), 0.0f);
		return;
	}
	else if (_state == State::JUMP)
	{
		setPositionY(_originY);
		_originY = 0;
		getGameLayer()->reorderChild(this, -getPositionY());
	}

	stopAllActions();
	_state = State::DEAD;

	if (isPlayerOrCom())
	{
		CCNotificationCenter::sharedNotificationCenter()->postNotification("updateMap", this);
	}

	if (isNotClone() && isNotSummon())
	{
		auto call = CallFunc::create(std::bind(&CharacterBase::dealloc, this));

		if (isFlog())
		{
			auto fadeOut = FadeOut::create(0.5f);
			auto seq = _deadAction ? newSequence(_deadAction, fadeOut, call) : newSequence(fadeOut, call);
			runAction(seq);
		}
		else
		{
			auto seq = _deadAction ? newSequence(_deadAction, call) : static_cast<Action *>(Sequence::createWithTwoActions(DelayTime::create(0.0f), call));
			runAction(seq);
		}
	}
	else
	{
		unschedule(schedule_selector(CharacterBase::removeClone));
		setSkillEffect("smk");
		dealloc();
	}
}

void CharacterBase::checkActionFinish(float dt)
{
	if (getActionManager()->numberOfRunningActionsInTarget(this) == 0)
	{
		unschedule(schedule_selector(CharacterBase::checkActionFinish));
		stopAllActions();

		Vector<FiniteTimeAction *> list;
		auto fadeOut = FadeOut::create(0.5f);
		auto call = CallFunc::create(std::bind(&CharacterBase::dealloc, this));
		if (_deadAction)
		{
			list.pushBack(_deadAction);
		}
		if (isFlog())
		{
			list.pushBack(fadeOut);
		}
		list.pushBack(call);
		auto seq = Sequence::create(list);
		runAction(seq);
	}
}

void CharacterBase::dealloc()
{
	clearDanglingRefs(this);
}

void CharacterBase::reborn(float dt)
{
	getGameModeHandler()->onCharacterReborn(this);
}

void CharacterBase::setAI(float dt)
{
}

void CharacterBase::doAI()
{
	_isAI = true;
	schedule(schedule_selector(CharacterBase::setAI), 0.1f);
}

bool CharacterBase::findEnemy(Role role, int searchRange, bool masterRange)
{
	if (role == Role::Hero)
	{
		return findEnemyBy(getGameLayer()->_CharacterArray, searchRange, masterRange);
	}
	else if (role == Role::Flog)
	{
		if (isAkatsukiGroup())
			return findEnemyBy(getGameLayer()->_KonohaFlogArray, searchRange, masterRange);
		else
			return findEnemyBy(getGameLayer()->_AkatsukiFlogArray, searchRange, masterRange);
	}
	else if (role == Role::Tower)
	{
		return findEnemyBy(getGameLayer()->_TowerArray, searchRange, masterRange);
	}

	return false;
}

template <typename T>
typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
// template find ememy
CharacterBase::findEnemyBy(const vector<T *> &list, int searchRange, bool masterRange)
{
	float distance;
	float curDistance = 0;
	Vec2 sp;
	bool findSome = false;
	extern GameMode s_GameMode;
	// In Musou, frogs keep chasing invincible/invisible players rather than abandoning them to walk off-screen;
	// acceptAttack() still blocks damage while _isInvincible or !_isVisable.
	const bool trackInvincibleTarget = (s_GameMode == GameMode::Musou && isFlog());

	for (auto target : list)
	{
		if (target->_state == State::DEAD ||
			(!trackInvincibleTarget && (target->_isVisable == false || target->_isInvincible)) ||
			target->isKugutsu())
		{
			continue;
		}

		if ((_state == State::OATTACK || _state == State::O2ATTACK) ||
			(_master && (_master->_state == State::OATTACK || _master->_state == State::O2ATTACK)))
		{
			if (target->isClone() ||
				target->isSummon() ||
				target->isMon())
			{
				continue;
			}
		}

		if (_group != target->_group)
		{
			if (masterRange && _master)
			{
				sp = target->getPosition() - _master->getPosition();
				distance = sp.getLength();
			}
			else
			{
				sp = target->getPosition() - getPosition();
				distance = sp.getLength();
			}

			if (abs(sp.x) < (searchRange ? searchRange : kAttackRange))
			{
				if (target->_isTaunt)
				{
					_mainTarget = target;
					return true;
				}
				if (curDistance && abs(curDistance) > abs(distance))
				{
					_mainTarget = target;
					curDistance = distance;
				}
				else if (!curDistance)
				{
					findSome = true;
					curDistance = distance;
					_mainTarget = target;
				}
			}
		}
	}

	return findSome;
}

// NOTE: Use half the window width as the search range
bool CharacterBase::findEnemy2(Role role)
{
	if (role == Role::Hero)
	{
		return findEnemy2By(getGameLayer()->_CharacterArray);
	}
	else if (role == Role::Flog)
	{
		if (isAkatsukiGroup())
			return findEnemy2By(getGameLayer()->_KonohaFlogArray);
		else
			return findEnemy2By(getGameLayer()->_AkatsukiFlogArray);
	}
	else if (role == Role::Tower)
	{
		return findEnemy2By(getGameLayer()->_TowerArray);
	}

	return false;
}

template <typename T>
typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
// template find ememy 2
CharacterBase::findEnemy2By(const vector<T *> &list)
{
	float distance;
	float curDistance = 0;
	Vec2 sp;
	bool findSome = false;
	const float searchRange = GameLayer::isSingleScreenMode()
								  ? MAX(640.0f, winSize.width)
								  : static_cast<float>(kAttackRange);

	enemyCombatPoint = 0;
	friendCombatPoint = 0;

	for (auto target : list)
	{
		if (target->_state == State::DEAD ||
			target->_isVisable == false ||
			target->isKugutsu())
		{
			continue;
		}

		sp = target->getPosition() - getPosition();
		distance = sp.getLength();
		if (abs(sp.x) < searchRange)
		{
			if (target->isNotClone() && target->isNotSummon())
			{
				int baseSkillCombatPoint = 0;

				// the target's own ready skills (was this hero's points, and skill2 twice)
				if (target->_isCanSkill1)
					baseSkillCombatPoint += target->_sAttackCombatPoint1;
				if (target->_isCanSkill2)
					baseSkillCombatPoint += target->_sAttackCombatPoint2;
				if (target->_isCanSkill3)
					baseSkillCombatPoint += target->_sAttackCombatPoint3;

				if (_group == target->_group)
				{
					if (abs(sp.x) < getGameLayer()->currentMap->getTileSize().width * 3)
					{
						if (target->isNotGuardian())
						{
							friendCombatPoint += baseSkillCombatPoint + target->getHP() +
												 (target->getCKR() / 15000) * target->_sAttackCombatPoint4 +
												 (target->getCKR2() / 25000) * target->_sAttackCombatPoint5;
						}
					}
				}
				else
				{
					if (target->isNotGuardian())
					{
						enemyCombatPoint += baseSkillCombatPoint + target->getHP() +
											(target->getCKR() / 15000) * target->_sAttackCombatPoint4 +
											(target->getCKR2() / 25000) * target->_sAttackCombatPoint5;
					}

					if (!target->_isInvincible && (target->getPositionX() >= getGameLayer()->currentMap->getTileSize().width * 3 && target->getPositionX() <= (getGameLayer()->currentMap->getMapSize().width - 3) * getGameLayer()->currentMap->getTileSize().width))
					{
						if (curDistance && curDistance > distance)
						{
							_mainTarget = target;
							curDistance = distance;
						}
						else if (!curDistance)
						{
							findSome = true;
							curDistance = distance;
							_mainTarget = target;
						}
					}
				}
			}
		}
	}

	return findSome;
}

bool CharacterBase::findTargetEnemy(Role role, bool isTowerDected)
{
	if (role == Role::Hero)
	{
		return findTargetEnemyBy(getGameLayer()->_CharacterArray, isTowerDected);
	}
	else if (role == Role::Flog)
	{
		if (isAkatsukiGroup())
			return findTargetEnemyBy(getGameLayer()->_KonohaFlogArray, isTowerDected);
		else
			return findTargetEnemyBy(getGameLayer()->_AkatsukiFlogArray, isTowerDected);
	}

	return false;
}

template <typename T>
typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
CharacterBase::findTargetEnemyBy(const vector<T *> &list, bool isTowerDected)
{
	float curDistance = 0;
	Vec2 sp;
	bool findSome = false;

	for (auto target : list)
	{
		if (getGroup() != target->getGroup() &&
			target->isNotKugutsu() &&
			target->_state != State::DEAD &&
			target->_isVisable && !target->_isInvincible)
		{
			// float gardZone
			bool found = getGameLayer()->playerGroup == Group::Konoha
							 ? target->getPositionX() >= 81 * 32
							 : target->getPositionX() <= 14 * 32;
			if (found)
			{
				findSome = true;
				if (target->isHurtingTower)
				{
					if (target->getName() == HeroEnum::Choji ||
						target->getName() == HeroEnum::Sakura)
					{
						_mainTarget = target;
						return true;
					}
					_mainTarget = target;
				}

				if (!isTowerDected)
				{
					_mainTarget = target;
				}
			}
		}
	}

	if (!isTowerDected)
		return findSome;
	else
		return false;
}

bool CharacterBase::checkBase()
{
	for (auto target : getGameLayer()->_CharacterArray)
	{
		if (target->_state == State::DEAD)
			continue;

		if (_group != target->_group)
		{
			if (isKonohaGroup())
			{
				if (target->getPositionX() <= 11 * 32)
				{
					_mainTarget = target;
					return true;
				}
			}
			else
			{
				if (target->getPositionX() >= 85 * 32)
				{
					_mainTarget = target;
					return true;
				}
			}
		}
	}

	auto &flogArray = isAkatsukiGroup()
						  ? getGameLayer()->_KonohaFlogArray
						  : getGameLayer()->_AkatsukiFlogArray;
	for (auto target : flogArray)
	{
		if (target->_state == State::DEAD)
			continue;

		if (_group != target->_group)
		{
			if (isKonohaGroup())
			{
				if (target->getPositionX() <= 11 * 32)
				{
					_mainTarget = target;
					return true;
				}
			}
			else
			{
				if (target->getPositionX() >= 85 * 32)
				{
					_mainTarget = target;
					return true;
				}
			}
		}
	}

	return false;
}

// [For AI] 血量充足后，使AI前进
void CharacterBase::stepOn()
{
	if (GameLayer::isSingleScreenMode())
	{
		// Single-screen modes have no lanes or towers: puppets/summons/clones stay near their master instead of walking to map corners.
		if (isClone() || isSummon() || isKugutsu())
		{
			if (_master && _master->_state != State::DEAD)
			{
				const Vec2 delta = _master->getPosition() - getPosition();
				if (abs(delta.x) > 64.0f || abs(delta.y) > 32.0f)
				{
					if (isFreeState())
						walk(delta.getNormalized());
					return;
				}
			}
			if (_state == State::WALK)
				idle();
			return;
		}
		if (isPlayerOrCom())
		{
			if (_state == State::WALK)
				idle();
			return;
		}
	}

	Vec2 moveDirection;

	if (isKonohaGroup())
		moveDirection = Vec2(1, 0).getNormalized();
	else
		moveDirection = Vec2(-1, 0).getNormalized();

	walk(moveDirection);
}

// [For AI] 使AI撤退，只有横向移动方向
bool CharacterBase::stepBack()
{
	if (_isControlled)
		return false;
	Vec2 moveDirection;

	if (isKonohaGroup())
		moveDirection = Vec2(-1, 0).getNormalized();
	else
		moveDirection = Vec2(1, 0).getNormalized();

	float minX = 0.0f, maxX = 0.0f;
	getRetreatBoundsX(getGameLayer(), minX, maxX);

	if (getPositionX() >= minX && getPositionX() <= maxX)
	{
		walk(moveDirection);

		return true;
	}
	else
	{
		return false;
	}
}

// [For AI] 使AI撤退
bool CharacterBase::stepBack2()
{
	if (_isControlled)
		return false;

	Vec2 moveDirection;
	setRand();
	int randomDirection = random(10);

	if (!_backY)
	{
		if (randomDirection > 5)
		{
			if (getPositionY() + 96 < getGameLayer()->currentMap->getTileSize().height * 5.5)
			{
				_diretionY = 1;
				_backY = getPositionY() + 96;
			}
			else
			{
				_diretionY = -1;
				_backY = getPositionY() - 96;
			}
		}
		else
		{
			if (getPositionY() - 96 > 16)
			{
				_diretionY = -1;
				_backY = getPositionY() - 96;
			}
			else
			{
				_diretionY = 1;
				_backY = getPositionY() + 96;
			}
		}
	}
	else
	{
		if (randomDirection > 5)
		{
			if (_diretionY == 1 && (getPositionY() >= _backY || getPositionY() > getGameLayer()->currentMap->getTileSize().height * 5))
			{
				_diretionY = -1;
				_backY = getPositionY() - 96;
			}
			else if (_diretionY == -1 && (getPositionY() <= _backY || getPositionY() < 16))
			{
				_diretionY = 1;
				_backY = getPositionY() + 96;
			}
		}
		else
		{
			if (_diretionY == 1 && getPositionY() <= getGameLayer()->currentMap->getTileSize().height * 5)
			{
				_diretionY = 1;
				_backY = getGameLayer()->currentMap->getTileSize().height * 5;
			}
			else if (getPositionY() > 16)
			{
				_diretionY = -1;
				_backY = 16;
			}
		}
	}

	float minX = 0.0f, maxX = 0.0f;
	getRetreatBoundsX(getGameLayer(), minX, maxX);

	if (isKonohaGroup() && getPositionX() >= minX)
	{
		moveDirection = Vec2(-1, _diretionY);
		walk(moveDirection);
		return true;
	}
	else if (isAkatsukiGroup() && getPositionX() <= maxX)
	{
		moveDirection = Vec2(1, _diretionY);
		walk(moveDirection);

		return true;
	}
	else
	{
		return false;
	}
}

int CharacterBase::countNearbyEnemyHeroes(float radiusX)
{
	auto *gl = getGameLayer();
	if (!gl)
		return 0;
	int count = 0;
	for (auto *unit : gl->_CharacterArray)
	{
		if (unit && unit->_state != State::DEAD && unit->getGroup() != _group &&
			unit->isNotFlog() && unit->isNotTower() &&
			fabsf(unit->getPositionX() - getPositionX()) <= radiusX &&
			fabsf(unit->getPositionY() - getPositionY()) <= 96.0f)
		{
			++count;
		}
	}
	return count;
}

bool CharacterBase::isThreatenedByEnemyOugi(float radiusX)
{
	auto *gl = getGameLayer();
	if (!gl)
		return false;
	for (auto *unit : gl->_CharacterArray)
	{
		if (unit && unit->_state != State::DEAD && unit->getGroup() != _group &&
			unit->isNotFlog() &&
			(unit->_state == State::OATTACK || unit->_state == State::O2ATTACK) &&
			fabsf(unit->getPositionX() - getPositionX()) <= radiusX &&
			fabsf(unit->getPositionY() - getPositionY()) <= 96.0f)
		{
			return true;
		}
	}
	return false;
}

void CharacterBase::tryUseGear6()
{
	if (!_isCanGear06 || _isArmored || _isInvincible || isInBaseHealZone())
		return;
	if (countNearbyEnemyHeroes(260.0f) == 0)
		return;

	bool inHurtOrCC = (_state == State::FLOAT || _state == State::AIRHURT ||
					   _state == State::HURT || _state == State::KNOCKDOWN);
	bool heavyCC = (_state == State::FLOAT || _state == State::AIRHURT || _state == State::KNOCKDOWN);

	if (inHurtOrCC && getHpPercent() < 0.5f)
	{
		CCLOG("[NARSEN_AI] %s uses Gear06 [kawarimi:low-hp]", getName().c_str());
		useGear(GearType::Gear06);
	}
	else if (heavyCC && countNearbyEnemyHeroes(180.0f) >= 2)
	{
		CCLOG("[NARSEN_AI] %s uses Gear06 [kawarimi:crowd-cc]", getName().c_str());
		useGear(GearType::Gear06);
	}
	else if (getHpPercent() < 0.30f && isThreatenedByEnemyOugi(240.0f))
	{
		CCLOG("[NARSEN_AI] %s uses Gear06 [kawarimi:ougi-dodge]", getName().c_str());
		useGear(GearType::Gear06);
	}
}

bool CharacterBase::hasAlliedFlogNearPoint(const Vec2 &pos, float radius)
{
	auto *gl = getGameLayer();
	if (!gl)
		return false;
	const auto &flogs = isKonohaGroup() ? gl->_KonohaFlogArray : gl->_AkatsukiFlogArray;
	for (auto *flog : flogs)
	{
		if (flog && flog->_state != State::DEAD &&
			fabsf(flog->getPositionX() - pos.x) <= radius &&
			fabsf(flog->getPositionY() - pos.y) <= 96.0f)
		{
			return true;
		}
	}
	return false;
}

bool CharacterBase::isUnderEnemyTower(const Vec2 &pos, float rangeX, bool *outHasAlliedMinion)
{
	auto *gl = getGameLayer();
	if (!gl)
		return false;
	for (auto *tower : gl->_TowerArray)
	{
		if (!tower || tower->_state == State::DEAD || tower->getGroup() == _group)
			continue;
		if (fabsf(pos.x - tower->getPositionX()) <= rangeX)
		{
			if (outHasAlliedMinion)
				*outHasAlliedMinion = hasAlliedFlogNearPoint(tower->getPosition(), 180.0f);
			return true;
		}
	}
	return false;
}

bool CharacterBase::shouldAvoidEnemyTower(CharacterBase *target)
{
	if (!target || target->isTower() || _isArmored || target->getHpPercent() < 0.25f)
		return false;
	bool hasMinion = false;
	if (isUnderEnemyTower(target->getPosition(), 150.0f, &hasMinion) && !hasMinion)
	{
		if ((_aiTowerLogTick++ % 15) == 0)
		{
			CCLOG("[NARSEN_AI] %s avoids %s under enemy tower [tower-avoid]",
				  getName().c_str(), target->getName().c_str());
		}
		return true;
	}
	return false;
}

bool CharacterBase::retreatIfAloneUnderEnemyTower()
{
	if (_isArmored || _isControlled)
		return false;
	bool hasMinion = false;
	if (isUnderEnemyTower(getPosition(), 140.0f, &hasMinion) && !hasMinion)
	{
		if (_mainTarget && _mainTarget->isNotFlog() && _mainTarget->getHpPercent() < 0.25f)
			return false;
		if ((_aiTowerLogTick++ % 15) == 0)
		{
			CCLOG("[NARSEN_AI] %s retreats alone from enemy tower [tower-avoid]", getName().c_str());
		}
		if (isFreeState())
			stepBack();
		return true;
	}
	return false;
}

bool CharacterBase::isTargetSafeForOugi(CharacterBase *target)
{
	return target && !target->_isInvincible && !target->_isArmored &&
		   target->getState() != State::KNOCKDOWN && !target->_isSticking && target->getDEF() < 5000;
}

bool CharacterBase::hasFollowUpOpportunity(CharacterBase *target)
{
	if (!target || target->_state == State::DEAD || !target->isNotFlog() || target->isTower())
		return false;

	bool targetCC = (target->_state == State::FLOAT || target->_state == State::AIRHURT ||
					 target->_state == State::KNOCKDOWN || target->_isSticking || target->_isCatchOne);
	bool allySkillNear = false;
	auto *gl = getGameLayer();
	if (gl)
	{
		float myDist = fabsf(getPositionX() - target->getPositionX());
		for (auto *ally : gl->_CharacterArray)
		{
			if (!ally || ally == this || ally->_state == State::DEAD ||
				ally->getGroup() != _group || !ally->isNotFlog() || ally->isTower())
				continue;
			if (!ally->_isControlled && ally->isFreeState() &&
				fabsf(ally->getPositionX() - target->getPositionX()) + 16.0f < myDist)
			{
				return false;
			}
			if ((ally->_state == State::SATTACK || ally->_state == State::OATTACK || ally->_state == State::O2ATTACK) &&
				fabsf(ally->getPositionX() - target->getPositionX()) <= 200.0f &&
				fabsf(ally->getPositionY() - target->getPositionY()) <= 96.0f)
			{
				allySkillNear = true;
			}
		}
	}
	return targetCC || allySkillNear;
}

bool CharacterBase::tryFollowUpTarget(CharacterBase *target, float chaseRange)
{
	if (!isFreeState() || _isControlled || !hasFollowUpOpportunity(target) || shouldAvoidEnemyTower(target))
		return false;

	Vec2 sp = target->_originY
				  ? Vec2(target->getPositionX(), target->_originY) - getPosition()
				  : target->getPosition() - getPosition();
	if (fabsf(sp.x) > chaseRange || fabsf(sp.y) > 96.0f)
		return false;

	auto isDamageSkill = [](uint32_t val, const string &type) -> bool {
		if (val == 0 || type == "Summon")
			return false;
		if (type.size() >= 4 && type.compare(type.size() - 4, 4, "Buff") == 0)
			return false;
		return true;
	};

	ABType bestBtn = NAttack;
	uint32_t bestDmg = 0;
	int bestReach = 96;
	auto *gl = getGameLayer();
	bool safeOugi = isTargetSafeForOugi(target);

	auto consider = [&](ABType btn, bool ready, uint32_t val, int reach, const string &type) {
		if (!ready || !isDamageSkill(val, type))
			return;
		if (val > bestDmg)
		{
			bestDmg = val;
			bestBtn = btn;
			bestReach = std::max(96, reach);
		}
	};

	if (target->getDEF() < 5000 && !_isArmored)
	{
		if (safeOugi && gl && gl->_isOugis2Game && aiCanCast(5))
			consider(OUGIS2, _isCanOugis2, getSAttackValue5(), _sAttackRangeX5, _sAttackType5);
		if (safeOugi && aiCanCast(4))
			consider(OUGIS1, _isCanOugis1, getSAttackValue4(), _sAttackRangeX4, _sAttackType4);
		if (aiCanCast(3))
			consider(SKILL3, _isCanSkill3, getSAttackValue3(), _sAttackRangeX3, _sAttackType3);
		if (aiCanCast(2))
			consider(SKILL2, _isCanSkill2, getSAttackValue2(), _sAttackRangeX2, _sAttackType2);
		if (aiCanCast(1))
			consider(SKILL1, _isCanSkill1, getSAttackValue1(), _sAttackRangeX1, _sAttackType1);
	}

	if (bestDmg == 0)
		return false;

	if (fabsf(sp.x) > bestReach || fabsf(sp.y) > 48.0f)
	{
		walk(sp.getNormalized());
		return true;
	}

	changeSide(sp);
	attack(bestBtn);
	CCLOG("[NARSEN_AI] %s follow-up skill dmg=%u [followup]", getName().c_str(), bestDmg);
	return true;
}

// [For AI] 检查角色是否需要使用【拉面】回血，若血量低于界限，则返回true
bool CharacterBase::checkRetri()
{
	if (_isCanItem1 && getCoin() >= 50)
	{
		if (getGameLayer()->_isHardCoreGame)
		{
			if (battleCondiction >= 0)
			{
				if (!_isHealing)
				{
					if (getMaxHP() - getHP() >= 3000 + gearRecoverValue && getGearArray().size() > 1)
						setItem(Item1);
					else if (getHP() < 5000 && getGearArray().size() > 0)
						setItem(Item1);
					else if (getHP() < 1500)
						setItem(Item1);
				}
			}
			else
			{
				if (getMaxHP() - getHP() >= 3000 + gearRecoverValue && !_isHealing && getGearArray().size() > 0)
					setItem(Item1);
				else if (getHP() < 3000)
					setItem(Item1);
			}
		}
		else if (!_isHealing && (getHpPercent() < 0.35f || getHP() < 1500))
		{
			// same rule for both teams (Akatsuki only drank under 500 HP, so allies of an
			// Akatsuki player almost never healed)
			setItem(Item1);
		}
	}

	// critical HP always retreats, wherever the hero stands
	const bool critical = getHpPercent() < 0.30f || getHP() < 1500;
	if (!critical && battleCondiction >= 0 && getGameLayer() && getGameLayer()->currentMap)
	{
		float mapW = getGameLayer()->currentMap->getMapSize().width * getGameLayer()->currentMap->getTileSize().width;
		if (isKonohaGroup())
		{
			if (getPositionX() >= mapW * 0.625f)
				return false;
		}
		else
		{
			if (getPositionX() <= mapW * 0.375f)
				return false;
		}
	}

	if (critical && !_isControlled)
		return true;
	return false;
}

void CharacterBase::changeSide(Vec2 sp)
{
	if (sp.x > 0)
	{
		setFlipX(false);
		_isFlipped = false;
	}
	else
	{
		setFlipX(true);
		_isFlipped = true;
	}

	if (getName() == HeroEnum::Itachi ||
		getName() == HeroEnum::ImmortalSasuke ||
		getName() == HeroEnum::ShindenSasuke)
	{
		for (auto mo : _monsterArray)
		{
			if (mo->getName() == "ItachiSusano" ||
				mo->getName() == "SasukeSusano" ||
				mo->getName() == "ShindenSusano")
			{
				mo->_isFlipped = _isFlipped;
				if (mo->getName() == "ShindenSusano" && getContentSize().width > 0.0f)
					mo->setPositionX(getContentSize().width * 0.5f);
			}
			mo->setFlipX(_isFlipped);
		}
	}
}

void CharacterBase::changeGroup()
{
	if (isKonohaGroup())
		setGroup(Group::Akatsuki);
	else
		setGroup(Group::Konoha);

	if (_hpBar && isNotPlayer())
	{
		if (getGroup() != getGameLayer()->currentPlayer->getGroup())
		{
			_hpBar->changeBar("hp_bar_r.png");
		}
		else if (isCom())
		{
			_hpBar->changeBar("hp_bar_b.png");
		}
	}

	if (isPlayer())
	{
		changeGroupBy(getGameLayer()->_CharacterArray);
		changeGroupBy(getGameLayer()->_TowerArray);
		changeGroupBy(getGameLayer()->_AkatsukiFlogArray);
		changeGroupBy(getGameLayer()->_KonohaFlogArray);
	}
}

template <typename T>
typename std::enable_if<std::is_base_of<CharacterBase, T>::value, void>::type
CharacterBase::changeGroupBy(const vector<T *> &list)
{
	for (auto target : list)
	{
		if (target->_hpBar == nullptr)
			continue;
		if (_group != target->_group)
		{
			if (target->isFlog())
				target->_hpBar->changeBar("flog_bar_r.png");
			else
				target->_hpBar->changeBar("hp_bar_r.png");
		}
		else
		{
			if (target->isFlog())
				target->_hpBar->changeBar("flog_bar.png");
			else if (target->isTower())
				target->_hpBar->changeBar("hp_bar.png");
			else if (target->isNotPlayer())
				target->_hpBar->changeBar("hp_bar_b.png");
		}
	}
}

void CharacterBase::autoFlip(CharacterBase *attacker)
{
	if (_isFlipped == attacker->_isFlipped)
	{
		if (_isFlipped)
		{
			setFlipX(false);
			_isFlipped = false;
		}
		else
		{
			setFlipX(true);
			_isFlipped = true;
		}
	}
}

void CharacterBase::enableItem1(float dt)
{
	_isCanItem1 = true;
}

void CharacterBase::enableSkill1(float dt)
{
	_isCanSkill1 = true;
}

void CharacterBase::enableSkill2(float dt)
{
	_isCanSkill2 = true;
}

void CharacterBase::enableSkill3(float dt)
{
	_isCanSkill3 = true;
}

/**
 * Utilities
 */

void CharacterBase::increaseAllCkrs(uint32_t value, bool enableLv2, bool enableLv4)
{
	if (_level >= 2 && enableLv2)
	{
		uint32_t ckr = MIN(getCKR() + value, 45000);
		setCKR(ckr);

		if (ckr >= 15000)
			_isCanOugis1 = true;

		if (isPlayer())
			getGameLayer()->setCKRLose(false);
	}

	if (_level >= 4 && enableLv4)
	{
		uint32_t ckr2 = MIN(getCKR2() + value, 50000);
		setCKR2(ckr2);

		if (ckr2 >= 25000)
			_isCanOugis2 = true;

		if (isPlayer())
			getGameLayer()->setCKRLose(true);
	}
}

void CharacterBase::increaseHpAndUpdateUI(uint32_t value)
{
	setHPValue(MIN(getHP() + value, getMaxHP()));
}

void CharacterBase::updateHpBar()
{
	if (_hpBar)
		_hpBar->loseHP(getHpPercent());
}
