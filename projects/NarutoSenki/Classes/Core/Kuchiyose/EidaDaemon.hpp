#pragma once
#include "Parents.hpp"

class EidaDaemon : public GuardianPuppet
{
public:
	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
			return MIN(drawn, front ? 64.0f : 32.0f);
		return MIN(drawn, front ? 160.0f : 64.0f);
	}

protected:
	int riderAttackValue() const override { return 1960; }
};
