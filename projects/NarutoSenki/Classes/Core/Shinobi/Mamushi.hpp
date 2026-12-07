#pragma once
#include "GenericShinobi.hpp"

// V12 Mamushi: claw melee/rushes + roots/claw Mons + claw projectiles.
// Cap behind-reach and overshoot on wide claw canvases (e.g. skill05 560px).
class Mamushi : public GenericShinobi
{
public:
	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
			return MIN(drawn, front ? 120.0f : 36.0f);
		if (_state == State::O2ATTACK)
			return MIN(drawn, front ? 260.0f : 64.0f);
		return MIN(drawn, front ? 190.0f : 64.0f);
	}
};
