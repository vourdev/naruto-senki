#pragma once
#include "GenericShinobi.hpp"

/**
 * NarutoHokage — Base Seventh Hokage form transforms via Ougi 2 (skill05) into NarutoBaryon.
 * Baryon Mode deals heavy burst damage for 20 seconds, then drains Naruto's life force
 * (dies at 20s) and reverts to base NarutoHokage upon respawning.
 */
class NarutoHokage : public GenericShinobi
{
public:
	static constexpr float kBaryonDuration = 20.0f;

	void setID(const string &name, Role role, Group group) override
	{
		unschedule(schedule_selector(NarutoHokage::onBaryonExpire));
		GenericShinobi::setID(name, role, group);
		if (name == HeroEnum::NarutoBaryon)
		{
			upsertActiveBuff("baryon_mode", "NarutoBaryon_skill5.png", kBaryonDuration, true,
							 "BARYON MODE", "Baryon Mode active: 20s before chakra exhaustion.", BuffCategory::Special);
			// Online clients only mirror the host: the host owns the timer and the death.
			if (!isOnlineClientPuppet())
			{
				// Only hits taken during Baryon Mode can claim the exhaustion kill.
				_slayer = nullptr;
				scheduleOnce(schedule_selector(NarutoHokage::onBaryonExpire), kBaryonDuration);
			}
		}
		else
		{
			removeActiveBuff("baryon_mode");
		}
	}

	void dead() override
	{
		unschedule(schedule_selector(NarutoHokage::onBaryonExpire));
		removeActiveBuff("baryon_mode");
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
		// The base form has a different unit height than Baryon.
		updateHpBarPosition(0);
	}

private:
	void onBaryonExpire(float /*dt*/)
	{
		if (getName() != HeroEnum::NarutoBaryon || _state == State::DEAD || isOnlineClientPuppet())
			return;
		// Force lethal exhaustion at the end of Baryon Mode
		unschedule(schedule_selector(CharacterBase::resumeAction));
		unschedule(schedule_selector(CharacterBase::disableBuff));
		_isInvincible = false;
		_isArmored = false;
		_isSticking = false;
		if (isPlayer() && getGameLayer())
		{
			getGameLayer()->setHPLose(0.0f);
		}

		// Credit the last enemy that hit Naruto during Baryon Mode through the normal
		// HP-bar death path (kill report, team score, rewards, online kill report).
		// Otherwise it is an exhaustion death: dead() still records the death.
		if (_hpBar && isKnownEnemy(_slayer))
		{
			setHPValue(0, true);
			return;
		}
		setHPValue(0, false);
		dead();
	}

	// _slayer may be a freed bullet/mon: compare pointers only, never dereference unknown ones.
	bool isKnownEnemy(CharacterBase *slayer)
	{
		auto *gl = getGameLayer();
		if (!slayer || !gl)
			return false;
		for (auto hero : gl->_CharacterArray)
		{
			if (hero == slayer)
				return hero->getGroup() != getGroup();
			for (auto mo : hero->getMonsterArray())
			{
				if (mo == slayer)
					return hero->getGroup() != getGroup();
			}
		}
		return false;
	}
};
