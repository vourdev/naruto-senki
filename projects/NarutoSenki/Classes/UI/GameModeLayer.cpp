#include "StartMenu.h"
#include "UI/GameModeLayer.h"
#include "UI/ModeMenuButton.hpp"
#include "Constants/UiFlowKeys.hpp"
#include "UI/NswosTheme.hpp"

extern const GameData kDefaultGameData;

namespace
{
using nswos::u;

struct ModeCard
{
	GameMode mode;
	const char *image;
};

// 2 rows x 4: versus modes on top, special modes below.
const ModeCard kCards[] = {
	{GameMode::OneVsOne, "mode/card_1v1"},
	{GameMode::Deathmatch, "mode/card_2v2"},
	{GameMode::Classic, "mode/card_3v3"},
	{GameMode::HardCore_4Vs4, "mode/card_4v4"},
	{GameMode::Training, "mode/card_training"},
	{GameMode::Boss, "mode/card_boss"},
	{GameMode::Clone, "mode/card_clone"},
	{GameMode::Musou, "mode/card_musou"},
};
constexpr int kColumns = 4;
constexpr float kCardAspect = 328.0f / 496.0f;
} // namespace

bool GameModeLayer::init()
{
	SimpleAudioEngine::sharedEngine()->playBackgroundMusic("Audio/Music/gamemode_music.ogg", true);

	// NSWOS-style mode select: gamemode background with drifting fog, "Game Mode Select" title
	// sliding in, the selected mode's caption on the left and the NSWOS mode cards on the right.
	const float w = winSize.width, h = winSize.height;

	addChild(nswos::cover("mode/bg"), -100);
	nswos::addFogs(this, -99, -98);

	auto title = nswos::sprite("mode/title", 0.375f);
	title->setAnchorPoint(Vec2(0, 0));
	const float titleW = title->boundingBox().size.width;
	title->setPosition(Vec2(-titleW, u(248)));
	title->runAction(MoveTo::create(1.0f, Vec2(u(2), u(248))));
	addChild(title, 3);

	initModeData();

	// cards: fill the space right of the caption column, two rows
	const float left = titleW + 14, right = w - 12, top = h - 16, bottom = 16, gap = 8;
	const float maxCardH = (top - bottom - gap) / 2;
	const float cardW = std::min((right - left - gap * (kColumns - 1)) / kColumns, maxCardH * kCardAspect);
	const float cardH = cardW / kCardAspect;
	const float gridW = cardW * kColumns + gap * (kColumns - 1);
	const float x0 = left + (right - left - gridW) / 2 + cardW / 2;
	const float yTop = h / 2 + (cardH + gap) / 2;

	int index = 0;
	for (const auto &card : kCards)
	{
		auto btn = ModeMenuButton::create(nswos::path(card.image));
		btn->mode = card.mode;
		btn->setDelegate(this);
		cardScale = cardH / btn->getContentSize().height;
		btn->setScale(cardScale);
		btn->setPosition(Vec2(x0 + (index % kColumns) * (cardW + gap), yTop - (index / kColumns) * (cardH + gap)));
		btn->setOpacity(0);
		btn->runAction(newSequence(DelayTime::create(0.05f * index), FadeIn::create(0.3f)));
		menuButtons[card.mode] = btn;
		addChild(btn, 4);
		index++;
	}

	for (size_t i = 0; i < menuButtons.size(); i++)
	{
		if (menuButtons.at(i) && modes.at(i).isLocked)
		{
			menuButtons.at(i)->useMask2 = modes.at(i).useMask2;
			menuButtons.at(i)->lock();
		}
	}

	// selected mode caption (left column)
	menuLabel = CCLabelBMFont::create("3 VS 3", nswos::kFont);
	menuLabel->setAnchorPoint(Vec2(0, 0.5f));
	menuLabel->setScale(0.7f * nswos::K);
	menuLabel->setPosition(Vec2(u(16), h / 2 + 6));
	addChild(menuLabel, 5);

	descLabel = CCLabelBMFont::create("", nswos::kFont);
	descLabel->setAnchorPoint(Vec2(0, 0.5f));
	descLabel->setScale(0.34f * nswos::K);
	descLabel->setColor(nswos::kGold);
	descLabel->setPosition(Vec2(u(18), h / 2 - 14));
	addChild(descLabel, 5);

	auto back = nswos::backButton(this, menu_selector(GameModeLayer::backToMenu));
	back->setPosition(Vec2(u(30), u(30)));
	addChild(back, 15);

	// default highlight on 3 VS 3 (first tap still selects, second tap enters)
	showSelection(GameMode::Classic);

	return Layer::init();
}

