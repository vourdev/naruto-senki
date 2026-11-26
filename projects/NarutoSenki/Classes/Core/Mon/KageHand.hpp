#pragma once
#include "MonCommon.hpp"

class KageHand : public CustomSpawnMonster
{
public:
	CREATE_FUNC(KageHand);

	void onSpawn(CharacterBase *caster) override
	{
		setPosition(Vec2(caster->_isFlipped ? caster->getPositionX() - caster->getContentSize().width
											: caster->getPositionX() + caster->getContentSize().width,
						 caster->getPositionY()));
		caster->stopAllActions();
		if (auto *m = caster->getMonMaster())
			m->addMonEntry(this);
		attack(NAttack);
		getGameLayer()->addChild(this, -getPositionY());
	}

protected:
	bool shouldReturnAfterNAttack() override { return false; }

	void dealloc() override
	{
		stopAllActions();
		unschedule(schedule_selector(CharacterBase::setAI));
		setState(State::DEAD);
		if (_master)
			_master->removeMon(this);

		auto call = CallFunc::create(std::bind(&KageHand::setResume, this));
		auto call2 = CallFunc::create(std::bind(&KageHand::removeFromParent, this));
		runAction(newSequence(getDeadAction(), call, call2));
	}
};
