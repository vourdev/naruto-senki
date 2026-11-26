#pragma once
#include "SasukeSusano.hpp"

class ShindenSusano : public SasukeSusano
{
public:
	CREATE_FUNC(ShindenSusano);

protected:
	Vec2 attachOffset(CharacterBase *caster) const override
	{
		float cx = caster->getContentSize().width > 0.0f ? caster->getContentSize().width * 0.5f : 32.5f;
		return Vec2(cx, -10);
	}
};
