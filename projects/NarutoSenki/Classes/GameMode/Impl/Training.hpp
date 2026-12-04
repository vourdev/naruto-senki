#pragma once
#include "GameMode/IGameModeHandler.hpp"

class ModeTraining : public IGameModeHandler
{
private:
	bool isAddCallback = false;

public:
	bool dummyAIEnabled = false;
	string selectedComHero = HeroEnum::Naruto;
	bool isDummyAIEnabled() const override { return dummyAIEnabled; }

	void init() override
	{
		CCLOG("Enter Training (Practice) mode.");

		isAddCallback = false;
		dummyAIEnabled = false;
		selectedComHero = HeroEnum::Naruto;
		gd.enableGear = true;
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

		// Default sparring partner is Naruto unless changed in Training.
		const char *comName = selectedComHero.empty() ? HeroEnum::Naruto : selectedComHero.c_str();
		addHero(comName, Role::Com, dGroup);
	}

	void onGameStart() override
	{
		auto layer = getGameLayer();
		if (!layer)
			return;
		for (auto hero : layer->_CharacterArray)
		{
			if (hero && hero->isCom())
			{
				if (!dummyAIEnabled)
				{
					hero->unschedule(schedule_selector(CharacterBase::setAI));
					hero->idle();
				}
				else
				{
					hero->doAI();
				}
			}
		}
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
			c->setCoin(5000);
			c->setRebornTime(2);
			c->setLV(6);
			c->setEXP(2500);
			c->setMaxHPValue(c->getMaxHP() + 3000, false);
			c->setHPValue(c->getMaxHP(), false);
			c->setNAttackValue(c->getNAttackValue() + 45);
			c->setCKR(45000);
			c->setCKR2(50000);
			c->_isCanOugis1 = true;
			c->_isCanOugis2 = true;
		}
		else if (c->isCom())
		{
			// Position Naruto directly across from the player at the center of the map, facing left
			c->setPosition(Vec2(1610, 80));
			c->setSpawnPoint(Vec2(1610, 80));
			c->_isFlipped = true;
			c->setFlipX(true);
			c->setRebornTime(2);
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
							hero->setCoin(5000);
							hero->setRebornTime(2);
							hero->setLV(6);
							hero->setEXP(2500);
							hero->setCKR(45000);
							hero->setCKR2(50000);
							hero->_isCanOugis1 = true;
							hero->_isCanOugis2 = true;
							layer->removeOugisMark(1);
							layer->removeOugisMark(2);
							layer->setCKRLose(false);
							layer->setCKRLose(true);
							if (hero->_hpBar)
							{
								auto frame = getSpriteFrame("hp_bottom6.png");
								if (frame)
									hero->_hpBar->setBottomFrame(frame);
							}
							if (layer->getHudLayer())
							{
								layer->getHudLayer()->coinLabel->setString(to_cstr(hero->getCoin()));
							}
						}
						else if (hero->isCom())
						{
							if (!this->dummyAIEnabled)
							{
								hero->unschedule(schedule_selector(CharacterBase::setAI));
								hero->idle();
							}
							else
							{
								hero->doAI();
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
			c->setRebornTime(2);
		}
	}

	void onCharacterReborn(CharacterBase *c) override
	{
		if (c->isPlayer())
		{
			c->setPosition(Vec2(1460, 80));
			c->_isFlipped = false;
			c->setFlipX(false);
			c->setLV(6);
			c->setEXP(2500);
			c->setHPValue(c->getMaxHP(), false);
			c->setCKR(45000);
			c->setCKR2(50000);
			c->_isCanOugis1 = true;
			c->_isCanOugis2 = true;
		}
		else if (c->isCom())
		{
			c->setPosition(Vec2(1610, 80));
			c->_isFlipped = true;
			c->setFlipX(true);
			c->setHPValue(c->getMaxHP(), false);
			if (!dummyAIEnabled)
			{
				c->unschedule(schedule_selector(CharacterBase::setAI));
				c->idle();
			}
			else
			{
				c->doAI();
			}
		}
	}
};
