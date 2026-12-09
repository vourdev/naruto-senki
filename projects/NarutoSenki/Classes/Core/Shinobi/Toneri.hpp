#pragma once
#include "StanceShinobi.hpp"

/**
 * Toneri — Tenseigan Chakra Mode (MWF Kushina replacement via `narsen import --replace`).
 * skill03 (cBuff 17, 20 s) enters orb-wielding stance: skill10/skill11 hold orbs in both hands
 * and skill12 replaces nAttack with the Tenseigan vortex combo + ToneriWos3 orb wave.
 */
class Toneri : public StanceShinobi
{
public:
	void setID(const string &name, Role role, Group group) override
	{
		_inEmpoweredNAttack = false;
		StanceShinobi::setID(name, role, group);
	}

	void dead() override
	{
		_inEmpoweredNAttack = false;
		StanceShinobi::dead();
	}

	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
			return MIN(drawn, (isStanceActive() || _inEmpoweredNAttack) ? (front ? 210.0f : 72.0f) : (front ? 80.0f : 36.0f));
		if (_state == State::OATTACK || _state == State::O2ATTACK)
			return MIN(drawn, front ? 320.0f : 80.0f);
		return MIN(drawn, front ? 210.0f : 72.0f);
	}

	/**
	 * A single tap of NAttack during skill03 stance must play the full empowered combo
	 * (teleport + orb push + spinning vortex) rather than cancelling on button release.
	 */
	bool canCancelNAttackOnRelease() const override
	{
		return !isStanceActive() && !_inEmpoweredNAttack;
	}

	void attack(ABType type) override
	{
		const bool wasEmpoweredReady =
			(type == NAttack && isStanceActive() && !_spcAttackType3.empty() &&
			 (_state == State::IDLE || _state == State::WALK));
		StanceShinobi::attack(type);
		if (wasEmpoweredReady && _state == State::NATTACK)
			_inEmpoweredNAttack = true;
	}

	void update(float dt) override
	{
		StanceShinobi::update(dt);
		if (_inEmpoweredNAttack && _state != State::NATTACK)
			_inEmpoweredNAttack = false;
	}

	/**
	 * The empowered nAttack is one full combo. End the skill03 stance the moment that
	 * animation finishes, instead of letting the buff run for its whole duration.
	 */
	void idle() override
	{
		_inEmpoweredNAttack = false;
		if (_state == State::NATTACK && isStanceActive() && !_spcAttackType3.empty())
			setActionResume();
		CharacterBase::idle();
	}

protected:
	bool aiEngageHero() override
	{
		if (aiOpenStance(3, 240.0f))
			return true;
		return StanceShinobi::aiEngageHero();
	}

private:
	bool _inEmpoweredNAttack = false;
};
