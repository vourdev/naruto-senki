#include "GameOver.h"
#include "UI/NswosTheme.hpp"
#include "Utils/Diagnostics.hpp"
#include "GameLayer.h"
#include "Core/Hero.hpp"
#include "GameMode/GameModeImpl.h"
#include "Data/CharacterRegistry.h"

GameOver::GameOver()
{
	_isWin = false;
	finnalScore = 0;
}

GameOver::~GameOver()
{
	AnimationCache::purgeSharedAnimationCache();
	SpriteFrameCache::sharedSpriteFrameCache()->removeUnusedSpriteFrames();
	TextureCache::sharedTextureCache()->removeUnusedTextures();
}

bool GameOver::init(RenderTexture *snapshoot)
{
	nswos::overrideFrames(); // new art for this screen's Kenshin frames
	RETURN_FALSE_IF(!Layer::init());

	SimpleAudioEngine::sharedEngine()->stopAllEffects();
	SimpleAudioEngine::sharedEngine()->stopBackgroundMusic(true);

	auto bgTexture = snapshoot->getSprite()->getTexture();
	auto bg = Sprite::createWithTexture(bgTexture);
	bg->setAnchorPoint(Vec2(0, 0));
	bg->setFlipY(true);
	addChild(bg, 0);

	auto blend = LayerColor::create(ccc4(0, 0, 0, 150), winSize.width, winSize.height);
	addChild(blend, 1);

	result_bg = nswos::sprite("result/bg", 0.76f);
	if (!result_bg)
	{
		// the legacy gameover_bg frame was removed with the legacy UI; an empty node keeps the layout
		Diagnostics::logMissingTexture("GameOver", nswos::path("result/bg").c_str());
		result_bg = Sprite::create();
	}
	const float targetScale = result_bg->getScale();
	result_bg->setScale(targetScale * 0.5f);
	result_bg->setPosition(Vec2(winSize.width / 2, winSize.height / 2));
	addChild(result_bg, 4);

	auto su = ScaleTo::create(0.2f, targetScale);
	auto call = CallFunc::create(std::bind(&GameOver::listResult, this));
	auto seq = newSequence(su, call);
	result_bg->runAction(seq);

	return true;
}

void GameOver::onEnter()
{
	Layer::onEnter();
	setKeypadEnabled(true);
}

void GameOver::onExit()
{
	setKeypadEnabled(false);
	Layer::onExit();
}

void GameOver::keyBackClicked()
{
	if (exitLayer)
	{
		onCancel(nullptr);
		return;
	}
	onBackToMenu(nullptr);
}

