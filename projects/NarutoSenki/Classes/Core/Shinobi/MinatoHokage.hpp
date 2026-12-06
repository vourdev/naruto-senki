#pragma once
#include "StanceShinobi.hpp"

class MinatoHokage : public StanceShinobi
{
public:
	// MinatoEdoKcm skill frames are 430-690 px canvases with the strike on the front side only
	float getAttackReach(bool front) override
	{
		if (getName() == HeroEnum::MinatoEdoKcm && _state != State::NATTACK)
			return getDrawnAttackReach(front);
		return StanceShinobi::getAttackReach(front);
	}
};
