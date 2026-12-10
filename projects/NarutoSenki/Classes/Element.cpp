#include "Core/Hero.hpp"
#include "Defines.h"
#include "HudLayer.h"
#include "LoadLayer.h"
#include <unordered_map>

string Monster::peekBehaviour(const string &monFile)
{
	static std::unordered_map<string, string> cache;
	auto it = cache.find(monFile);
	if (it != cache.end())
		return it->second;

	string behaviour = monFile;
	auto filePath = format("Unit/Mon/{}.xml", monFile);
	unsigned long nSize = 0;
	const char *pXmlBuffer = reinterpret_cast<const char *>(FileUtils::sharedFileUtils()->getFileData(filePath.c_str(), "r", &nSize));
	if (pXmlBuffer)
	{
		tinyxml2::XMLDocument doc;
		auto err = doc.Parse(pXmlBuffer, nSize);
		delete[] pXmlBuffer;
		if (!err)
		{
			if (auto *root = doc.RootElement())
			{
				if (auto *firstAction = root->FirstChildElement("action"))
				{
					if (auto *dataEle = firstAction->FirstChildElement("data"))
					{
						for (auto *p = dataEle->FirstChildElement(); p; p = p->NextSiblingElement())
						{
							if (auto *attr = p->FirstAttribute())
							{
								if (is_same(attr->Value(), "behaviour"))
								{
									const char *txt = p->GetText();
									if (txt && txt[0] != '\0')
										behaviour = txt;
									break;
								}
							}
						}
					}
				}
			}
		}
	}
	cache[monFile] = behaviour;
	return behaviour;
}

void Monster::onSpawn(CharacterBase *caster)
{
	caster->addMonEntry(this);
	doAI();
	getGameLayer()->addChild(this, -getPositionY());
}

bool Monster::shouldReturnAfterNAttack()
{
	return getName() != SkillEnum::FutonSRK &&
		   getName() != SkillEnum::FutonSRK2 &&
		   getName() != SkillEnum::Kubi;
}

Monster::Monster()
{
}

Monster::~Monster()
{
	CC_SAFE_RELEASE(idleArray);
	CC_SAFE_RELEASE(walkArray);
	CC_SAFE_RELEASE(deadArray);
	CC_SAFE_RELEASE(nattackArray);
}

bool Monster::init()
{
	RETURN_FALSE_IF(!Sprite::init());

	setAnchorPoint(Vec2(0.5, 0));
	scheduleUpdate();

	return true;
}

void Monster::setID(const string &name, Role role, Group group)
{
	clearActionData();
	setName(name);
	setRole(role);
	setGroup(group);
	_behaviour = name;
	_backdropInset.clear();

	CCArray *animationArray = CCArray::create();
	auto filePath = format("Unit/Mon/{}.xml", name);
	KTools::readXMLToArray(filePath, animationArray);

	if (animationArray->count() == 0)
	{
		Diagnostics::logUnitError(name.c_str(), "Monster XML not found or empty (Unit/Mon)");
		return;
	}
	normalizeActionArray(name, animationArray, kMinEntityActions);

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

	for (uint32_t i = 0; i < tmpData->count(); ++i)
	{
		auto dict = (CCDictionary *)tmpData->objectAtIndex(i);
		auto value = dict->valueForKey("behaviour");
		if (value && value->length() > 0)
			_behaviour = value->getCString();
		auto inset = dict->valueForKey("backdropInset");
		if (inset && inset->length() > 0)
			_backdropInset = inset->getCString();
	}

	setMaxHPValue(maxHP, false);
	setHPValue(maxHP, false);
	setCKR(0);
	setCKR2(0);
	setHeight(tmpHeight);
	setWalkSpeed(tmpSpeed);

	// init WalkFrame
	tmpAction = (CCArray *)(animationArray->objectAtIndex(1));
	retainActionArray(walkArray, (CCArray *)(tmpAction->objectAtIndex(1)));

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

	initAction();
}

void Monster::initAction()
{
	setIdleAction(createAnimation(idleArray, 5, true, false));
	setWalkAction(createAnimation(walkArray, 10, true, false));
	setDeadAction(createAnimation(deadArray, 10, false, false));

	setNAttackAction(createAnimation(nattackArray, 10, false, shouldReturnAfterNAttack()));
}

void Monster::setHPbar()
{
	if (getGameLayer()->playerGroup != getGroup())
	{
		_hpBar = HPBar::create("hp_bar_r.png");
	}
	else
	{
		_hpBar = HPBar::create("hp_bar_b.png");
	}

	_hpBar->setPositionY(getHeight());
	_hpBar->setDelegate(this);
	addChild(_hpBar);
	changeHPbar();
}

void Monster::changeHPbar()
{
	if (_exp >= 500 && _level == 1)
	{
		_level = 2;
		setMaxHPValue(getMaxHP() + 1000);
		setNAttackValue(getNAttackValue() + 9);
	}
	else if (_exp >= 1000 && _level == 2)
	{
		_level = 3;
		setMaxHPValue(getMaxHP() + 1500);
		setNAttackValue(getNAttackValue() + 18);
	}
	else if (_exp >= 1500 && _level == 3)
	{
		_level = 4;
		setMaxHPValue(getMaxHP() + 2000);
		setNAttackValue(getNAttackValue() + 27);
	}
	else if (_exp >= 2000 && _level == 4)
	{
		_level = 5;
		setMaxHPValue(getMaxHP() + 2500);
		setNAttackValue(getNAttackValue() + 36);
	}
	else if (_exp >= 2500 && _level == 5)
	{
		_level = 6;
		setMaxHPValue(getMaxHP() + 3000);
		setNAttackValue(getNAttackValue() + 48);
	}

	if (_hpBar)
	{
		auto frame = getSpriteFrame("hp_bottom{}.png", _level);
		_hpBar->setBottomFrame(frame);
	}
}

