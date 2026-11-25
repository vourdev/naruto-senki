#pragma once
#include "Element.h"
#include "Defines.h"

/**
 * Parameterized Monster base for custom spawn behaviors.
 */
class CustomSpawnMonster : public Monster
{
public:
	bool hasCustomSpawn() const override { return true; }
};

class OffsetAttackMonster : public CustomSpawnMonster
{
protected:
	void spawnWithOffset(CharacterBase *caster, float dx, float dy, bool trackInCaster, bool useOriginY = false)
	{
		float y = useOriginY ? (caster->_originY ? caster->_originY : caster->getPositionY()) : (caster->getPositionY() + dy);
		if (dx != 0.0f || dy != 0.0f || useOriginY)
			setPosition(Vec2(caster->getPositionX() + (caster->_isFlipped ? -dx : dx), y));
		if (trackInCaster)
			caster->addMonEntry(this);
		attack(NAttack);
		getGameLayer()->addChild(this, -getPositionY());
	}
};
