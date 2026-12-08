#pragma once
#include "GenericShinobi.hpp"

// JinpachiMunashi — Seven Ninja Swordsmen of the Mist (Shibuki), imported from Konan slot.
// skill01 summons Mon JinpachiMunashiBoomKertas (Effect + findTarget/setTransport burst).
class JinpachiMunashi : public GenericShinobi
{
public:
	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
			return MIN(drawn, front ? 72.0f : 36.0f);
		if (_state == State::O2ATTACK)
			return MIN(drawn, front ? 240.0f : 64.0f);
		return MIN(drawn, front ? 200.0f : 64.0f);
	}
};
