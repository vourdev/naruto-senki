#pragma once
#include "StanceShinobi.hpp"

class MinatoHokage : public StanceShinobi
{
public:
	// Both MinatoHokage (KCM stance & skills) and MinatoEdoKcm use wide asymmetric canvases;
	// measure reach from the drawn sprite extent and keep NATTACK/stance basic combos melee-ranged.
	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
		{
			const float cap = front ? 105.0f : 42.0f;
			return MIN(drawn, cap);
		}
		return drawn;
	}
};
