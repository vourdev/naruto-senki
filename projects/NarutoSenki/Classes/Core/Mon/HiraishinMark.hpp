#pragma once
#include "MonCommon.hpp"
#include "HudLayer.h"

class HiraishinMark : public CustomSpawnMonster
{
public:
	CREATE_FUNC(HiraishinMark);

	void onSpawn(CharacterBase *caster) override
	{
		caster->addMonEntry(this);
		caster->_isCanSkill1 = true;
		getGameLayer()->addChild(this, -getPositionY());
	}

protected:
	void dealloc() override
	{
		stopAllActions();
		unschedule(schedule_selector(CharacterBase::setAI));
		setState(State::DEAD);

		_master->_isCanSkill1 = false;
		_master->setActionResume();
		_master->scheduleOnce(schedule_selector(CharacterBase::enableSkill1), _sAttackCD1);

		if (_master->isPlayer())
		{
			auto frame = getSpriteFrame("Minato_skill1.png");
			getGameLayer()->getHudLayer()->skill1Button->setDisplayFrame(frame);
			getGameLayer()->getHudLayer()->skill1Button->_clickNum++;
			getGameLayer()->clearDoubleClick();
		}

		_master->removeAllMonAndCleanup(SkillEnum::HiraishinMark);
	}
};
