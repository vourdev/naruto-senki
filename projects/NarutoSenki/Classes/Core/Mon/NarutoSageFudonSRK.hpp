#pragma once
#include "NarutoHokageFudonSRK.hpp"

/**
 * NarutoSage skill02 Rasenshuriken: same flight + Dead-action detonation as NarutoHokage's.
 * The package has no throw voice (skill02 frames already play the wind sfx), so no spawn sound.
 */
class NarutoSageFudonSRK : public NarutoHokageFudonSRK
{
public:
	CREATE_FUNC(NarutoSageFudonSRK);

	const char *spawnSound() const override { return ""; }
};
