#pragma once
#include "GenericShinobi.hpp"

/**
 * Fu — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Fu/Fu.xml):
 *   Fu: skill01: aAttack reach 0 cd 10 [setMon]; skill02: aAttack reach 20 cd 15; skill03: Summon reach 0 cd 20 [setBullet, setMon]; skill04: aAttack reach 0 cd 1; skill05: cAttack reach 58 cd ? [setBullet, setMon]
 */
class Fu : public GenericShinobi
{
public:
	void dead() override
	{
		setActionResume();
		GenericShinobi::dead();
	}

	void resumeAction(float dt) override
	{
		if (!_isArmored)
			return;
		if (getSecMaster() && _state != State::DEAD)
			return;

		releaseControlledHero();
		if (_state != State::DEAD)
		{
			idle();
		}

		_isArmored = false;
		GenericShinobi::resumeAction(dt);
	}

	void setActionResume() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		releaseControlledHero();
		_isArmored = false;
	}

private:
	void releaseControlledHero()
	{
		if (!getGameLayer())
			return;

		if (isPlayer())
		{
			getGameLayer()->controlChar = nullptr;
			getGameLayer()->currentPlayer = this;
			if (getGameLayer()->getHudLayer())
				getGameLayer()->getHudLayer()->updateSkillButtons();
		}

		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (hero && hero->_isControlled && (hero->getController() == this || hero->getController() == nullptr))
			{
				hero->_isControlled = false;
				hero->setController(nullptr);
				hero->changeGroup();
				if (hero->isPlayer())
				{
					hero->unschedule(schedule_selector(CharacterBase::setAI));
					hero->_isAI = false;
					if (getGameLayer()->getHudLayer())
						getGameLayer()->getHudLayer()->_isAllButtonLocked = false;
					getGameLayer()->reapplyAutoMode(hero);
				}
				else if (hero->isCom())
				{
					hero->_isAI = true;
					hero->doAI();
				}
			}
		}
	}
};
