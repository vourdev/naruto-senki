#pragma once
#include "GameMode/IGameModeHandler.hpp"

class ModeBoss : public IGameModeHandler
{
public:
	void init() override
	{
		CCLOG("Enter Boss mode.");

		gd.isHardCore = false;
	}

	void onInitHeros() override
	{
		initHeros(3, 1);
	}

	void onGameStart() override
	{
	}

	void onGameOver() override
	{
	}

	void onCharacterInit(CharacterBase *c) override
	{
		if (c->getRole() == Role::Com && c->getGroup() != playerGroup)
		{
			c->setMaxHPValue(c->getMaxHP() * 3, false);
			c->setHPValue(c->getMaxHP(), false);
			c->increaseAllCkrs(50000);
		}
	}

	void onCharacterDead(CharacterBase *c) override
	{
	}

	void onCharacterReborn(CharacterBase *c) override
	{
	}
};
