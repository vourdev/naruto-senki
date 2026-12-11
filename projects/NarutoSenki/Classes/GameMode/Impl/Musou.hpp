#pragma once
#include "GameMode/IGameModeHandler.hpp"

// Musou: one player on a single screen against endless frog waves from both edges.
// The player starts at Lv 1 with no gear and no towers; killing frogs gives EXP, so the
// ougi buttons unlock during the run. 3 minutes of survival wins, dying loses.
class ModeMusou : public IGameModeHandler
{
private:
	bool isAddCallback = false;
	bool isGameOver = false;

	static constexpr int kMatchSeconds = 180;
	static constexpr int kMaxActiveFlogs = 12;
	static constexpr int kFlogsPerSide = 5;
	static constexpr float kWaveInterval = 8.0f;
	// Musou frogs are a little tougher than lane frogs (3000 HP / 20 damage in Unit/Flog/*.xml)
	static constexpr float kFlogHpScale = 1.5f;
	static constexpr float kFlogDamageScale = 1.5f;

	void spawnFlog(GameLayer *layer, const char *name, float x, int lane, int lanes, bool flip)
	{
		auto *flog = Flog::create();
		flog->setID(name, Role::Flog, Group::Akatsuki);
		const uint32_t hp = static_cast<uint32_t>(flog->getMaxHP() * kFlogHpScale);
		flog->setMaxHPValue(hp, false);
		flog->setHPValue(hp, false);
		flog->setNAttackValue(static_cast<uint32_t>(flog->getNAttackValue() * kFlogDamageScale));
		const float y = lanes > 1 ? 48.0f + (144.0f - 48.0f) * lane / (lanes - 1) : 96.0f;
		flog->_mainPosY = y;
		flog->setPosition(Vec2(x, y));
		flog->setFlipX(flip);
		flog->_isFlipped = flip;
		flog->setHPbar();
		flog->idle();
		flog->doAI();
		layer->_AkatsukiFlogArray.push_back(flog);
		layer->addChild(flog, -int(y));
	}

public:
	void init() override
	{
		CCLOG("Enter Musou mode.");

		isAddCallback = false;
		isGameOver = false;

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
									 : HeroEnum::MadaraEMS;
		addHero(playerHero, Role::Player, playerGroup);
	}

	void onGameStart() override
	{
		auto layer = getGameLayer();
		if (!layer)
			return;
		spawnFrogWave(layer);
		layer->schedule(schedule_selector(GameLayer::updateMusouWaves), kWaveInterval);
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
		if (!layer || isGameOver)
			return;
		isGameOver = true;
		layer->onGameOver(true);
	}

	// Spawn one wave on both arena edges, never more than kMaxActiveFlogs alive at once.
	void spawnFrogWave(GameLayer *layer)
	{
		if (!layer || isGameOver)
			return;

		int alive = 0;
		for (auto *f : layer->_KonohaFlogArray)
			if (f && f->getState() != State::DEAD)
				alive++;
		for (auto *f : layer->_AkatsukiFlogArray)
			if (f && f->getState() != State::DEAD)
				alive++;

		const int budget = MAX(0, kMaxActiveFlogs - alive);
		if (budget <= 0)
			return;

		float minX = 0.0f, maxX = 0.0f;
		GameLayer::getArenaBoundsX(layer, minX, maxX, 24.0f);

		const int leftCount = MIN(kFlogsPerSide, (budget + 1) / 2);
		const int rightCount = MIN(kFlogsPerSide, budget - leftCount);
		for (int i = 0; i < leftCount; ++i)
			spawnFlog(layer, FlogEnum::KotetsuFlog, minX + 16.0f, i, leftCount, false);
		for (int i = 0; i < rightCount; ++i)
			spawnFlog(layer, FlogEnum::FemalePainFlog, maxX - 16.0f, i, rightCount, true);
	}

	void onCharacterInit(CharacterBase *c) override
	{
		if (!c)
			return;

		if (c->isPlayer())
		{
			c->setPosition(Vec2(GameLayer::kTrainingArenaCenterX, 80.0f));
			c->setSpawnPoint(Vec2(GameLayer::kTrainingArenaCenterX, 80.0f));
			c->setCoin(0);
			c->setEXP(0);
			c->setLV(1);
			c->setRebornTime(999);
			c->increaseAllCkrs(15000);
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
					player->setRebornTime(999);
					layer->getHudLayer()->coinLabel->setString(to_cstr(player->getCoin()));
					layer->getHudLayer()->updateMusouKills(player->_flogNum);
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
		}
	}

	void onCharacterReborn(CharacterBase *c) override
	{
		if (c && c->isPlayer())
			c->increaseAllCkrs(5000);
	}
};
