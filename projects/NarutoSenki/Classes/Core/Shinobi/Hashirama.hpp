#pragma once
#include "StanceShinobi.hpp"

/**
 * Hashirama — own class (player and COM).
 *
 * Kit (Resources/Unit/Ninja/Hashirama/Hashirama.xml):
 *   Hashirama: skill01: cAttack reach 190 cd 10; skill02: aAttack reach 216 cd 15;
 *     skill03: cBuff 17 reach 0, 25 s [wood-style stance]; skill04: aAttack reach 216 cd 1;
 *     skill05: aAttack reach 232 cd 1 [setTransform]
 *   SageHashirama (transform): skill01 Summon reach 64; skill02 cAttack reach 210;
 *     skill03/04/05 aAttack.
 *
 * skill03 shipped as attackType "spBuff", which CharacterBase::setBuff has no branch for, so the
 * buff (and its skill10/11/12 art: 1-frame stance idle, 6-frame walk, aAttack) did nothing. It is
 * now cBuff 17: the stance actions become Idle/Walk/nAttack for attackRangeY (25 s = its cd).
 */
class Hashirama : public StanceShinobi
{

protected:
	/** Wood-style stance at mid range, then fight with the stance nAttack; Sage transform is generic. */
	bool aiEngageHero() override
	{
		if (aiOpenStance(3, 260.0f))
			return true;
		return StanceShinobi::aiEngageHero();
	}
};
