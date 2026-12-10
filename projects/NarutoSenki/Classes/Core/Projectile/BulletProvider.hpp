#pragma once
#include "Bullet.hpp"
#include "Amaterasu.hpp"
#include "HiraishinKunai.hpp"
#include "PaperSrk.hpp"
#include "PaperSpear.hpp"
#include "HugeSRK.hpp"
#include "FlyKnife.hpp"
#include "TentenSRK.hpp"
#include "Shintenshin.hpp"
#include "PakuraFire.hpp"
#include "Shintenshin2.hpp"
#include "Shinkujin1.hpp"
#include "Shinkujin2.hpp"
#include "NarutoBaryonBullet.hpp"
#include "MenmaMeteorBullet.hpp"

/**
 * BulletProvider — resolves a Bullet subclass by projectile unit name.
 */
class BulletProvider
{
public:
	static Bullet *create(const string &name)
	{
		if (name == ProjectileEnum::Amaterasu) return Amaterasu::create();
		if (name == ProjectileEnum::HiraishinKunai) return HiraishinKunai::create();
		if (name == "PaperSrk") return PaperSrk::create();
		if (name == "PaperSpear") return PaperSpear::create();
		if (name == "HugeSRK") return HugeSRK::create();
		if (name == "FlyKnife") return FlyKnife::create();
		if (name == "TentenSRK") return TentenSRK::create();
		if (name == ProjectileEnum::Shintenshin) return Shintenshin::create();
		if (name == "Shintenshin2") return Shintenshin2::create();
		if (name == "PakuraYado" || name == "PakuraSoba" || name == "PakuraBakso") return PakuraFire::create();
		if (name == "Shinkujin1") return Shinkujin1::create();
		if (name == "Shinkujin2") return Shinkujin2::create();
		if (name == "NarutoBaryonLight" || name == "NarutoBaryonHirashin" ||
			name == "NarutoBaryonAura" || name == "NarutoBaryonHit" ||
			name == "NarutoBaryonBigSmoke") return NarutoBaryonBullet::create();
		if (name == "MenmaUnmaskedMenmaEnd5") return MenmaMeteorBullet::create();
		return Bullet::create();
	}
};
