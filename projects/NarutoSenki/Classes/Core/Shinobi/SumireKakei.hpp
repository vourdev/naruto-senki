#pragma once
#include "GenericShinobi.hpp"
#include "Kuchiyose/SumireKakeiNue.hpp"

/**
 * Sumire Kakei — imported from the "Sumire Kakei" pack (Tsunade slot) via `narsen import`.
 * skill03 summons the Nue (setClone, Kuchiyose SumireKakeiNue, half Sumire's max HP, one alive).
 * skill05 ends with cBuff 18 (duration = its attackRangeY): Sumire turns into the beast Nue, the
 * skill10/11/12 actions becoming Idle -> skillSPC1, Walk -> skillSPC2, nAttack -> skillSPC3.
 * While the beast form lasts skill 1-3 and ougi 1 are disabled (HUD buttons greyed, casts ignored
 * for player and COM); they come back when the form ends or Sumire dies.
 */
class SumireKakei : public GenericShinobi
{
public:
	void setID(const string &name, Role role, Group group) override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		GenericShinobi::setID(name, role, group);
	}

	void dead() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		if (_skillChangeBuffValue == 18)
			restoreBaseActions();
		GenericShinobi::dead();
	}

	void attack(ABType type) override
	{
		if (_skillChangeBuffValue == 18 && (type == SKILL1 || type == SKILL2 || type == SKILL3 || type == OUGIS1))
			return;
		if (type == NAttack && _skillChangeBuffValue == 18 && !_spcAttackType3.empty())
		{
			if (_state != State::IDLE && _state != State::WALK)
				return;
			if (isPlayer() && !getGameLayer()->getSkillFinish() && !_isOnlySkillLocked)
				return;
			_attackValue = getSpcAttackValue3() ? getSpcAttackValue3() : getNAttackValue();
			_attackType = _spcAttackType3;
			_attackRangeX = _spcAttackRangeX3;
			_attackRangeY = _spcAttackRangeY3;
			nAttack();
			return;
		}
		GenericShinobi::attack(type);
	}

	void changeAction() override
	{
		if (_skillChangeBuffValue != 18)
			return;
		setBeastSkillLock(true);
		if (skillSPC1Array)
			setIdleAction(createAnimation(skillSPC1Array, 5, true, false));
		if (skillSPC2Array)
			setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
		if (skillSPC3Array)
			setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));
	}

	void setActionResume() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		restoreBaseActions();
	}

	void resumeAction(float dt) override
	{
		restoreBaseActions();
		CharacterBase::resumeAction(dt);
	}

	Hero *createClone(int cloneTime) override
	{
		replaceSummon(SummonEnum::SumireKakeiNue);
		auto clone = createCloneHero<SumireKakeiNue>(SummonEnum::SumireKakeiNue);
		_monsterArray.push_back(clone);
		return clone;
	}

	void initSummon(Hero *summon) override
	{
		const uint32_t hp = getMaxHP() / 2;
		summon->setMaxHPValue(hp, false);
		summon->setHPValue(hp, false);
	}


protected:
	/** Summon Nue before engaging, then turn into the beast form while the fight is healthy. */
	bool aiEngageHero() override
	{
		if (!_skillChangeBuffValue && aiCastIfReady(3, "summon", 280.0f))
			return true;
		if (getHpPercent() > 0.4f && aiOpenStance(5, 300.0f))
			return true;
		return GenericShinobi::aiEngageHero();
	}
private:
	void restoreBaseActions()
	{
		setBeastSkillLock(false);
		_skillChangeBuffValue = 0;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
	}

	// HUD side of the beast-form lock: skill 1-3 only get the flag + grey tint so a running
	// cooldown sweep is kept; ougi 1 uses the regular lock so its chakra overlay refreshes on unlock.
	void setBeastSkillLock(bool locked)
	{
		if (_beastSkillLocked == locked)
			return;
		_beastSkillLocked = locked;
		if (!isPlayer() || !getGameLayer() || !getGameLayer()->getHudLayer())
			return;
		auto hud = getGameLayer()->getHudLayer();
		for (auto btn : {hud->skill1Button, hud->skill2Button, hud->skill3Button})
		{
			if (!btn)
				continue;
			btn->_isLock = locked;
			btn->setColor(locked ? ccc3(110, 110, 110) : ccWHITE);
		}
		if (hud->skill4Button)
		{
			if (locked)
				hud->skill4Button->setLock();
			else
				hud->skill4Button->unLock();
		}
	}

	bool _beastSkillLocked = false;
};
