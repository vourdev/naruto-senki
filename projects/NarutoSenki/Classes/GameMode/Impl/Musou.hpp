#pragma once
#include "GameMode/IGameModeHandler.hpp"

// Musou: one player versus endless waves of respawning enemies.
// The player is locked to MadaraMusou by SelectLayer, enemies keep coming
// until the player dies; there is no tower or flog objective.
class ModeMusou : public IGameModeHandler
{
private:
	bool isAddCallback = false;
	bool isGameOver = false;
	int nextBuffKills = 8;

public:
	void init() override
	{
		CCLOG("Enter Musou mode.");

		isAddCallback = false;
		isGameOver = false;
		nextBuffKills = 8;

		gd.enableGear = false;
		gd.isHardCore = true;
		skipInitFlogs = true;
		setFlog(false, false);
		setTower(false, false);
	}

	void onInitHeros() override
	{
		clearHeroArray();

		playerGroup = Group::Konoha;
		gd.playerGroup = playerGroup;
		gd.isRandomChar = false;

		const char *playerHero = (selectLayer && selectLayer->_playerSelect)
									 ? selectLayer->_playerSelect
									 : HeroEnum::MadaraMusou;
		addHero(playerHero, Role::Player, playerGroup);

		vector<string> excluded = {HeroEnum::MadaraMusou};
		for (int i = 0; i < 3; ++i)
			addHero(getRandomHeroExceptAll(excluded, HeroEnum::ImmortalSasuke), Role::Com, Group::Akatsuki);
	}

	void onGameStart() override
	{
	}

	void onGameOver() override
	{
	}

	void onCharacterInit(CharacterBase *c) override
	{
		if (!c)
			return;

		if (c->isPlayer())
		{
			c->setCoin(0);
			c->setEXP(0);
			c->setRebornTime(999);
			c->increaseAllCkrs(15000);
		}
		else if (c->getRole() == Role::Com && c->getGroup() != playerGroup)
		{
			// Wave enemies are tougher than their versus-mode versions.
			c->setMaxHPValue(c->getMaxHP() * 2, false);
			c->setHPValue(c->getMaxHP(), false);
			c->setRebornTime(3);
		}

		if (!isAddCallback && !getGameLayer()->isHUDInit())
		{
			isAddCallback = true;
			auto layer = getGameLayer();
			layer->onHUDInitialized(
				[layer]()
				{
					if (!layer || !layer->getHudLayer() || !layer->currentPlayer)
						return;

					auto player = layer->currentPlayer;
					for (int i = 1; i < 6; ++i)
						player->changeHPbar();
					player->setHPValue(player->getMaxHP());
					player->setRebornTime(999);

					layer->getHudLayer()->coinLabel->setString(to_cstr(player->getCoin()));
					layer->getHudLayer()->killLabel->setString("0");
				});
		}
	}

	void onCharacterDead(CharacterBase *c) override
	{
		if (!c || isGameOver)
			return;

		auto layer = getGameLayer();
		if (!layer)
			return;

		if (c->isPlayer())
		{
			isGameOver = true;
			c->enableReborn = false;
			layer->onGameOver(false);
			return;
		}

		if (c->getRole() != Role::Com || c->getGroup() == playerGroup)
			return;

		// Enemies always come back; the run only ends when the player falls.
		c->enableReborn = true;
		c->setRebornTime(3);

		auto player = layer->currentPlayer;
		int kills = player ? player->getKillNum() : 0;
		if (kills < nextBuffKills)
			return;

		nextBuffKills += 8;
		for (auto hero : layer->_CharacterArray)
		{
			if (!hero || hero == c || hero->getRole() != Role::Com ||
				hero->getGroup() == playerGroup || hero->getState() == State::DEAD)
				continue;

			hero->setMaxHPValue(hero->getMaxHP() + 1200, false);
			hero->setHPValue(hero->getMaxHP(), false);
			hero->setNAttackValue(hero->getNAttackValue() + 80);
		}
	}

	void onCharacterReborn(CharacterBase *c) override
	{
		if (c && c->getRole() == Role::Com)
			c->increaseAllCkrs(5000);
	}
};
