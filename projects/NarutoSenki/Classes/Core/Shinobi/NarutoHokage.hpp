#pragma once
#include "GenericShinobi.hpp"
#include "Shinobi/Bunshin/NarutoClone.hpp"

/**
 * NarutoHokage — Adult Naruto.
 *   NarutoHokage -> NarutoBaryon (timed Baryon Mode via skill05):
 *     - Transforms for kBaryonDuration seconds with high damage/speed/armor compensation.
 *     - When the duration expires, NarutoBaryon dies automatically (self-sacrifice) and
 *       respawns back in base NarutoHokage form (even if killed early).
 *   NarutoBaryon's own skill05 is a pure Baryon Rasengan finisher with no re-transform.
 */
class NarutoHokage : public GenericShinobi
{
public:
	static constexpr float kBaryonDuration = 18.0f;

	void setTransform() override
	{
		CharacterBase::setTransform();
		if (getName() == HeroEnum::NarutoBaryon && !_isBaryonForm)
		{
			enterBaryonMode();
		}
	}

	void dead() override
	{
		unschedule(schedule_selector(NarutoHokage::onBaryonExpired));
		_isBaryonForm = false;
		_isArmored = false;
		GenericShinobi::dead();
	}

	void reborn(float dt) override
	{
		unschedule(schedule_selector(NarutoHokage::onBaryonExpired));
		if (getName() == HeroEnum::NarutoBaryon)
		{
			_isBaryonForm = false;
			_isArmored = false;
			uint32_t baseNAttack = getNAttackValue() > _baryonBonusNAttack
				? getNAttackValue() - _baryonBonusNAttack
				: getNAttackValue();
			uint32_t baseMaxHP = getMaxHP();
			_baryonBonusNAttack = 0;

			setID(HeroEnum::NarutoHokage, getRole(), getGroup());
			setNAttackValue(baseNAttack);
			setMaxHPValue(baseMaxHP, false);
			setWalkSpeed(224);
			_originSpeed = 224;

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
					_originSpeed = getWalkSpeed();
				}
				else if (gear == GearType::Gear11)
				{
					setSAttackValue1(getSAttackValue1() + 200);
					setSAttackValue2(getSAttackValue2() + 200);
					setSAttackValue3(getSAttackValue3() + 200);
				}
			}
		}

		GenericShinobi::reborn(dt);

		if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
		{
			auto hud = getGameLayer()->getHudLayer();
			hud->setCKRLose(false);
			hud->setCKRLose(true);
		}
	}

	Hero *createClone(int cloneTime) override
	{
		return createCloneHero<NarutoClone>(getName());
	}

private:
	void enterBaryonMode()
	{
		_isBaryonForm = true;
		_baryonBonusNAttack = 140;
		setNAttackValue(getNAttackValue() + _baryonBonusNAttack);
		setSAttackValue1(getSAttackValue1() + 180);
		setSAttackValue2(getSAttackValue2() + 220);
		setSAttackValue3(getSAttackValue3() + 300);
		setSAttackValue4(getSAttackValue4() + 380);
		setSAttackValue5(getSAttackValue5() + 650);
		_isArmored = true;
		setWalkSpeed(getWalkSpeed() + 56);
		_originSpeed = getWalkSpeed();

		if (isPlayer())
		{
			upsertActiveBuff("baryonMode", "NarutoBaryon_skill5.png", kBaryonDuration, true);
		}
		unschedule(schedule_selector(NarutoHokage::onBaryonExpired));
		scheduleOnce(schedule_selector(NarutoHokage::onBaryonExpired), kBaryonDuration);
	}

	void onBaryonExpired(float dt)
	{
		if (getName() != HeroEnum::NarutoBaryon || _state == State::DEAD)
			return;

		_isBaryonForm = false;
		_isArmored = false;
		removeActiveBuff("baryonMode");
		setHPValue(0, false);
		if (isPlayer() && getGameLayer())
		{
			getGameLayer()->setHPLose(0);
		}
		_isSuicide = true;
		dead();
	}

	bool _isBaryonForm = false;
	uint32_t _baryonBonusNAttack = 0;
};
