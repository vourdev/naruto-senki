#pragma once
#include "GenericShinobi.hpp"

// V12 Namida Suzumeno: Suiton projectiles/waves + crying soundbeam (skill05 670px).
// Keep behind-reach compact and cap wide beam/wave hitboxes to visible strikes.
class Namida : public GenericShinobi
{
public:
	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
			return MIN(drawn, front ? 64.0f : 36.0f);
		if (_state == State::O2ATTACK)
			return MIN(drawn, front ? 320.0f : 72.0f);
		return MIN(drawn, front ? 220.0f : 72.0f);
	}
};
