#pragma once
#include "GenericShinobi.hpp"

/**
 * Delta — Kara Inners (MWF Yamato slot), imported via `./narsen import`.
 * Skill05 ends with setCommand:setDead (self-destruct finisher). COM gates Ougi 2 via
 * aiCanCast(5) so AI only triggers suicide finisher at close range under desperation/kill-trade.
 */
class Delta : public GenericShinobi
{
protected:
	bool aiCanCast(int skill) override
	{
		if (!GenericShinobi::aiCanCast(skill))
			return false;
		if (skill == 5)
		{
			if (!_mainTarget || _mainTarget->getDEF() >= 5000)
				return false;
			if (abs(getDistanceToTarget().x) > 140.0f)
				return false;
			return getHpPercent() <= 0.35f || _mainTarget->getHpPercent() <= 0.55f;
		}
		return true;
	}
};
