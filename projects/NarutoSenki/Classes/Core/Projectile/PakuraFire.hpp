#pragma once
#include "Bullet.hpp"

/**
 * Pakura's stance fire (skill12: PakuraYado / PakuraSoba / PakuraBakso). The Pakura_Panas_*
 * art sits on a 430x215 canvas authored for the feet anchor heroes use; with the bullet's
 * default centre anchor the flames were drawn ~107 px below Pakura.
 */
class PakuraFire : public Bullet
{
public:
	CREATE_FUNC(PakuraFire);

	void onSpawn(CharacterBase *caster) override
	{
		setAnchorPoint(Vec2(0.5f, 0));
		Bullet::onSpawn(caster);
	}
};
