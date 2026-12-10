#pragma once
#include "GameMode/IGameModeHandler.hpp"

// 1v1: one fixed screen, no towers and no flogs. Both heroes start at Lv 6 with 5000 gold
// and face each other at the arena centre. The match lasts 3 minutes; the hero with more
// kills wins, and equal kills fall back to the higher remaining HP.
class Mode1v1 : public IGameModeHandler
{
private:
	bool isAddCallback = false;

	static constexpr int kMatchSeconds = 180;
	static constexpr float kPlayerSpawnX = 1460.0f;
	static constexpr float kComSpawnX = 1610.0f;
	static constexpr float kSpawnY = 80.0f;

public:
	void init() override
	{
		CCLOG("Enter 1 VS 1 mode.");

		isAddCallback = false;

		gd.isHardCore = true;
		gd.enableGear = true;
		skipInitFlogs = true;
		setFlog(false, false);
		setTower(false, false);
	}

	void onInitHeros() override
	{
		initHeros(1, 1);
	}

	void onGameStart() override
	{
	}

	void onGameOver() override
	{
	}

	int getMatchTimeLimitSeconds() const override
	{
		return kMatchSeconds;
	}

	void onTimeUp(GameLayer *layer) override
	{
		if (!layer)
			return;

		Hero *player = nullptr;
		Hero *com = nullptr;
		for (auto hero : layer->_CharacterArray)
		{
			if (hero->isPlayer())
				player = hero;
			else if (hero->isCom())
				com = hero;
		}
		if (!player)
			return;

		bool isWin = true;
		if (com)
		{
			const uint32_t playerKills = player->getKillNum();
			const uint32_t comKills = com->getKillNum();
			if (playerKills != comKills)
				isWin = playerKills > comKills;
			else
				isWin = player->getHpPercent() >= com->getHpPercent();
		}
		layer->onGameOver(isWin);
	}

	void onCharacterInit(CharacterBase *c) override
	{
		if (!c)
			return;
		if (c->isPlayer())
		{
			c->setPosition(Vec2(kPlayerSpawnX, kSpawnY));
			c->setSpawnPoint(Vec2(kPlayerSpawnX, kSpawnY));
			c->_isFlipped = false;
			c->setFlipX(false);
		}
		else if (c->isCom())
		{
			c->setPosition(Vec2(kComSpawnX, kSpawnY));
			c->setSpawnPoint(Vec2(kComSpawnX, kSpawnY));
			c->_isFlipped = true;
			c->setFlipX(true);
		}

		if (!isAddCallback && !getGameLayer()->isHUDInit())
		{
			isAddCallback = true;
			auto layer = getGameLayer();
			layer->onHUDInitialized(
				[layer]()
				{
					if (!layer || !layer->getHudLayer())
						return;
					for (auto hero : layer->_CharacterArray)
					{
						if (!hero || !hero->isPlayerOrCom())
							continue;

						hero->setCoin(5000);
						hero->setEXP(2500);
						for (int i = 1; i < 6; i++)
							hero->changeHPbar();
						hero->setHPValue(hero->getMaxHP(), false);
						hero->increaseAllCkrs(50000);
						hero->setRebornTime(3);

						if (hero->isPlayer())
						{
							layer->removeOugisMark(1);
							layer->removeOugisMark(2);
							layer->setCKRLose(false);
							layer->setCKRLose(true);
							layer->getHudLayer()->setEXPLose();
							layer->getHudLayer()->setHPLose(1.0f);
							layer->getHudLayer()->coinLabel->setString(to_cstr(hero->getCoin()));
							if (!hero->isEnableSkill04())
								layer->getHudLayer()->skill4Button->setLock();
							if (!hero->isEnableSkill05() && layer->getHudLayer()->skill5Button)
								layer->getHudLayer()->skill5Button->setLock();
						}
					}
				});
		}
	}

	void onCharacterDead(CharacterBase *c) override
	{
	}

	void onCharacterReborn(CharacterBase *c) override
	{
		if (!c)
			return;

		// Reborn at the same centre face-off spot, facing the opponent.
		const float x = c->isPlayer() ? kPlayerSpawnX : kComSpawnX;
		c->setPosition(Vec2(x, kSpawnY));
		c->setSpawnPoint(Vec2(x, kSpawnY));
		c->_isFlipped = !c->isPlayer();
		c->setFlipX(!c->isPlayer());
		c->increaseAllCkrs(5000);
	}
};
