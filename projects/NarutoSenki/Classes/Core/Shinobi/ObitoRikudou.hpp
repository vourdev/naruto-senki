#pragma once
#include "GenericShinobi.hpp"

/**
 * ObitoRikudou — Ten-Tails Jinchuriki Obito (restored & re-packed via ./tools/narsen import),
 * transforming into ObitoZetsu at the end of skill05. Both forms use GenericShinobi's per-form
 * data-driven AI profile built from the active XML stats.
 *
 * Kit (Resources/Unit/Ninja/ObitoRikudou/ObitoRikudou.xml -> ObitoZetsu.xml):
 *   ObitoRikudou: skill01 Summon (ObitoRikudouJibaku) cd 10; skill02 abAttack cd 15;
 *     skill03 aAttack reach 160 cd 25 (SansyoBlue/Shoryu); skill04 aAttack ougi1 (Tuji);
 *     skill05 aAttack ougi2 -> setTransform -> ObitoZetsu.
 *   ObitoZetsu (transform, inherits base HP): skill01..03 melee/charge combos; skill04 teleport;
 *     skill05 Gedo/Jibaku ougi.
 */
class ObitoRikudou : public GenericShinobi
{
public:
	// Cap wide effect canvases so ObitoRikudou & ObitoZetsu cannot strike off-screen or far behind.
	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
			return MIN(drawn, front ? 115.0f : 42.0f);
		return MIN(drawn, front ? 240.0f : 72.0f);
	}

protected:
	/** Transform into ObitoZetsu when engaged and still healthy (never while retreating). */
	bool aiEngageHero() override
	{
		if (aiFlag(5, AiProfiles::kTransform) && getHpPercent() > 0.5f && aiCastIfReady(5, "transform", 220.0f))
			return true;
		return GenericShinobi::aiEngageHero();
	}
};
