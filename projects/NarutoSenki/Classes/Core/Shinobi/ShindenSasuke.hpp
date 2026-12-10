#pragma once
#include "GenericShinobi.hpp"

/**
 * ShindenSasuke — adult Sasuke ("Sasuke Adult" pack, authored in the Sai slot), imported through
 * `narsen import --replace`. The pack's ougi 2 is a fire-rain attack, so the old Susanoo
 * transformation is gone. Own class for player and COM; AI follows the GenericShinobi profile.
 *
 * The pack draws skills on 396–542 px canvases with the strike only in front of the body, so the
 * drawn extent is clamped per state: basic melee stays at blade range and skills cannot hit a
 * target behind the character.
 */
class ShindenSasuke : public GenericShinobi
{
public:
	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
			return MIN(drawn, front ? 115.0f : 32.0f);
		if (_state == State::OATTACK || _state == State::O2ATTACK)
			return MIN(drawn, front ? 240.0f : 72.0f);
		return MIN(drawn, front ? 140.0f : 48.0f);
	}
};
