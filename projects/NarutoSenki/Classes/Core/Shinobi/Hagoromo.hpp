#pragma once
#include "GenericShinobi.hpp"

/** Hagoromo: Full nAttack combo (setBuff 12) empowers next nAttack, Skill2 (skill06), or Skill3 (skill07). */
class Hagoromo : public GenericShinobi
{
	void updateButtonIcon(ActionButton *btn, const char *frameName)
	{
		if (!isPlayer() || !btn)
			return;
		if (auto frame = getSpriteFrame(frameName))
			btn->setDisplayFrame(frame);
	}

	void attack(ABType type) override
	{
		if (_skillChangeBuffValue == 12)
		{
			if (type == NAttack && skillSPC3Array)
			{
				_attackValue = getNAttackValue();
				_attackType = _spcAttackType3.empty() ? string("nAttack") : _spcAttackType3;
				_attackRangeX = _spcAttackRangeX3;
				_attackRangeY = _spcAttackRangeY3;
				nAttack();
				return;
			}
			if (type == SKILL2 && skill6Array)
			{
				_attackValue = _sAttackValue6 ? _sAttackValue6 : getSAttackValue2();
				_attackType = _sAttackType6;
				_attackRangeX = _sAttackRangeX6;
				_attackRangeY = _sAttackRangeY6;
				sAttack(SKILL2);
				scheduleOnce(schedule_selector(CharacterBase::resumeAction), 1.4f);
				return;
			}
			if (type == SKILL3 && skill7Array)
			{
				_attackValue = _sAttackValue7 ? _sAttackValue7 : getSAttackValue3();
				_attackType = _sAttackType7;
				_attackRangeX = _sAttackRangeX7;
				_attackRangeY = _sAttackRangeY7;
				sAttack(SKILL3);
				scheduleOnce(schedule_selector(CharacterBase::resumeAction), 1.4f);
				return;
			}
		}
		GenericShinobi::attack(type);
	}

	void changeAction() override
	{
		if (_skillChangeBuffValue != 12)
			return;

		if (skillSPC3Array)
			setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));
		if (skill6Array)
			setSkill2Action(createAnimation(skill6Array, 10, false, true));
		if (skill7Array)
			setSkill3Action(createAnimation(skill7Array, 10, false, true));

		if (auto hud = getGameLayer() ? getGameLayer()->getHudLayer() : nullptr)
		{
			updateButtonIcon(hud->skill2Button, "Hagoromo_skill6.png");
			updateButtonIcon(hud->skill3Button, "Hagoromo_skill7.png");
		}
		unschedule(schedule_selector(CharacterBase::resumeAction));
		scheduleOnce(schedule_selector(CharacterBase::resumeAction), 8.0f);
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

private:
	void restoreBaseActions()
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		_skillChangeBuffValue = 0;
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
		setSkill2Action(createAnimation(skill2Array, 10, false, true));
		setSkill3Action(createAnimation(skill3Array, 10, false, true));
		if (auto hud = getGameLayer() ? getGameLayer()->getHudLayer() : nullptr)
		{
			updateButtonIcon(hud->skill2Button, "Hagoromo_skill2.png");
			updateButtonIcon(hud->skill3Button, "Hagoromo_skill3.png");
		}
	}
};
