#pragma once
#include "GenericShinobi.hpp"

/**
 * NarutoHokage — Base Seventh Hokage form transforms via Ougi 2 (skill05) into NarutoBaryon.
 * Baryon Mode deals heavy burst damage for 12 seconds, then drains Naruto's life force
 * (dies at 12s) and reverts to base NarutoHokage upon respawning.
 */
class NarutoHokage : public GenericShinobi
{
public:
	static constexpr float kBaryonDuration = 12.0f;

	void setID(const string &name, Role role, Group group) override
	{
		unschedule(schedule_selector(NarutoHokage::onBaryonExpire));
		GenericShinobi::setID(name, role, group);
		if (name == HeroEnum::NarutoBaryon)
		{
			scheduleOnce(schedule_selector(NarutoHokage::onBaryonExpire), kBaryonDuration);
		}
	}

	void dead() override
	{
		unschedule(schedule_selector(NarutoHokage::onBaryonExpire));
		GenericShinobi::dead();
	}

	void reborn(float dt) override
	{
		unschedule(schedule_selector(NarutoHokage::onBaryonExpire));
		if (getName() == HeroEnum::NarutoBaryon)
		{
			const uint32_t savedMaxHP = getMaxHP();
			const uint32_t savedNAttack = getNAttackValue();
			const bool savedOugis1 = _isCanOugis1;
			const bool savedOugis2 = _isCanOugis2;

			if (isOnlineBattleHost() && isPlayerOrCom())
				getGameLayer()->notifyOnlineTransform(this, HeroEnum::NarutoHokage);

			setID(HeroEnum::NarutoHokage, getRole(), getGroup());

			setMaxHPValue(savedMaxHP, false);
			setNAttackValue(savedNAttack);
			_isCanOugis1 = savedOugis1;
			_isCanOugis2 = savedOugis2;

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

			if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
			{
				getGameLayer()->setCKRLose(false);
				getGameLayer()->setCKRLose(true);
				getGameLayer()->getHudLayer()->updateSkillButtons();
			}
		}

		GenericShinobi::reborn(dt);
	}

private:
	void onBaryonExpire(float /*dt*/)
	{
		if (getName() != HeroEnum::NarutoBaryon || _state == State::DEAD)
			return;
		// Force lethal exhaustion at the end of Baryon Mode
		unschedule(schedule_selector(CharacterBase::resumeAction));
		unschedule(schedule_selector(CharacterBase::disableBuff));
		_isInvincible = false;
		_isArmored = false;
		_isSticking = false;
		setHPValue(0, false);
		if (isPlayer() && getGameLayer())
		{
			getGameLayer()->setHPLose(0.0f);
		}
		dead();
	}
};