void GameOver::listResult()
{
	if (nswos::options::isVoiceEnabled())
	{
		if (getGameLayer()->_isHardCoreGame)
			SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/battle_over1.ogg");
		else
			SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/battle_over.ogg");
	}

	const float panelW = result_bg->getContentSize().width * result_bg->getScaleX();
	const float panelH = result_bg->getContentSize().height * result_bg->getScaleY();
	const float panelLeft = result_bg->getPositionX() - panelW * 0.5f;
	const float panelBot = result_bg->getPositionY() - panelH * 0.5f;
	const float panelTop = panelBot + panelH;
	const float s = panelW / 690.0f; // raw gameover_bg.png is 690x269

	constexpr const char *kResultFont = nswos::kFont;

	// Top-left spiral back button (no top header bar or close button)
	auto backItem = nswos::imageItem("menu/back_btn", "menu/back_btn", 0.12f, this, menu_selector(GameOver::onBackToMenu));
	auto backMenu = Menu::create(backItem, nullptr);
	backMenu->setPosition(Vec2(nswos::u(24), winSize.height - nswos::u(18)));
	addChild(backMenu, 10);

	auto currPlayer = getGameLayer()->currentPlayer;
	string playerUiName = currPlayer->getName();

	// Gather eligible scoreboard characters so listBg_mode1..4 matches actual team sizes
	std::vector<CharacterBase *> konohaHeroes;
	std::vector<CharacterBase *> akatsukiHeroes;
	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (hero->isClone() ||
			hero->isSummon() ||
			hero->isKugutsu() ||
			hero->isGuardian() ||
			hero->getName() == "Dummy" ||
			hero->getName() == "Dummy1" ||
			hero->getName() == "Dummy2")
		{
			continue;
		}
		if (Cheats >= kMaxCheats && hero->isNotPlayer())
			continue;
		if (hero->_isControlled)
		{
			hero->_isControlled = false;
			hero->changeGroup();
		}
		if (hero->isKonohaGroup())
			konohaHeroes.push_back(hero);
		else
			akatsukiHeroes.push_back(hero);
	}

	// every mode, offline and online, is at most 4 VS 4 (result/list_1..4)
	const int maxTeam = clamp((int)std::max(konohaHeroes.size(), akatsukiHeroes.size()), 1, 4);
	const string listPath = nswos::path(format("result/list_{}", maxTeam));
	auto list_bg = Sprite::create(listPath.c_str());
	const float listLeft = panelLeft + 4.0f * s;
	const float listBot = panelBot + 4.0f * s;
	const float listW = 239.0f * s;
	const float listH = 237.0f * s;
	if (list_bg && list_bg->getContentSize().width > 0 && list_bg->getContentSize().height > 0)
	{
		list_bg->setAnchorPoint(Vec2(0, 0));
		list_bg->setScaleX(listW / list_bg->getContentSize().width);
		list_bg->setScaleY(listH / list_bg->getContentSize().height);
		list_bg->setPosition(Vec2(listLeft, listBot));
		addChild(list_bg, 5);
	}
	else
	{
		// rows still draw at their fixed positions; only the frame art is missing
		Diagnostics::logMissingTexture("GameOver", listPath.c_str());
	}

	// Header icons (Kill / Dead / Frog) aligned above the scoreboard columns
	const float colKillX = listLeft + 58.0f * s;
	const float colDeadX = listLeft + 88.0f * s;
	const float colFrogX = listLeft + 118.0f * s;
	const float hdrY = panelTop - 15.0f * s;
	auto addHdrIcon = [&](const char *key, float x) {
		auto sp = Sprite::create(nswos::path(key).c_str());
		if (sp && sp->getContentSize().height > 0)
		{
			sp->setScale((17.0f * s) / sp->getContentSize().height);
			sp->setPosition(Vec2(x, hdrY));
			addChild(sp, 7);
		}
	};
	addHdrIcon("result/kill_icon", colKillX);
	addHdrIcon("result/dead_icon", colDeadX);
	addHdrIcon("result/frog_icon", colFrogX);

	// Center clipped player portrait (head may rise above top edge, bottom stays cleanly inside panel)
	Sprite *half = Sprite::create(nswos::path("hero/half/" + playerUiName).c_str());
	if (!half)
		half = Sprite::create(nswos::path("hero/half/Naruto").c_str());
	if (half && half->getContentSize().height > 0)
	{
		const float targetHalfH = panelH * 1.18f;
		half->setScale(targetHalfH / half->getContentSize().height);
		half->setAnchorPoint(Vec2(0.5f, 0.0f));
		half->setPosition(Vec2(panelLeft + 340.0f * s, panelBot + 2.0f));

		auto stencil = LayerColor::create(ccc4(255, 255, 255, 255), panelW - 4.0f, winSize.height - (panelBot + 2.0f));
		stencil->setAnchorPoint(Vec2(0, 0));
		stencil->setPosition(Vec2(panelLeft + 2.0f, panelBot + 2.0f));
		auto halfClipper = ClippingNode::create();
		halfClipper->setStencil(stencil);
		halfClipper->addChild(half);
		addChild(halfClipper, 6);
	}

	int _hour = getGameLayer()->_minute / 60;
	int _minute = getGameLayer()->_minute % 60;
	auto tempTime = format("{:02d}:{:02d}:{:02d}", _hour, _minute, getGameLayer()->_second);
	uint32_t _totalSecond = getGameLayer()->_minute * 60 + getGameLayer()->_second;
	float resultScore = 0;
	int32_t killDead = static_cast<int32_t>(currPlayer->getKillNum()) - static_cast<int32_t>(currPlayer->_deadNum);

	const bool isOnline = getGameLayer() && getGameLayer()->isOnlineGame();

	// Verify that the game time is valid
	if (!isOnline && _totalSecond != getGameLayer()->getTotalTime())
	{
		SimpleAudioEngine::sharedEngine()->stopBackgroundMusic(true);
		Director::sharedDirector()->end();
		return;
	}

	extern GameMode s_GameMode;
	if (s_GameMode == GameMode::Musou)
	{
		// Frog kills are the only score in Musou: 60 frogs in 3 minutes = 100 points.
		resultScore = MIN(100.0f, currPlayer->_flogNum * 100.0f / 60.0f);
	}
	else if (getGameLayer()->_isHardCoreGame)
	{
		if (_totalSecond > 900)
			resultScore = ((killDead / (_totalSecond / 60.0f)) / 3) * 100;
		else
			resultScore = ((killDead - ((_totalSecond / 60.0f - 15) * 3)) / 45) * 100;
	}
	else
	{
		if (_totalSecond > 600)
			resultScore = ((killDead / (_totalSecond / 60.0f)) / 4) * 100;
		else
			resultScore = ((killDead - ((_totalSecond / 60.0f - 10) * 4)) / 40) * 100;
	}

	uint32_t konohaKill = 0;
	uint32_t akatsukiKill = 0;

	// Exact top-down row centers in raw listBg_mode1..4 (239x237)
	auto rowCenterY = [&](bool konoha, int idx) -> float {
		float yTop = 32.0f;
		if (maxTeam == 4)
			yTop = (konoha ? 32.0f : 140.0f) + idx * 25.0f;
		else
			yTop = (konoha ? 32.0f : 147.0f) + idx * 31.0f;
		return listBot + (237.0f - yTop) * s;
	};

	const float rowFontScale = nswos::textScale(kResultFont, maxTeam == 4 ? 9.5f : 10.5f);
	const float gearTarget = (maxTeam == 4 ? 13.0f : 14.0f) * s;
	const float gearXs[3] = {listLeft + 161.5f * s, listLeft + 180.5f * s, listLeft + 199.5f * s};

	auto populateRows = [&](const std::vector<CharacterBase *> &heroes, bool isKonoha) {
		for (int idx = 0; idx < (int)heroes.size() && idx < maxTeam; ++idx)
		{
			auto hero = heroes[idx];
			const float ry = rowCenterY(isKonoha, idx);
			uint32_t realKillNum = hero->getKillNum();
			if (isKonoha)
				konohaKill += realKillNum;
			else
				akatsukiKill += realKillNum;

			string heroUiName = hero->getName();
			Sprite *avatar = nullptr;
			const string smallRel = nswos::path("result/small/" + heroUiName);
			if (FileUtils::sharedFileUtils()->isFileExist(smallRel))
				avatar = Sprite::create(smallRel.c_str());
			if (!avatar)
			{
				auto smallFrame = getSpriteFrame(format("{}_small.png", heroUiName));
				if (!smallFrame)
					smallFrame = getSpriteFrame("Naruto_small.png");
				if (smallFrame)
					avatar = Sprite::createWithSpriteFrame(smallFrame);
				else
					avatar = Sprite::create(nswos::path("result/small/Naruto").c_str());
			}
			if (avatar)
			{
				const float avTarget = (maxTeam == 4 ? 20.5f : 25.5f) * s;
				avatar->setScale(avTarget / std::max(avatar->getContentSize().width, avatar->getContentSize().height));
				avatar->setPosition(Vec2(listLeft + 21.0f * s, ry));
				addChild(avatar, 7);
			}

			auto makeStat = [&](uint32_t val, float x) {
				auto lbl = CCLabelBMFont::create(to_cstr(val), kResultFont);
				lbl->setScale(rowFontScale);
				lbl->setColor(ccc3(242, 238, 228));
				lbl->setPosition(Vec2(x, ry));
				addChild(lbl, 7);
			};
			makeStat(realKillNum, colKillX);
			makeStat(hero->_deadNum, colDeadX);
			makeStat(hero->_flogNum, colFrogX);

			int j = 0;
			for (auto gear : hero->getGearArray())
			{
				if (j >= 3) break;
				auto gearIcon = Sprite::createWithSpriteFrameName(format("gear_{:02d}.png", (int)gear).c_str());
				if (gearIcon && gearIcon->getContentSize().width > 0)
				{
					gearIcon->setScale(gearTarget / gearIcon->getContentSize().width);
					gearIcon->setPosition(Vec2(gearXs[j], ry));
					addChild(gearIcon, 7);
				}
				j++;
			}
		}
	};
	populateRows(konohaHeroes, true);
	populateRows(akatsukiHeroes, false);

	if (_totalSecond > 900 && getGameLayer()->_isSurrender)
	{
		if (currPlayer->getGroup() == Group::Konoha)
		{
			if (konohaKill > akatsukiKill)
				_isWin = true;
		}
		else
		{
			if (akatsukiKill > konohaKill)
				_isWin = true;
		}
	}

	// Right panel: Outcome + Rank, Time band, Coin band with thin gold dividers
	const float rightLeft = panelLeft + 476.0f * s;
	const float rightW = 192.0f * s;
	const float rightCX = rightLeft + rightW * 0.5f;

	auto addGoldLine = [&](float yPos) {
		auto line = LayerColor::create(ccc4(192, 152, 86, 220), rightW, 1.2f);
		line->setPosition(Vec2(rightLeft, yPos));
		addChild(line, 7);
	};
	auto addDarkBand = [&](float centerY) {
		auto band = Sprite::create(nswos::path("result/time_bg").c_str());
		if (band && band->getContentSize().width > 0)
		{
			band->setScaleX(rightW / band->getContentSize().width);
			band->setScaleY((34.0f * s) / band->getContentSize().height);
			band->setPosition(Vec2(rightCX, centerY));
			addChild(band, 6);
		}
	};

	const float goldTopY = panelBot + 112.0f * s;
	const float goldMidY = panelBot + 66.0f * s;
	const float goldBotY = panelBot + 20.0f * s;
	addGoldLine(goldTopY);
	addGoldLine(goldMidY);
	addGoldLine(goldBotY);

	const float timeCenterY = (goldTopY + goldMidY) * 0.5f;
	addDarkBand(timeCenterY);
	auto clockStr = format("Time : {}", tempTime);
	auto gameClock = CCLabelBMFont::create(clockStr.c_str(), kResultFont);
	gameClock->setColor(ccc3(245, 242, 234));
	gameClock->setScale(nswos::textScale(kResultFont, nswos::type::Heading));
	gameClock->setPosition(Vec2(rightCX, timeCenterY));
	addChild(gameClock, 7);

	if (Cheats < kMaxCheats)
	{
		// Verify that the game total kills is valid
		if (!isOnline && (akatsukiKill + konohaKill) != getGameLayer()->getTotalKills())
		{
			SimpleAudioEngine::sharedEngine()->stopBackgroundMusic(true);
			Director::sharedDirector()->end();
			return;
		}

		uint32_t realKillNum = currPlayer->getKillNum();

		string tempReward = getGameLayer()->_isHardCoreGame ? "FDDD\24" : "ONNN\24";
		KTools::decode(tempReward);

		uint32_t coins = KTools::readCoinFromSQL();
		uint32_t rewardNum;
		if (s_GameMode == GameMode::Musou)
			rewardNum = currPlayer->_flogNum * 15 + (_isWin ? to_int(tempReward.c_str()) : 0);
		else if (_isWin)
			rewardNum = realKillNum * 75 + to_int(tempReward.c_str());
		else
			rewardNum = realKillNum * 50;

		const char *extraCoin;
		uint32_t tempCoin;
		if (_isWin)
		{
			string tempEtra = "idd4";
			KTools::decode(tempEtra);
			tempCoin = rewardNum + coins + to_int(tempEtra.c_str());
			extraCoin = "+500";
		}
		else
		{
			tempCoin = rewardNum + coins;
			extraCoin = "+0";
		}

		KTools::saveToSQLite("GameRecord", "coin", std::to_string(tempCoin).c_str(), false);

		const float coinCenterY = (goldMidY + goldBotY) * 0.5f;
		addDarkBand(coinCenterY);

		auto rewardLabel = CCLabelBMFont::create(to_cstr(rewardNum), kResultFont);
		rewardLabel->setColor(ccc3(245, 242, 234));
		rewardLabel->setScale(nswos::textScale(kResultFont, nswos::type::Heading));
		rewardLabel->setPosition(Vec2(rightCX - 28.0f * s, coinCenterY));
		addChild(rewardLabel, 7);

		auto extraLabel = CCLabelBMFont::create(extraCoin, kResultFont);
		extraLabel->setColor(ccc3(245, 212, 120));
		extraLabel->setScale(nswos::textScale(kResultFont, nswos::type::Heading));
		extraLabel->setPosition(Vec2(rightCX + 32.0f * s, coinCenterY));
		addChild(extraLabel, 7);
	}

	const char *rankKey = nullptr;
	bool isEnableSROrBetter = getGameLayer()->_isHardCoreGame && getGameLayer()->_isRandomChar && !getGameLayer()->_enableGear;

	if (_isWin)
	{
		if (resultScore >= 140 && isEnableSROrBetter)
			rankKey = "result/rank_SSSR";
		else if (resultScore >= 120 && isEnableSROrBetter)
			rankKey = "result/rank_SSR";
		else if (resultScore >= 100 && isEnableSROrBetter)
			rankKey = "result/rank_SR";
		else if (resultScore >= 140)
			rankKey = "result/rank_SSS";
		else if (resultScore >= 120)
			rankKey = "result/rank_SS";
		else if (resultScore >= 100)
			rankKey = "result/rank_S";
		else if (resultScore >= 80)
			rankKey = "result/rank_A";
		else if (resultScore >= 60)
			rankKey = "result/rank_B";
		else
			rankKey = "result/rank_C";

		auto vic = Sprite::create(nswos::path("result/victory").c_str());
		if (vic && vic->getContentSize().width > 0)
		{
			vic->setScale((116.0f * s) / vic->getContentSize().width);
			vic->setPosition(Vec2(rightCX - 28.0f * s, panelBot + 150.0f * s));
			addChild(vic, 7);
		}
		if (rankKey)
		{
			auto rk = Sprite::create(nswos::path(rankKey).c_str());
			if (rk && rk->getContentSize().height > 0)
			{
				rk->setScale((54.0f * s) / rk->getContentSize().height);
				rk->setPosition(Vec2(rightCX + 56.0f * s, panelBot + 148.0f * s));
				addChild(rk, 8);
			}
		}
	}
	else
	{
		auto def = Sprite::create(nswos::path("result/defeat").c_str());
		if (def && def->getContentSize().width > 0)
		{
			def->setScale((168.0f * s) / def->getContentSize().width);
			def->setPosition(Vec2(rightCX, panelBot + 152.0f * s));
			addChild(def, 7);
		}
	}

	if (Cheats < kMaxCheats)
	{
		resultChar = CharacterRegistry::getBaseCharacter(currPlayer->getName());

		if (_isWin)
		{
			int winNum = KTools::readWinNumFromSQL(resultChar);
			if (resultScore >= 140)
				winNum += 3;
			else if (resultScore >= 120)
				winNum += 2;
			else
				winNum += 1;

			auto realWin = std::to_string(winNum);
			KTools::saveSQLite("CharRecord", "name", resultChar, "column1", realWin, false);

			if (getGameLayer()->_isRandomChar && resultScore >= 120)
			{
				if (currPlayer->_isControlled)
				{
					currPlayer->_isControlled = false;
					currPlayer->changeGroup();
				}

				for (auto hero : getGameLayer()->_CharacterArray)
				{
					if (hero->isClone() ||
						hero->isPlayer() ||
						hero->isSummon() ||
						hero->isKugutsu() ||
						hero->isGuardian())
					{
						continue;
					}

					if (hero->_isControlled)
					{
						hero->_isControlled = false;
						hero->changeGroup();
					}

					if (hero->getGroup() == currPlayer->getGroup())
					{
						int winNum2 = KTools::readWinNumFromSQL(hero->getName().c_str());
						if (resultScore >= 140)
							winNum2 += 2;
						else
							winNum2 += 1;

						auto realWin2 = std::to_string(winNum2);
						KTools::saveSQLite("CharRecord", "name", hero->getName().c_str(), "column1", realWin2, false);
					}
				}
			}

			auto bestTime = KTools::readSQLite("CharRecord", "name", resultChar, "column3");
			if (bestTime.empty())
			{
				KTools::saveSQLite("CharRecord", "name", resultChar, "column3", tempTime, false);
			}
			else
			{
				int recordHour = to_int(bestTime.substr(0, 2).c_str());
				int recordMinute = to_int(bestTime.substr(3, 2).c_str());
				int recordSecond = to_int(bestTime.substr(6, 2).c_str());

				int recordTime = recordHour * 60 * 60 + recordMinute * 60 + recordSecond;
				int currentTime = getGameLayer()->_minute * 60 + getGameLayer()->_second;
				bool isNewRecord = currentTime < recordTime;

				if (isNewRecord)
				{
					KTools::saveSQLite("CharRecord", "name", resultChar, "column3", tempTime, false);
				}
			}
		}
	}

	auto version = CCLabelBMFont::create(GAMEOVER_VER, kResultFont);
	version->setAnchorPoint(Vec2(1, 0));
	version->setColor(ccc3(210, 210, 210));
	version->setPosition(Vec2(winSize.width - 10, 8));
	version->setScale(nswos::textScale(kResultFont, nswos::type::Caption));
	addChild(version, 5);

	getGameLayer()->_isSurrender = false;

	getGameModeHandler()->onGameOver();
}

void GameOver::onUPloadBtn(Ref *sender)
{
	auto tip = CCTips::create("ServerMainten");
	addChild(tip, 5000);
}

void GameOver::onBackToMenu(Ref *sender)
{
	if (!exitLayer)
	{
		exitLayer = nswos::createConfirmDialog(
			"Are you sure?", "Return to Main Menu?",
			this, menu_selector(GameOver::onLeft), menu_selector(GameOver::onCancel));
		addChild(exitLayer, 500);
	}
}

void GameOver::onLeft(Ref *sender)
{
	nswos::playUiSfx(nswos::UiSfx::Confirm);

	getGameLayer()->_isExiting = true;
	Director::sharedDirector()->popScene();
}

void GameOver::onCancel(Ref *sender)
{
	nswos::playUiSfx(nswos::UiSfx::Cancel);
	if (exitLayer)
	{
		exitLayer->removeFromParent();
		exitLayer = nullptr;
	}
}

GameOver *GameOver::create(RenderTexture *snapshoot)
{
	GameOver *pl = new GameOver();
	if (pl && pl->init(snapshoot))
	{
		pl->autorelease();
		return pl;
	}
	else
	{
		delete pl;
		return nullptr;
	}
}
