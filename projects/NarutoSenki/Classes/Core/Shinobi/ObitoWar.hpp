#pragma once
#include "GenericShinobi.hpp"

/**
 * ObitoWar — masked Obito from the Fourth War (Tobi pack, imported through `narsen import`).
 * Own class for player and COM; AI follows the data-driven GenericShinobi profile.
 */
class ObitoWar : public GenericShinobi
{
public:
	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
			return MIN(drawn, front ? 95.0f : 40.0f);
		return MIN(drawn, front ? 240.0f : 72.0f);
	}
};