void Monster::setAI(float dt)
{
	auto charName = getName();
	if (charName == SkillEnum::Spider ||
		charName == SkillEnum::ClayBird)
	{
		if (notFindHero(0))
		{
			if (notFindTower(0))
				_mainTarget = nullptr;
		}
	}
	else if (charName == SkillEnum::FutonSRK2 ||
			 charName == SkillEnum::FutonSRK)
	{
	}
	else
	{
		if (notFindHero(0))
		{
			if (notFindFlog(0))
				_mainTarget = nullptr;
		}
	}

	Vec2 moveDirection;

	if (_mainTarget)
	{
		Vec2 sp = Vec2(_mainTarget->getPositionX(), _mainTarget->_originY ? _mainTarget->_originY : _mainTarget->getPositionY()) -
				  Vec2(getPositionX(), _originY ? _originY : getPositionY());

		if (charName == SkillEnum::FutonSRK2 ||
			charName == SkillEnum::FutonSRK)
		{
			if (abs(sp.x) > 48 || abs(sp.y) > 32)
			{
				setState(State::WALK);
				moveDirection = sp.getNormalized();
				walk(moveDirection);
				return;
			}

			if (_mainTarget->isPlayerOrCom())
			{
				stopAllActions();
				dealloc();
			}
		}
		else if (charName == "Traps")
		{
			if (abs(sp.x) > 32 || abs(sp.y) > 32)
			{
			}
			else
			{
				attack(NAttack);
			}
		}
		else if (abs(sp.x) > 32 || abs(sp.y) > 16)
		{
			if (charName != "Mine" &&
				charName != "ExpPapper" &&
				charName != "Traps" &&
				charName != "Yominuma" &&
				charName != "Tsukuyomi")
			{
				moveDirection = sp.getNormalized();

				walk(moveDirection);
			}
		}
		else
		{
			if (charName == "Mine")
			{
				if (_mainTarget->isPlayerOrCom())
				{
					attack(NAttack);
					unschedule(schedule_selector(CharacterBase::setAI));
				}
			}
			else
			{
				changeSide(sp);
				attack(NAttack);
				unschedule(schedule_selector(CharacterBase::setAI));
			}
		}
	}
	else
	{
		if (charName == "Rocket" ||
			charName == "Spider" ||
			charName == "ClayBird")
		{
			stepOn();
		}
		else
		{
			idle();
		}
	}
}

void Monster::dealloc()
{
	// Drop every _slayer/_secMaster/_master/_mainTarget that still points at this Mon before it
	// leaves the scene: a chained spawn can kill a unit after its parent already detonated.
	clearDanglingRefs(this);
	stopAllActions();
	unschedule(schedule_selector(CharacterBase::setAI));
	setState(State::DEAD);

	if (getName() == SkillEnum::FutonSRK || getName() == SkillEnum::FutonSRK2)
	{
		auto call = CallFunc::create(std::bind(&Monster::removeFromParent, this));
		auto seq = newSequence(getDeadAction(), call);
		runAction(seq);
		return;
	}

	if (_master)
		_master->removeMon(this);
	removeFromParent();
}

void Monster::setDirectMove(int length, float delay, bool isReverse)
{
	Vec2 direction = Vec2(_isFlipped ? getPosition().x - length : getPosition().x + length, getPositionY());
	Vec2 direction2 = getPosition();
	auto mv = MoveTo::create(delay, direction);
	auto call = CallFunc::create(std::bind(&Monster::dealloc, this));
	Action *moveAction;

	if (!isReverse)
	{
		moveAction = newSequence(mv, call);
	}
	else
	{
		auto mv2 = MoveTo::create(delay, direction2);
		moveAction = newSequence(mv, mv2, call);
	}

	runAction(moveAction);
}

void Monster::setEaseIn(int length, float delay)
{
	Vec2 direction = Vec2(_isFlipped ? getPosition().x - length : getPosition().x + length,
						  getPositionY());
	auto mv = MoveTo::create(1.0f, direction);
	auto eo = EaseIn::create(mv, delay);

	auto call = CallFunc::create(std::bind(&Monster::dealloc, this));
	auto seq = newSequence(eo, call);
	runAction(seq);
}

void Monster::setDirectMoveBy(int length, float delay)
{
	// Vec2 direction = Vec2(_isFlipped ? getPosition().x - length : getPosition().x + length,
	// 					  getPositionY());

	if (_mainTarget)
	{
		auto mv = MoveBy::create(0.1f, Vec2(_mainTarget->getPositionX() > getPositionX() ? 16 : -16, _mainTarget->getPositionY() > getPositionY() ? 16 : -16));

		runAction(RepeatForever::create(mv));

		_mainTarget = nullptr;
		_master->_mainTarget = nullptr;
	}
	else
	{
		auto mv = MoveBy::create(0.1f, Vec2(_isFlipped ? -16 : 16, 0));

		runAction(RepeatForever::create(mv));
	}

	auto delayTime = DelayTime::create(delay);
	auto call = CallFunc::create(std::bind(&Monster::dealloc, this));
	auto seq = newSequence(delayTime, call);
	runAction(seq);
}

void Monster::setResume()
{
	if (getSecMaster())
	{
		getSecMaster()->dealloc();
	}
	else
	{
		if (_master && _master->getName() == HeroEnum::Shikamaru)
		{
			_master->idle();
		}
	}
}
