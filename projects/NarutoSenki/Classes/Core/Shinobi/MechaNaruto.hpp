#pragma once
#include "GenericShinobi.hpp"

// MechaNaruto — imported from MechaNaruto (Tobi slot), 13 actions (Idle..skill05).
// Capped behind-reach prevents wide fire/Kurama beams (Skill04/05) hitting enemies behind caster.
class MechaNaruto : public GenericShinobi
{
public:
	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
			return MIN(drawn, front ? 64.0f : 36.0f);
		if (_state == State::O2ATTACK)
			return MIN(drawn, front ? 280.0f : 72.0f);
		return MIN(drawn, front ? 240.0f : 64.0f);
	}
};
