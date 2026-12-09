#pragma once
#include "Bullet.hpp"

/**
 * NarutoBaryon projectiles: keeps spawn height fixed to Baryon's idle center (52 px) or
 * feet ground line (Light pillar) instead of Bullet::onSpawn reading caster->getContentSize().height / 2
 * from whichever giant skill sheet frame (up to 508 px tall) is active when the bullet spawns.
 */
class NarutoBaryonBullet : public Bullet
{
public:
	CREATE_FUNC(NarutoBaryonBullet);

	void onSpawn(CharacterBase *caster) override
	{
		const float baseY = caster->_originY ? caster->_originY : caster->getPositionY();
		const float spawnX = caster->getPositionX() + (caster->_isFlipped ? -32.0f : 32.0f);
		if (getName() == "NarutoBaryonLight")
		{
			setAnchorPoint(Vec2(0.5f, 0));
			setPosition(Vec2(spawnX, baseY - 24.0f));
		}
		else
		{
			setPosition(Vec2(spawnX, baseY + 52.0f));
		}
		attack(NAttack);
		setMove(192, 2.0f, false);
	}
};
