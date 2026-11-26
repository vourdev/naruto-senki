#pragma once
#include "MonCommon.hpp"

class SasukeSusano : public CustomSpawnMonster
{
public:
	CREATE_FUNC(SasukeSusano);

	void onSpawn(CharacterBase *caster) override
	{
		caster->addMonEntry(this);
		setFlipX(caster->_isFlipped);
		setAnchorPoint(Vec2(0.5f, 0));
		setPosition(attachOffset(caster));
		caster->addChild(this, -1000);
	}

protected:
	virtual Vec2 attachOffset(CharacterBase * /*caster*/) const { return Vec2(141 / 2, -6); }
};
