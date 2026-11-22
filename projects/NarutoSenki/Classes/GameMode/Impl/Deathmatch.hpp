#pragma once
#include "GameMode/IGameModeHandler.hpp"

class ModeDeathmatch : public IGameModeHandler
{
private:
	bool isAddCallback = false;
	uint8_t konohaLives = 10;
	uint8_t akatsukiLives = 10;

public:
	void init() override
	{
		CCLOG("Enter Shogi (2v2) mode.");

		isAddCallback = false;
		konohaLives = 10;
		akatsukiLives = 10;

		gd.isHardCore = true;
		setTower(true, true);
		setFlog(true, true, 12.0f);
	}

	void onInitHeros() override
	{
		initHeros(2, 2);
	}

	void onGameStart() override
	{
	}

	void onGameOver() override
	{
	}

	void onCharacterInit(CharacterBase *c) override
	{
		if (!isAddCallback && !getGameLayer()->isHUDInit())
		{
			isAddCallback = true;
			auto layer = getGameLayer();
			layer->onHUDInitialized(
				[layer]()
				{
					if (!layer)
						return;
					for (auto hero : layer->_CharacterArray)
					{
						hero->setCoin(1500);
						hero->setEXP(1000);
						for (int i = 1; i < 3; i++)
							hero->changeHPbar();
						hero->setHPValue(hero->getMaxHP());
						hero->increaseAllCkrs(15000);
						hero->setRebornTime(8);

						if (hero->isPlayer())
						{
							layer->getHudLayer()->setEXPLose();
							layer->getHudLayer()->coinLabel->setString(to_cstr(hero->getCoin()));
						}
					}
				});
		}
	}

	void onCharacterDead(CharacterBase *c) override
	{
		if (c && c->isPlayerOrCom())
		{
			uint8_t &lives = c->isKonohaGroup() ? konohaLives : akatsukiLives;
			if (lives > 0)
				lives--;
			if (lives == 0)
			{
				c->enableReborn = false;
				getGameLayer()->onGameOver(c->getGroup() != playerGroup);
			}
		}
	}

	void onCharacterReborn(CharacterBase *c) override
	{
		if (c && c->isPlayerOrCom())
		{
			c->increaseAllCkrs(5000);
		}
	}
};
