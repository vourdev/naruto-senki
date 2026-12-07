#pragma once
#include "GenericShinobi.hpp"

/**
 * Raikage3 — Third Raikage A (MWF Danzo pack replacement via `narsen import --replace`).
 * Caps asymmetrical behind-draw reach on wide lightning canvas frames.
 */
class Raikage3 : public GenericShinobi
{
public:
	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
			return MIN(drawn, front ? 120.0f : 36.0f);
		if (_state == State::OATTACK || _state == State::O2ATTACK)
			return MIN(drawn, front ? 220.0f : 72.0f);
		return MIN(drawn, front ? 200.0f : 64.0f);
	}
};