void GameModeLayer::showSelection(GameMode mode)
{
	auto btn = menuButtons[(size_t)mode];
	if (!btn)
		return;

	const auto &data = modes[(size_t)mode];
	menuLabel->setString(data.title.c_str());
	descLabel->setString(data.description.c_str());

	if (!selectionFrame)
	{
		selectionFrame = Sprite::create(nswos::path("mode/frame").c_str());
		addChild(selectionFrame, 10);
	}
	// the selected card grows a little; frame and cards share a scale (same ratio of their NSWOS art)
	constexpr float kSelectedGrow = 1.06f;
	for (auto other : menuButtons)
		if (other && other != btn)
		{
			other->runAction(ScaleTo::create(0.12f, cardScale));
			reorderChild(other, 4);
		}
	reorderChild(btn, 5);
	btn->runAction(ScaleTo::create(0.12f, cardScale * kSelectedGrow));
	selectionFrame->setScale(cardScale * kSelectedGrow);
	selectionFrame->setPosition(btn->getPosition());
	selectionFrame->stopAllActions();
	selectionFrame->setOpacity(255);
	selectionFrame->runAction(RepeatForever::create(newSequence(FadeTo::create(0.45f, 90), FadeTo::create(0.45f, 255))));
}

void GameModeLayer::backToMenu(Ref *sender)
{
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/cancel.ogg");
	SimpleAudioEngine::sharedEngine()->playBackgroundMusic(MENU_MUSIC, true);

	auto menuScene = Scene::create();
	auto menuLayer = StartMenu::create();
	menuScene->addChild(menuLayer);
	Director::sharedDirector()->replaceScene(TransitionFade::create(1.0f, menuScene));
}

void GameModeLayer::initModeData()
{
	modes[GameMode::OneVsOne] = {"1 VS 1", ""};
	modes[GameMode::Classic] = {"3 VS 3", ""};
	modes[GameMode::FourVsFour] = {"4 VS 4", ""};
	modes[GameMode::HardCore_4Vs4] = {"4 VS 4", "HardCore"};
	modes[GameMode::Boss] = {"Boss", ""};
	modes[GameMode::Clone] = {"VS Clone", ""};
	modes[GameMode::Deathmatch] = {"2 VS 2", "Deathmatch"};
	modes[GameMode::RandomDeathmatch] = {"Random 3v3", ""};
	modes[GameMode::Training] = {"Training", ""};
	modes[GameMode::Musou] = {"Musou", "Wave Survival"};

	for (size_t i = 0; i < GameMode::__Internal_Max_Length; i++)
	{
		modes[i].isLocked = false;
	}
}

bool GameModeLayer::pushMode(const GameModeData &data)
{
	return true;
}

void GameModeLayer::removeMode(const GameModeData &data)
{
}

void GameModeLayer::selectMode(GameMode mode)
{
	if (modes.at(mode).isLocked)
		return;

	// Second click on the currently selected mode: enter the mode!
	if (modes.at(mode).hasSelected)
	{
		enterMode(mode);
		return;
	}

	// First click: select and highlight this mode
	setSelect(mode);
	showSelection(mode);

	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
}

void GameModeLayer::enterMode(GameMode mode)
{
	if (modes.at(mode).isLocked)
		return;

	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");

	for (size_t i = 0; i < modes.size(); i++)
		modes.at(i).isLocked = true;

	auto data = modes[(size_t)mode];
	CCLOG("Selected %s mode", data.title.c_str());

	s_GameMode = mode;
	bool enableCustomSelect = false;
	if (mode == GameMode::OneVsOne || mode == GameMode::Classic || mode == GameMode::FourVsFour ||
		mode == GameMode::HardCore_4Vs4 || mode == GameMode::Deathmatch || mode == GameMode::RandomDeathmatch)
	{
		enableCustomSelect = true;
	}
	else
	{
		enableCustomSelect = false;
	}

	// call lua global function StartMenu.enterSelectLayer
	auto pStack = get_luastack;
	auto state = pStack->getLuaState();
	lua_getglobal(state, UiFlowKeys::kEnterSelectLayer);
	pStack->pushInt(mode);
	pStack->pushBoolean(enableCustomSelect);
	pStack->executeFunction(2);

	auto handler = getGameModeHandler();
	handler->setOldCheats(Cheats);
	handler->init();
}

bool GameModeLayer::setSelect(GameMode mode)
{
	auto &data = modes.at(mode);
	if (!data.isLocked && data.hasSelected)
		return true;

	for (size_t i = 0; i < modes.size(); i++)
		modes.at(i).hasSelected = false;
	data.hasSelected = true;
	return false;
}
