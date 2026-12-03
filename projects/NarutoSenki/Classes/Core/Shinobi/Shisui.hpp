#pragma once
#include "GenericShinobi.hpp"

/**
 * Shisui — V5 kit (package "Shisui", shipped in the Shikamaru slot; imported 2026-11-30 with
 * ./narsen import --replace). Own class (player and COM); AI is the data-driven GenericShinobi profile.
 *
 * Kit (Resources/Unit/Ninja/Shisui/Shisui.xml):
 *   skill01 Body Flicker dash strike (blue afterimage); skill02 Katon fireball dropped from the air
 *   (findTarget + setTransport); skill03 flaming tanto slashes; skill04 ougi 1 Mangekyo eye flash
 *   (Mon ShisuiKageBom, behaviour Effect, catch hit) then a Katon fire stream; skill05 ougi 2 green
 *   Susanoo strike (setOugis).
 * The previous kit's Mons Kotoamatsukami1 / GroundBreak and Projectile Kotoamatsukami were removed.
 */
class Shisui : public GenericShinobi
{
};
