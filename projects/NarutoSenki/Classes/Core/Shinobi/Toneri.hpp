#pragma once
#include "GenericShinobi.hpp"

/**
 * Toneri — Tenseigan Chakra Mode (MWF Kushina replacement via `narsen import --replace`).
 * Own class (player & COM); caps wide Silver/Golden Wheel VFX canvases to visible strike reach.
 */
class Toneri : public GenericShinobi
{
public:
	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
			return MIN(drawn, front ? 80.0f : 36.0f);
		if (_state == State::OATTACK || _state == State::O2ATTACK)
			return MIN(drawn, front ? 320.0f : 80.0f);
		return MIN(drawn, front ? 210.0f : 72.0f);
	}
};
