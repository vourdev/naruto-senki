#pragma once
#include "Bullet.hpp"

/**
 * MenmaUnmaskedMenmaEnd5 (Kurama meteor barrage): spawns grounded in front of the caster
 * instead of Bullet::onSpawn lifting by half of Kurama's giant sprite height and flying
 * +192 px horizontally, and lives >= 2.3s so all 22 BijuDama frames finish through setDetonation.
 */
class MenmaMeteorBullet : public Bullet
{
public:
	CREATE_FUNC(MenmaMeteorBullet);

	void onSpawn(CharacterBase *caster) override
	{
		if (!caster)
		{
			dealloc();
			return;
		}
		constexpr float kOffsetX = 120.0f;
		constexpr float kDuration = 2.35f;
		const float baseY = caster->_originY ? caster->_originY : caster->getPositionY();
		const float spawnX = caster->getPositionX() + (caster->_isFlipped ? -kOffsetX : kOffsetX);
		setAnchorPoint(Vec2(0.5f, 0));
		setPosition(Vec2(spawnX, baseY));
		attack(NAttack);
		runAction(newSequence(DelayTime::create(kDuration),
							  CallFunc::create([this]() { dealloc(); })));
	}
};
