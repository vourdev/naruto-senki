#pragma once
#include "StanceShinobi.hpp"

/**
 * Pain (Ronin Samurai) — V7 package "Pain Ronin Samurai" by JamesXGaming (ships in the Jugo
 * slot), imported 2026-12-01 into Resources/Unit/Ninja/PainRoninSamurai.
 *
 * Kit: 20 actions (skill06-12 are the buffed/transform actions used by setBuff 17), five melee
 * Mon PainRoninSamuraiRoninMonster1..5 and 18 Projectile XMLs (banners, arena tiles, slashes).
 * setOugis was appended to skill05 (the pack ships without it).
 *
 * skill03 is cBuff 17: skill10/11/12 are the stance idle/walk/nAttack (200 damage, reach 110).
 * Its duration (attackRangeY) used to be 64 s against a 20 s cd; it is now 20 s.
 */
class PainRoninSamurai : public StanceShinobi
{
public:
	// Raise HP bar clear of his tall samurai conical hat across base and stance forms.
	float getHpBarHeightOffset() const override { return 18.0f; }
};
