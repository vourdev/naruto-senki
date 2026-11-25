#pragma once
#include "MonCommon.hpp"

class Kage : public CustomSpawnMonster
{
public:
	CREATE_FUNC(Kage);

	void onSpawn(CharacterBase *caster) override
	{
		caster->_isCatchOne = true;
		setPosition(Vec2(caster->getPositionX() + (caster->_isFlipped ? -caster->getContentSize().width / 2 + 4 : caster->getContentSize().width / 2 - 4),
						 caster->getPositionY()));
		setAnchorPoint(Vec2(caster->_isFlipped ? 1 : 0, 0));

		caster->stopAllActions();
		caster->addMonEntry(this);
		attack(NAttack);
		doAI();
		getGameLayer()->addChild(this, -getPositionY());
	}

protected:
	bool shouldReturnAfterNAttack() override { return false; }

	void setAI(float dt) override
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() != hero->getGroup() &&
				hero->getState() != State::DEAD &&
				hero->getState() != State::O2ATTACK &&
				!hero->_isInvincible &&
				!hero->_isArmored &&
				hero->_isVisable)
			{
				Vec2 sp = hero->getPosition() - getPosition();
				float distanceY = hero->_originY ? abs(getPositionY() - hero->_originY) : abs(sp.y);
				float distanceX = _isFlipped ? hero->getPositionX() - getPositionX() + getContentSize().width
											 : hero->getPositionX() - getPositionX() - getContentSize().width;
				if (abs(distanceX) < 32 && distanceY < 48)
				{
					setMon(SkillEnum::KageHand);
					unschedule(schedule_selector(CharacterBase::setAI));
					return;
				}
			}
		}
	}

	void dealloc() override
	{
		stopAllActions();
		unschedule(schedule_selector(CharacterBase::setAI));
		setState(State::DEAD);
		if (_master)
			_master->removeMon(this);

		auto call = CallFunc::create(std::bind(&Kage::setResume, this));
		auto call2 = CallFunc::create(std::bind(&Kage::removeFromParent, this));
		runAction(newSequence(getDeadAction(), call, call2));
	}
};
