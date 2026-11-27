#pragma once
#include "GenericShinobi.hpp"
#include "Shinobi/Bunshin/NarutoClone.hpp"

/**
 * NarutoHokage — Adult Naruto (package "Adult Naruto", imported 2026-11-27). Own class (player and
 * COM) for both forms; AI is the data-driven GenericShinobi profile of the current form.
 *
 *   NarutoHokage: skill01 shadow clones (setClone); skill02 charge; skill03 Rasenshuriken
 *   (Mon NarutoHokageFudonSRK, FutonSRK behaviour); skill04 ougi; skill05 ougi that ends with
 *   Kurama reaching for Naruto and setTransform -> NarutoBaryon.
 *   NarutoBaryon: skill01 teleport strike; skill02 shadow clones; skill03 / skill04 attacks;
 *   skill05 the Kurama sequence as an attack (no heal).
 */
class NarutoHokage : public GenericShinobi
{
	Hero *createClone(int cloneTime) override
	{
		return createCloneHero<NarutoClone>(getName());
	}
};
