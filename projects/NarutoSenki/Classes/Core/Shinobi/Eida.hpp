#pragma once
#include "Chiyo.hpp"
#include "Kuchiyose/EidaDaemon.hpp"

class Eida : public GuardianMaster<EidaDaemon>
{
public:
	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
			return MIN(drawn, front ? 120.0f : 40.0f);
		return MIN(drawn, front ? 180.0f : 72.0f);
	}

protected:
	const char *guardianMasterName() const override { return HeroEnum::Eida; }
	const char *guardianCompanionName() const override { return KugutsuEnum::EidaDaemon; }
};
