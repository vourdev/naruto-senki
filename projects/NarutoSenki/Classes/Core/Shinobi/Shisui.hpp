#pragma once
#include "SusanooShinobi.hpp"

/**
 * Shisui — V5 kit (package "Shisui", shipped in the Shikamaru slot; imported 2026-11-30 with
 * ./narsen import --replace). Own class (player and COM); AI is the data-driven GenericShinobi profile.
 *
 * Kit (Resources/Unit/Ninja/Shisui/Shisui.xml):
 *   skill01 Body Flicker dash strike (blue afterimage); skill02 Katon fireball dropped from the air
 *   (findTarget + setTransport); skill03 flaming tanto slashes; skill04 ougi 1 Mangekyo eye flash
 *   (Mon ShisuiKageBom, behaviour Effect, catch hit) then a Katon fire stream; skill05 ougi 2 =
 *   20 s green Perfect Susanoo mode (cBuff 18): hand seals, green Susanoo transform
 *   (ShisuiSusanoo_*), then idle/walk/nAttack swap to the Susanoo (skill09/skill12/skill11)
 *   with +5000 DEF and ougi buttons locked.
 */
class Shisui : public SusanooShinobi
{
protected:
	int baseNAttackRangeX() const override { return 0; }
	int baseNAttackRangeY() const override { return 16; }
};
