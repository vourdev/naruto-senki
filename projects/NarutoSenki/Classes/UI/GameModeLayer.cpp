#include "StartMenu.h"
#include "UI/GameModeLayer.h"
#include "UI/ModeMenuButton.hpp"
#include "Constants/UiFlowKeys.hpp"

extern const GameData kDefaultGameData;

bool GameModeLayer::init()
{
	SimpleAudioEngine::sharedEngine()->playBackgroundMusic("Audio/Music/gamemode_music.ogg", true);

	auto bgSprite = Sprite::create("red_bg.png");
	FULL_SCREEN_SPRITE(bgSprite);
	bgSprite->setAnchorPoint(Vec2(0, 0));
	bgSprite->setPosition(Vec2(0, 0));
	addChild(bgSprite, -100);

	// menu bars
	auto menu_bar_b = Sprite::create("menu_bar2.png");
	menu_bar_b->setAnchorPoint(Vec2(0, 0));
	FULL_SCREEN_SPRITE(menu_bar_b);
	addChild(menu_bar_b, 2);

	auto menu_bar_t = Sprite::create("menu_bar3.png");
	menu_bar_t->setAnchorPoint(Vec2(0, 0));
	menu_bar_t->setPosition(Vec2(0, winSize.height - menu_bar_t->getContentSize().height));
	FULL_SCREEN_SPRITE(menu_bar_t);
	addChild(menu_bar_t, 2);

	// Title label "GAME MODE" (Impact BMFont matching original header style)
	auto modemenu_title = CCLabelBMFont::create("GAME MODE", Fonts::Default);
	modemenu_title->setAnchorPoint(Vec2(0.0f, 0.5f));
	modemenu_title->setScale(0.46f);
	modemenu_title->setPosition(Vec2(8, winSize.height - 12.0f));
	addChild(modemenu_title, 5);

	// Japanese clouds decoration: Top-Right corner (in front of top bar corner, behind cards)
	auto cloudTopRight = Sprite::createWithSpriteFrameName("cloud.png");
	if (cloudTopRight)
	{
		cloudTopRight->setAnchorPoint(Vec2(1.0f, 1.0f));
		cloudTopRight->setPosition(Vec2(winSize.width + 4.0f, winSize.height + 4.0f));
		cloudTopRight->setScale(0.76f);
		addChild(cloudTopRight, 3);

		auto cmv2 = MoveBy::create(1.2f, Vec2(15.0f, 0.0f));
		auto cseq2 = RepeatForever::create(Sequence::create(cmv2, cmv2->reverse(), nullptr));
		cloudTopRight->runAction(cseq2);
	}

	// Japanese clouds decoration: Bottom-Left corner (behind bottom bar & cards)
	auto cloudBottomLeft = Sprite::createWithSpriteFrameName("cloud.png");
	if (cloudBottomLeft)
	{
		cloudBottomLeft->setAnchorPoint(Vec2(0.0f, 0.0f));
		cloudBottomLeft->setPosition(Vec2(-4.0f, 0.0f));
		cloudBottomLeft->setScale(0.78f);
		cloudBottomLeft->setFlipX(true);
		cloudBottomLeft->setFlipY(true);
		addChild(cloudBottomLeft, 1);

		auto cmv1 = MoveBy::create(1.2f, Vec2(-15.0f, 0.0f));
		auto cseq1 = RepeatForever::create(Sequence::create(cmv1, cmv1->reverse(), nullptr));
		cloudBottomLeft->runAction(cseq1);
	}

	initModeData();

	// Big Cards Layout across 5 columns with parallel slant alignment
	const float centerY = (19.0f + (winSize.height - 25.0f)) / 2.0f; // Centered between bottom (19px) and top (25px) bars
	const float cardScale = std::min(0.49f, (winSize.width - 65.0f) / 1180.0f);
	const float gapY = 6.0f;
	const float gapX = 7.0f;
	const float slantSlope = 0.131f;
	const float colEffectiveW = 208.0f * cardScale;
	const float colSpacing = colEffectiveW + gapX;
	const float totalW = (4.0f * colSpacing) + colEffectiveW;
	const float usableWidth = winSize.width - 44.0f;
	const float startX = (usableWidth - totalW) / 2.0f + (colEffectiveW * 0.5f);

	const float hCol0 = 147.0f * cardScale;
	const float hCol4 = 228.0f * cardScale;
	const float dy0 = hCol0 + gapY;
	const float slantX0 = dy0 * slantSlope;
	const float dy4 = (hCol4 + gapY) * 0.5f;
	const float slantX4 = dy4 * slantSlope;

	// Col 0: Horizontal Stack (1 VS 1, 3 VS 3, Training) aligned to match the card slant
	const float cx0 = startX;

	// 1 VS 1
	{
		auto mode_btn = ModeMenuButton::create("GameMode/1.png");
		mode_btn->mode = GameMode::OneVsOne;
		mode_btn->setDelegate(this);
		mode_btn->setScale(cardScale);
		mode_btn->setPosition(Vec2(cx0 + slantX0, centerY + dy0));
		menuButtons[GameMode::OneVsOne] = mode_btn;
		addChild(mode_btn, 4);
	}

	// 3 VS 3
	{
		auto mode_btn = ModeMenuButton::create("GameMode/2.png");
		mode_btn->mode = GameMode::Classic;
		mode_btn->setDelegate(this);
		mode_btn->setScale(cardScale);
		mode_btn->setPosition(Vec2(cx0, centerY));
		menuButtons[GameMode::Classic] = mode_btn;
		addChild(mode_btn, 4);
	}

	// Training
	{
		auto mode_btn = ModeMenuButton::create("GameMode/3.png");
		mode_btn->mode = GameMode::Training;
		mode_btn->setDelegate(this);
		mode_btn->setScale(cardScale);
		mode_btn->setPosition(Vec2(cx0 - slantX0, centerY - dy0));
		menuButtons[GameMode::Training] = mode_btn;
		addChild(mode_btn, 4);
	}

	// Col 1: Card 4 (Story)
	const float cx1 = startX + colSpacing;
	{
		auto mode_btn = ModeMenuButton::create("GameMode/4.png");
		mode_btn->mode = GameMode::HardCore_4Vs4;
		mode_btn->setDelegate(this);
		mode_btn->setScale(cardScale);
		mode_btn->setPosition(Vec2(cx1, centerY));
		menuButtons[GameMode::HardCore_4Vs4] = mode_btn;
		addChild(mode_btn, 4);
	}

	// Col 2: Card 5 (Boss)
	const float cx2 = startX + (2.0f * colSpacing);
	{
		auto mode_btn = ModeMenuButton::create("GameMode/5.png");
		mode_btn->mode = GameMode::Boss;
		mode_btn->setDelegate(this);
		mode_btn->setScale(cardScale);
		mode_btn->setPosition(Vec2(cx2, centerY));
		menuButtons[GameMode::Boss] = mode_btn;
		addChild(mode_btn, 4);
	}

	// Col 3: Card 6 (Clone)
	const float cx3 = startX + (3.0f * colSpacing);
	{
		auto mode_btn = ModeMenuButton::create("GameMode/6.png");
		mode_btn->mode = GameMode::Clone;
		mode_btn->setDelegate(this);
		mode_btn->setScale(cardScale);
		mode_btn->setPosition(Vec2(cx3, centerY));
		menuButtons[GameMode::Clone] = mode_btn;
		addChild(mode_btn, 4);
	}

	// Col 4: Square Stack (Shogi & Musou) aligned to match the card slant
	const float cx4 = startX + (4.0f * colSpacing);
	{
		// Shogi / 2v2 Tower Survival
		auto mode_btn7 = ModeMenuButton::create("GameMode/7.png");
		mode_btn7->mode = GameMode::Deathmatch;
		mode_btn7->setDelegate(this);
		mode_btn7->setScale(cardScale);
		mode_btn7->setPosition(Vec2(cx4 + slantX4, centerY + dy4));
		menuButtons[GameMode::Deathmatch] = mode_btn7;
		addChild(mode_btn7, 4);

		// Musou / wave survival
		auto mode_btn8 = ModeMenuButton::create("GameMode/8.png");
		mode_btn8->mode = GameMode::Musou;
		mode_btn8->setDelegate(this);
		mode_btn8->setScale(cardScale);
		mode_btn8->setPosition(Vec2(cx4 - slantX4, centerY - dy4));
		menuButtons[GameMode::Musou] = mode_btn8;
		addChild(mode_btn8, 4);
	}

	for (size_t i = 0; i < menuButtons.size(); i++)
	{
		if (menuButtons.at(i) && modes.at(i).isLocked)
		{
			menuButtons.at(i)->useMask2 = modes.at(i).useMask2;
			menuButtons.at(i)->lock();
		}
	}

	menuLabel = CCLabelBMFont::create("3 VS 3", Fonts::Default);
	menuLabel->setAnchorPoint(Vec2(0.0f, 0.5f));
	menuLabel->setScale(0.34f);
	menuLabel->setPosition(Vec2(10, 9.5f));
	addChild(menuLabel, 5);

	// Return button (above Option at bottom right, above bottom bar)
	auto return_img = MenuItemSprite::create(Sprite::create("UI/return_btn.png"), nullptr, nullptr, this, menu_selector(GameModeLayer::backToMenu));
	Menu *return_btn = Menu::create(return_img, nullptr);
	return_btn->setAnchorPoint(Vec2(1, 0.5f));
	return_btn->setPosition(winSize.width - 42, 84);
	addChild(return_btn, 15);

	// Option button (bottom right corner, cleanly above bottom bar)
	auto option_img = MenuItemSprite::create(Sprite::create("UI/option_btn.png"), nullptr, nullptr, this, nullptr);
	Menu *option_btn = Menu::create(option_img, nullptr);
	option_btn->setAnchorPoint(Vec2(1, 0.5f));
	option_btn->setPosition(winSize.width - 42, 44);
	addChild(option_btn, 15);

	// Initialize default golden selection on 3 VS 3
	auto defaultBtn = menuButtons[GameMode::Classic];
	if (defaultBtn)
	{
		selectionFrame = Sprite::create("GameMode/Frame_1.png");
		selectionFrame->setScale(defaultBtn->getScale());
		selectionFrame->setPosition(defaultBtn->getPosition());
		auto pulse = RepeatForever::create(Sequence::create(FadeTo::create(0.45f, 90), FadeTo::create(0.45f, 255), nullptr));
		selectionFrame->runAction(pulse);
		addChild(selectionFrame, 10);
	}

	return Layer::init();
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
	modes[GameMode::HardCore_4Vs4] = {"Story", ""};
	modes[GameMode::Boss] = {"Boss", ""};
	modes[GameMode::Clone] = {"Clone", ""};
	modes[GameMode::Deathmatch] = {"Shogi", ""};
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

	auto data = modes[(size_t)mode];
	string label = data.title;
	if (data.description.size() > 0)
	{
		label += " | ";
		label += data.description;
	}
	menuLabel->setString(label.c_str());

	// Update selection frame
	const char *framePath = "GameMode/Frame_1.png";
	if (mode == GameMode::OneVsOne || mode == GameMode::Classic || mode == GameMode::FourVsFour || mode == GameMode::Training)
		framePath = "GameMode/Frame_1.png";
	else if (mode == GameMode::HardCore_4Vs4 || mode == GameMode::Boss || mode == GameMode::Clone)
		framePath = "GameMode/Frame_2.png";
	else if (mode == GameMode::Deathmatch || mode == GameMode::RandomDeathmatch || mode == GameMode::Musou)
		framePath = "GameMode/Frame_3.png";

	auto btn = menuButtons[(size_t)mode];
	if (btn)
	{
		if (!selectionFrame)
		{
			selectionFrame = Sprite::create(framePath);
			addChild(selectionFrame, 10);
		}
		else
		{
			selectionFrame->initWithFile(framePath);
		}
		selectionFrame->setScale(btn->getScale());
		selectionFrame->setPosition(btn->getPosition());
		selectionFrame->setVisible(true);
		selectionFrame->stopAllActions();
		auto pulse = RepeatForever::create(Sequence::create(FadeTo::create(0.45f, 90), FadeTo::create(0.45f, 255), nullptr));
		selectionFrame->runAction(pulse);
	}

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
