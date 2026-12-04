#pragma once
#include "GenericShinobi.hpp"

/**
 * Muu — own class (player and COM), imported from the "Muu" kugutsu pack that used the
 * Kankuro slot (Karasu / Saso puppets). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Muu/Muu.xml, 13 actions; skill06-10 of the pack dropped):
 *   nAttack: nAttack dmg 90 reach 0x16 cd 0
 *   skill01: Summon (Bunretsu Fission Clone, 8s) reach 0x10 cd 15
 *   skill02: cAttack dmg 300x5 reach 60x30 cd 10
 *   skill03: cAttack dmg 122 reach 70x30 cd 15
 *   skill04: cBuff (MuuSandBall + MuuUlala) reach 0x8 cd 1
 *   skill05: cAttack dmg 400 (MuuDeidaraBom + MuuUlala) reach 60x40 cd 1
 * Summons: Mon/MuuSandBall, Mon/MuuDeidaraBom; Projectile/MuuRashiku, MuuUlala, MuuCC.
 * Audio: Audio/Muu/* (pack clips renamed from Audio/Kankuro + Audio/Mifune).
 */
class MuuClone : public Hero
{
	void perform() override
	{
		if (notFindHero(0))
		{
			if (notFindFlog(0))
			{
				if (notFindTower(0))
				{
					_mainTarget = nullptr;
				}
			}
		}

		if (_mainTarget)
		{
			Vec2 sp = getDistanceToTarget();
			if (abs(sp.x) > 32 || abs(sp.y) > 32)
			{
				walk(sp.getNormalized());
			}
			else if (isFreeState())
			{
				changeSide(sp);
				attack(NAttack);
			}
			return;
		}

		stepOn();
	}
};

class Muu : public GenericShinobi
{
public:
	Hero *createClone(int cloneTime) override
	{
		if (_master)
			return nullptr;
		replaceSummon(getName());
		auto clone = createCloneHero<MuuClone>(getName());
		_monsterArray.push_back(clone);
		return clone;
	}
};
