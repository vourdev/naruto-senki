#pragma once
#include "GenericShinobi.hpp"

/** Mifune: Skill01/03 (cBuff 18/17) enter Iai Stance replacing Idle/Walk/nAttack/Skill1/Skill3 until consumed or expired. */
class Mifune : public GenericShinobi
{
	bool isIaiStance() const
	{
		return _skillChangeBuffValue == 17 || _skillChangeBuffValue == 18;
	}

	void updateButtonIcon(ActionButton *btn, const char *frameName)
	{
		if (!isPlayer() || !btn)
			return;
		if (auto frame = getSpriteFrame(frameName))
			btn->setDisplayFrame(frame);
	}

	void attack(ABType type) override
	{
		if (isIaiStance())
		{
			if (type == SKILL1 && skillSPC4Array)
			{
				_attackValue = getSAttackValue1();
				_attackType = _sAttackType1;
				_attackRangeX = _sAttackRangeX1;
				_attackRangeY = _sAttackRangeY1;
				sAttack(SKILL1);
				return;
			}
			if (type == SKILL3 && skillSPC1Array)
			{
				_attackValue = getSAttackValue3();
				_attackType = _sAttackType3;
				_attackRangeX = _sAttackRangeX3;
				_attackRangeY = _sAttackRangeY3;
				sAttack(SKILL3);
				return;
			}
			if (type == NAttack && skillSPC3Array)
			{
				_attackValue = getNAttackValue();
				_attackType = _nAttackType;
				_attackRangeX = _nAttackRangeX;
				_attackRangeY = _nAttackRangeY;
				nAttack();
				return;
			}
		}
		GenericShinobi::attack(type);
	}

	void changeAction() override
	{
		if (_skillChangeBuffValue == 19)
		{
			restoreBaseActions();
			return;
		}
		if (!isIaiStance())
			return;

		if (skillSPC5Array)
			setIdleAction(createAnimation(skillSPC5Array, 5, true, false));
		if (skillSPC2Array)
			setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
		if (skillSPC3Array)
			setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));
		if (skillSPC4Array)
			setSkill1Action(createAnimation(skillSPC4Array, 10, false, true));
		if (skillSPC1Array)
			setSkill3Action(createAnimation(skillSPC1Array, 10, false, true));

		if (auto hud = getGameLayer() ? getGameLayer()->getHudLayer() : nullptr)
		{
			updateButtonIcon(hud->skill1Button, "Mifune_skill1_1.png");
			updateButtonIcon(hud->skill3Button, "Mifune_skill3_1.png");
		}
	}

	void setActionResume() override
	{
		restoreBaseActions();
	}

	void resumeAction(float dt) override
	{
		restoreBaseActions();
		CharacterBase::resumeAction(dt);
	}


protected:
	/** Iai stance (skill01 or skill03) before closing in. */
	bool aiEngageHero() override
	{
		if (aiOpenStance(1, 200.0f) || aiOpenStance(3, 200.0f))
			return true;
		return GenericShinobi::aiEngageHero();
	}
private:
	void restoreBaseActions()
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		_skillChangeBuffValue = 0;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
		setSkill1Action(createAnimation(skill1Array, 10, false, true));
		setSkill3Action(createAnimation(skill3Array, 10, false, true));
		if (auto hud = getGameLayer() ? getGameLayer()->getHudLayer() : nullptr)
		{
			updateButtonIcon(hud->skill1Button, "Mifune_skill1.png");
			updateButtonIcon(hud->skill3Button, "Mifune_skill3.png");
		}
	}
};
