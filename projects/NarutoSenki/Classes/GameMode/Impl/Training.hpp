#pragma once
#include "GameMode/IGameModeHandler.hpp"

class ModeTraining : public IGameModeHandler
{
private:
	bool isAddCallback = false;

public:
	bool dummyAIEnabled = false;

	void init() override
	{
		CCLOG("Enter Training (Practice) mode.");

		isAddCallback = false;
		dummyAIEnabled = false;
		gd.isHardCore = false;
		skipInitFlogs = true;
		setFlog(false, false);
		setTower(false, false);
	}

	void onInitHeros() override
	{
		clearHeroArray();

		Group pGroup = Group::Konoha;
		Group dGroup = Group::Akatsuki;
		setPlayerTeamByGroup(pGroup);

		auto playerHero = getSelectedOrRandomHero();
		addHero(playerHero, Role::Player, pGroup);

		// Add Dummy practice target
		addHero("Dummy", Role::Com, dGroup);
	}

	void onGameStart() override
	{
	}

	void onGameOver() override
	{
	}

	void onCharacterInit(CharacterBase *c) override
	{
		if (c->isPlayer())
		{
			c->setPosition(Vec2(1460, 80));
			c->setSpawnPoint(Vec2(1460, 80));
			c->_isFlipped = false;
			c->setFlipX(false);
		}
		else if (c->isCom())
		{
			// Position Dummy directly across from the player at the center of the map, facing left
			c->setPosition(Vec2(1610, 80));
			c->setSpawnPoint(Vec2(1610, 80));
			c->_isFlipped = true;
			c->setFlipX(true);
			c->setRebornTime(1);
		}

		if (!isAddCallback && !getGameLayer()->isHUDInit())
		{
			isAddCallback = true;
			auto layer = getGameLayer();
			layer->onHUDInitialized(
				[layer, this]()
				{
					if (!layer)
						return;
					for (auto hero : layer->_CharacterArray)
					{
						if (hero->isPlayer())
						{
							hero->setCoin(9999);
							hero->setEXP(2500);
							for (int i = 1; i < 6; i++)
								hero->changeHPbar();
							hero->setHPValue(hero->getMaxHP());
							hero->increaseAllCkrs(50000);
							hero->_isCanOugis1 = true;
							hero->_isCanOugis2 = true;
							hero->setRebornTime(2);

							layer->getHudLayer()->setEXPLose();
							layer->getHudLayer()->coinLabel->setString(to_cstr(hero->getCoin()));
							layer->getHudLayer()->skill4Button->unLock();
							layer->getHudLayer()->skill5Button->unLock();
						}
						else if (hero->isCom())
						{
							hero->setMaxHPValue(50000, false);
							hero->setHPValue(50000, false);
							if (!this->dummyAIEnabled)
							{
								hero->unschedule(schedule_selector(CharacterBase::setAI));
								hero->idle();
							}
						}
					}
				});
		}
	}

	void onCharacterDead(CharacterBase *c) override
	{
		if (c)
		{
			c->setRebornTime(1);
		}
	}

	void onCharacterReborn(CharacterBase *c) override
	{
		if (c->isPlayer())
		{
			c->setPosition(Vec2(1460, 80));
			c->_isFlipped = false;
			c->setFlipX(false);
			c->setHPValue(c->getMaxHP());
			c->increaseAllCkrs(50000);
			c->_isCanOugis1 = true;
			c->_isCanOugis2 = true;
		}
		else if (c->isCom())
		{
			c->setPosition(Vec2(1610, 80));
			c->_isFlipped = true;
			c->setFlipX(true);
			c->setMaxHPValue(50000, false);
			c->setHPValue(50000, false);
			if (!dummyAIEnabled)
			{
				c->unschedule(schedule_selector(CharacterBase::setAI));
				c->idle();
			}
		}
	}
};
