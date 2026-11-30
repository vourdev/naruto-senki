#pragma once
#include "NarutoHokageFudonSRK.hpp"

/**
 * BorutoAdult skill03 Wind-Release Rasenshuriken (package Mon "FudonSRK").
 * Same flight / Y-homing / detonation as NarutoHokageFudonSRK; only the throw sound differs.
 */
class BorutoAdultFudonSRK : public NarutoHokageFudonSRK
{
public:
	CREATE_FUNC(BorutoAdultFudonSRK);

	const char *spawnSound() const override { return "Audio/BorutoAdult/RasenShurikenWalk.ogg"; }
};
