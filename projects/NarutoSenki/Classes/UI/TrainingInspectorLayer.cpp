#include "TrainingInspectorLayer.h"
#include "GameLayer.h"
#include "HudLayer.h"
#include "Core/Hero.hpp"
#include "SimpleAudioEngine.h"
#include <algorithm>

using namespace CocosDenshion;

struct GearInfo
{
	const char *title;
	bool isActive;
	uint32_t cost;
	const char *desc;
};

static const GearInfo kGearsInfo[15] = {
	{ "SWIFT NINJA SHOES", true, 500, "Raises movement speed for 8 seconds and shakes off slows." },
	{ "CHAKRA WRISTGUARD", false, 1000, "Increases the character's bonus Chakra gain by 25%." },
	{ "CHAKRA SHURIKEN", false, 1000, "Each enemy hit grants 18% Chakra bonus [Effective against Guardian Ninja]." },
	{ "BLADE TRAP", true, 500, "Deploys a kunai trap. When triggered, it knocks down enemies and deals damage." },
	{ "SECRET SOLDIER PILL", false, 1000, "Normal attacks pierce enemy DEF and deal 160 bonus damage." },
	{ "NINJUTSU COMPENDIUM", false, 1000, "Reduces normal skill cooldown and increases crit rate and crit damage for all attacks." },
	{ "SUBSTITUTION LOG", true, 500, "Instantly recovers from hitstun and enters stealth for 1.5 seconds." },
	{ "SPECIAL RICE BALL", false, 1000, "Increases HP restored when using ramen by 3000." },
	{ "CHAINED NINJA ARMOR", false, 1000, "Increases max HP by 6000 and reduces damage taken by 25%." },
	{ "AKATSUKI CLOAK", false, 500, "Increases max HP by 4000 and increases ramen HP recovery." },
	{ "SMOKE BOMB", true, 1000, "Raises movement speed for 6 seconds and turns invisible for the first 3." },
	{ "POISON CALTROP", false, 1000, "Normal and skill attacks poison the target, dealing damage over time." },
	{ "FLYING RAIJIN KUNAI", true, 500, "Flickers forward a medium distance, invincible on the way, and cuts 5s off the skill closest to ready." },
	{ "VENOM GOURD", false, 1000, "Enemies you hit, and enemies hitting you, gain Chakra worth 33% less of the damage." },
	{ "YOUTH BODYSUIT", false, 1000, "Increases normal attack speed and grants bonus movement speed." }
};

TrainingInspectorLayer::TrainingInspectorLayer()
{
}

TrainingInspectorLayer::~TrainingInspectorLayer()
{
	if (getGameLayer())
	{
		getGameLayer()->_isGear = false;
	}
}

TrainingInspectorLayer *TrainingInspectorLayer::create(RenderTexture *snapshoot)
{
	TrainingInspectorLayer *layer = new TrainingInspectorLayer();
	if (layer && layer->init(snapshoot))
	{
		layer->autorelease();
		return layer;
	}
	CC_SAFE_DELETE(layer);
	return nullptr;
}

CharacterBase *TrainingInspectorLayer::getPlayer()
{
	auto gameLayer = getGameLayer();
	if (!gameLayer)
		return nullptr;
	return gameLayer->currentPlayer;
}

bool TrainingInspectorLayer::init(RenderTexture *snapshoot)
{
	if (!Layer::init())
		return false;

	SimpleAudioEngine::sharedEngine()->stopAllEffects();

	// Preload all 15 gear frames into sprite frame cache if needed
	for (int g = 0; g < kTotalGears; ++g)
	{
		if (!getSpriteFrame("gear_{:02d}.png", g))
		{
			addSingleSprite(format("Gears/gear_{:02d}.png", g), format("gear_{:02d}.png", g));
		}
	}

	// Snapshot background
	if (snapshoot && snapshoot->getSprite())
	{
		Texture2D *bgTexture = snapshoot->getSprite()->getTexture();
		Sprite *bg = Sprite::createWithTexture(bgTexture);
		bg->setAnchorPoint(Vec2(0, 0));
		bg->setFlipY(true);
		addChild(bg, 0);
	}

	// Dark semi-transparent dim
	LayerColor *blend = LayerColor::create(ccc4(0, 0, 0, 160), winSize.width, winSize.height);
	addChild(blend, 1);

	// Top decorative bars
	Sprite *menu_bar_t = Sprite::create("menu_bar3.png");
	if (menu_bar_t)
	{
		menu_bar_t->setAnchorPoint(Vec2(0, 1));
		menu_bar_t->setPosition(Vec2(0, winSize.height));
		FULL_SCREEN_SPRITE(menu_bar_t);
		addChild(menu_bar_t, 2);
	}

	Sprite *menu_bar_b = Sprite::create("menu_bar2.png");
	if (menu_bar_b)
	{
		menu_bar_b->setAnchorPoint(Vec2(0, 1));
		float tHeight = menu_bar_t ? menu_bar_t->getContentSize().height : 16.0f;
		menu_bar_b->setPosition(Vec2(0, winSize.height - tHeight));
		FULL_SCREEN_SPRITE(menu_bar_b);
		addChild(menu_bar_b, 2);
	}

	setupUI();

	scheduleUpdate();
	setKeypadEnabled(true);

	return true;
}

void TrainingInspectorLayer::setupUI()
{
	// Calculate centered dialog box
	_dialogW = 388.0f;
	_dialogH = 224.0f;
	_dialogX = (winSize.width - _dialogW) * 0.5f;
	_dialogY = (winSize.height - _dialogH) * 0.5f - 8.0f;

	_dialogNode = Node::create();
	_dialogNode->setPosition(Vec2(_dialogX, _dialogY));
	addChild(_dialogNode, 10);

	// Main dialog background box (dark slate / near black with subtle outline)
	LayerColor *dialogBg = LayerColor::create(ccc4(16, 17, 20, 240), _dialogW, _dialogH);
	dialogBg->setAnchorPoint(Vec2(0, 0));
	dialogBg->setPosition(Vec2(0, 0));
	_dialogNode->addChild(dialogBg, 0);

	// Dialog outer borders (subtle dark line)
	LayerColor *borderTop = LayerColor::create(ccc4(50, 52, 60, 255), _dialogW, 1.5f);
	borderTop->setPosition(Vec2(0, _dialogH - 1.5f));
	_dialogNode->addChild(borderTop, 1);

	LayerColor *borderBottom = LayerColor::create(ccc4(50, 52, 60, 255), _dialogW, 1.5f);
	borderBottom->setPosition(Vec2(0, 0));
	_dialogNode->addChild(borderBottom, 1);

	LayerColor *borderLeft = LayerColor::create(ccc4(50, 52, 60, 255), 1.5f, _dialogH);
	borderLeft->setPosition(Vec2(0, 0));
	_dialogNode->addChild(borderLeft, 1);

	LayerColor *borderRight = LayerColor::create(ccc4(50, 52, 60, 255), 1.5f, _dialogH);
	borderRight->setPosition(Vec2(_dialogW - 1.5f, 0));
	_dialogNode->addChild(borderRight, 1);

	// Dividing vertical line between left player panel and right gear grid
	LayerColor *panelDivider = LayerColor::create(ccc4(38, 40, 48, 255), 1.5f, _dialogH - 12.0f);
	panelDivider->setPosition(Vec2(138.0f, 6.0f));
	_dialogNode->addChild(panelDivider, 1);

	// Close Button ('X' icon)
	MenuItem *closeItem = MenuItemSprite::create(
		Sprite::createWithSpriteFrameName("close_btn1.png"),
		Sprite::createWithSpriteFrameName("close_btn2.png"),
		this, menu_selector(TrainingInspectorLayer::onCloseClicked));
	closeItem->setAnchorPoint(Vec2(0.5f, 0.5f));
	closeItem->setPosition(Vec2(_dialogW - 6.0f, _dialogH - 6.0f));

	Menu *topMenu = Menu::create(closeItem, nullptr);
	topMenu->setPosition(Vec2(0, 0));
	_dialogNode->addChild(topMenu, 50);

	// ==================== LEFT PANEL: PLAYER INSPECTOR ====================
	// Player avatar circle
	auto player = getPlayer();
	string portraitName = player ? player->getName() : "Naruto";
	if (portraitName == HeroEnum::ImmortalSasuke)
		portraitName = HeroEnum::SasukeImmortal;

	string portraitPath = format("Report/{}_rp.png", portraitName);
	_playerAvatar = Sprite::create(portraitPath.c_str());
	if (!_playerAvatar)
	{
		portraitPath = format("UI/{}_avatar.png", portraitName);
		_playerAvatar = Sprite::create(portraitPath.c_str());
	}
	if (!_playerAvatar)
	{
		portraitPath = format("UI/{}_avator.png", portraitName);
		_playerAvatar = Sprite::create(portraitPath.c_str());
	}
	if (!_playerAvatar)
		_playerAvatar = Sprite::create("UI/Naruto_avatar.png");

	if (_playerAvatar)
	{
		float avatarWidth = _playerAvatar->getContentSize().width;
		if (avatarWidth > 0.0f)
			_playerAvatar->setScale(44.0f / avatarWidth);
		_playerAvatar->setPosition(Vec2(28.0f, _dialogH - 34.0f));
		_dialogNode->addChild(_playerAvatar, 5);
	}

	// Player Name
	string playerName = player ? player->getName() : "NARUTO";
	for (auto &c : playerName) c = toupper(c);
	_playerNameLabel = CCLabelTTF::create(playerName.c_str(), "Fonts/njnaruto.ttf", 13);
	_playerNameLabel->setColor(ccc3(255, 255, 255));
	_playerNameLabel->setAnchorPoint(Vec2(0, 0.5f));
	_playerNameLabel->setPosition(Vec2(52.0f, _dialogH - 24.0f));
	_dialogNode->addChild(_playerNameLabel, 5);

	// Player Status: "PLAYER ALIVE" (green) or "PLAYER DEAD" (red)
	_playerStatusLabel = CCLabelTTF::create("PLAYER ALIVE", "Fonts/njnaruto.ttf", 9);
	_playerStatusLabel->setColor(ccc3(110, 225, 75));
	_playerStatusLabel->setAnchorPoint(Vec2(0, 0.5f));
	_playerStatusLabel->setPosition(Vec2(52.0f, _dialogH - 36.0f));
	_dialogNode->addChild(_playerStatusLabel, 5);

	// Player Level: "LV 6"
	_playerLvLabel = CCLabelTTF::create("LV 6", "Fonts/njnaruto.ttf", 10);
	_playerLvLabel->setColor(ccc3(255, 255, 255));
	_playerLvLabel->setAnchorPoint(Vec2(0, 0.5f));
	_playerLvLabel->setPosition(Vec2(52.0f, _dialogH - 49.0f));
	_dialogNode->addChild(_playerLvLabel, 5);

	// 6 small orange star/square pips next to LV 6
	_playerLvStarsNode = Node::create();
	_playerLvStarsNode->setPosition(Vec2(78.0f, _dialogH - 52.0f));
	_dialogNode->addChild(_playerLvStarsNode, 5);

	// Realtime HP Bar
	float hpBarW = 124.0f;
	float hpBarH = 14.0f;
	float hpBarX = 8.0f;
	float hpBarY = _dialogH - 72.0f;

	_hpBarBg = LayerColor::create(ccc4(10, 10, 12, 255), hpBarW, hpBarH);
	_hpBarBg->setPosition(Vec2(hpBarX, hpBarY));
	_dialogNode->addChild(_hpBarBg, 4);

	_hpBarFill = LayerColor::create(ccc4(50, 205, 50, 255), hpBarW, hpBarH);
	_hpBarFill->setPosition(Vec2(hpBarX, hpBarY));
	_dialogNode->addChild(_hpBarFill, 5);

	_hpBarText = CCLabelTTF::create("HP 15500 / 15500", "Fonts/njnaruto.ttf", 9);
	_hpBarText->setColor(ccc3(255, 255, 255));
	_hpBarText->setAnchorPoint(Vec2(0.5f, 0.5f));
	_hpBarText->setPosition(Vec2(hpBarX + hpBarW * 0.5f, hpBarY + hpBarH * 0.5f));
	_dialogNode->addChild(_hpBarText, 6);

	// Player Gears Header
	_playerGearCountLabel = CCLabelTTF::create("GEAR 0/3", "Fonts/njnaruto.ttf", 9);
	_playerGearCountLabel->setColor(ccc3(255, 255, 255));
	_playerGearCountLabel->setAnchorPoint(Vec2(0, 0.5f));
	_playerGearCountLabel->setPosition(Vec2(8.0f, _dialogH - 84.0f));
	_dialogNode->addChild(_playerGearCountLabel, 5);

	CCLabelTTF *tapToRemoveLbl = CCLabelTTF::create("TAP TO REMOVE", "Fonts/njnaruto.ttf", 7);
	tapToRemoveLbl->setColor(ccc3(180, 180, 180));
	tapToRemoveLbl->setAnchorPoint(Vec2(1, 0.5f));
	tapToRemoveLbl->setPosition(Vec2(132.0f, _dialogH - 84.0f));
	_dialogNode->addChild(tapToRemoveLbl, 5);

	// Player 3 Gear Slots
	float slotY = _dialogH - 124.0f;
	for (int i = 0; i < 3; ++i)
	{
		float slotX = 10.0f + i * 42.0f;
		_playerGearSlots[i] = Sprite::create("UI/gearbg.png");
		if (!_playerGearSlots[i])
			_playerGearSlots[i] = Sprite::create("UI/Training/gearbg.png");

		if (_playerGearSlots[i])
		{
			_playerGearSlots[i]->setAnchorPoint(Vec2(0, 0));
			_playerGearSlots[i]->setPosition(Vec2(slotX, slotY));
			_dialogNode->addChild(_playerGearSlots[i], 5);
		}

		_playerGearIcons[i] = Sprite::create();
		_playerGearIcons[i]->setPosition(Vec2(slotX + 18.0f, slotY + 18.0f));
		_playerGearIcons[i]->setVisible(false);
		_dialogNode->addChild(_playerGearIcons[i], 6);

		// Record touch rectangle in screen coordinates
		_playerSlotRects[i] = Rect(_dialogX + slotX, _dialogY + slotY, 36.0f, 36.0f);
	}

	// Action Buttons: MAX LV and FULL HP side by side
	_maxLvItem = MenuItemSprite::create(
		Sprite::create("UI/Training/btn_maxlv.png"),
		Sprite::create("UI/Training/btn_maxlv2.png"),
		this, menu_selector(TrainingInspectorLayer::onMaxLvClicked));
	_maxLvItem->setScale(0.48f);
	_maxLvItem->setPosition(Vec2(36.0f, _dialogH - 150.0f));

	_fullHpItem = MenuItemSprite::create(
		Sprite::create("UI/Training/btn_fullhp.png"),
		Sprite::create("UI/Training/btn_fullhp2.png"),
		this, menu_selector(TrainingInspectorLayer::onFullHpClicked));
	_fullHpItem->setScale(0.48f);
	_fullHpItem->setPosition(Vec2(96.0f, _dialogH - 150.0f));

	// Action Button: KILL (wide button underneath)
	_killItem = MenuItemSprite::create(
		Sprite::create("UI/Training/btn_kill.png"),
		Sprite::create("UI/Training/btn_kill2.png"),
		this, menu_selector(TrainingInspectorLayer::onKillOrRespawnClicked));
	_killItem->setScale(0.48f);
	_killItem->setPosition(Vec2(66.0f, _dialogH - 176.0f));

	_killBtnLabel = CCLabelTTF::create("KILL", "Fonts/njnaruto.ttf", 12);
	_killBtnLabel->setColor(ccc3(255, 255, 255));
	_killBtnLabel->setPosition(Vec2(66.0f, _dialogH - 176.0f));
	_dialogNode->addChild(_killBtnLabel, 25);

	_playerActionsMenu = Menu::create(_maxLvItem, _fullHpItem, _killItem, nullptr);
	_playerActionsMenu->setPosition(Vec2(0, 0));
	_dialogNode->addChild(_playerActionsMenu, 20);

	// ==================== RIGHT PANEL: 15 GEAR GRID ====================
	float gridStartX = 148.0f;
	float gridStartY = _dialogH - 32.0f;
	float cellStepX = 46.0f;
	float cellStepY = 40.0f;

	for (int i = 0; i < kTotalGears; ++i)
	{
		int row = i / 5;
		int col = i % 5;
		float cx = gridStartX + col * cellStepX;
		float cy = gridStartY - row * cellStepY;

		_gearGridBg[i] = Sprite::create("UI/gearbg.png");
		if (!_gearGridBg[i])
			_gearGridBg[i] = Sprite::create("UI/Training/gearbg.png");

		if (_gearGridBg[i])
		{
			_gearGridBg[i]->setAnchorPoint(Vec2(0, 0));
			_gearGridBg[i]->setPosition(Vec2(cx, cy));
			_dialogNode->addChild(_gearGridBg[i], 5);
		}

		_gearGridIcons[i] = Sprite::createWithSpriteFrameName(format("gear_{:02d}.png", i).c_str());
		if (_gearGridIcons[i])
		{
			_gearGridIcons[i]->setScale(0.85f);
			_gearGridIcons[i]->setPosition(Vec2(cx + 18.0f, cy + 18.0f));
			_dialogNode->addChild(_gearGridIcons[i], 6);
		}

		_gearGridSo[i] = Sprite::createWithSpriteFrameName("gear_so.png");
		if (_gearGridSo[i])
		{
			_gearGridSo[i]->setScale(0.65f);
			_gearGridSo[i]->setPosition(Vec2(cx + 18.0f, cy + 18.0f));
			_gearGridSo[i]->setVisible(false);
			_dialogNode->addChild(_gearGridSo[i], 7);
		}

		_gearGridRects[i] = Rect(_dialogX + cx, _dialogY + cy, 36.0f, 36.0f);
	}

	// Selection Box (Orange highlight frame)
	_selectionBox = Sprite::create("UI/select_gears.png");
	if (!_selectionBox)
		_selectionBox = Sprite::create("UI/Training/select_gears.png");
	if (_selectionBox)
	{
		_selectionBox->setScale(0.78f);
		_dialogNode->addChild(_selectionBox, 8);
	}

	// ==================== DETAIL PANEL (BOTTOM RIGHT) ====================
	_gearTitleLabel = CCLabelTTF::create("SMOKE BOMB", "Fonts/njnaruto.ttf", 13);
	_gearTitleLabel->setColor(ccc3(255, 235, 120)); // Cream yellow
	_gearTitleLabel->setAnchorPoint(Vec2(0, 0.5f));
	_gearTitleLabel->setPosition(Vec2(148.0f, 84.0f));
	_dialogNode->addChild(_gearTitleLabel, 10);

	_gearTagLabel = CCLabelTTF::create("ACTIVE", "Fonts/njnaruto.ttf", 10);
	_gearTagLabel->setColor(ccc3(56, 192, 232)); // Cyan
	_gearTagLabel->setAnchorPoint(Vec2(1, 0.5f));
	_gearTagLabel->setPosition(Vec2(_dialogW - 14.0f, 84.0f));
	_dialogNode->addChild(_gearTagLabel, 10);

	_gearDescLabel = CCLabelTTF::create("", "Fonts/arial.ttf", 10, CCSize(226, 44), kCCTextAlignmentLeft);
	_gearDescLabel->setColor(ccc3(220, 220, 220));
	_gearDescLabel->setAnchorPoint(Vec2(0, 1));
	_gearDescLabel->setPosition(Vec2(148.0f, 74.0f));
	_dialogNode->addChild(_gearDescLabel, 10);

	// BUY Button
	Sprite *buyNormal = Sprite::create("UI/gearBuy_btn0.png");
	if (!buyNormal) buyNormal = Sprite::create("UI/Training/gearBuy_btn0.png");
	if (!buyNormal) buyNormal = Sprite::createWithSpriteFrameName("gearBuy_btn.png");

	Sprite *buySelected = Sprite::create("UI/gearBuy_btn1.png");
	if (!buySelected) buySelected = Sprite::create("UI/Training/gearBuy_btn1.png");
	if (!buySelected) buySelected = Sprite::createWithSpriteFrameName("gearBuy_btn2.png");

	_buyBtn = MenuItemSprite::create(buyNormal, buySelected, this, menu_selector(TrainingInspectorLayer::onBuyClicked));
	_buyBtn->setPosition(Vec2(_dialogW - 42.0f, 24.0f));

	// SELL Button
	Sprite *sellNormal = Sprite::createWithSpriteFrameName("gearSell_btn.png");
	Sprite *sellSelected = Sprite::createWithSpriteFrameName("gearSell_btn2.png");
	_sellBtn = MenuItemSprite::create(sellNormal, sellSelected, this, menu_selector(TrainingInspectorLayer::onSellClicked));
	_sellBtn->setPosition(Vec2(_dialogW - 42.0f, 24.0f));
	_sellBtn->setVisible(false);

	_buySellMenu = Menu::create(_buyBtn, _sellBtn, nullptr);
	_buySellMenu->setPosition(Vec2(0, 0));
	_dialogNode->addChild(_buySellMenu, 20);

	// Player Coin label at bottom
	string coinStr = format("GOLD: {}", player ? player->getCoin() : 5000);
	_playerCoinLabel = CCLabelTTF::create(coinStr.c_str(), "Fonts/njnaruto.ttf", 10);
	_playerCoinLabel->setColor(ccc3(255, 215, 0));
	_playerCoinLabel->setAnchorPoint(Vec2(0, 0.5f));
	_playerCoinLabel->setPosition(Vec2(148.0f, 24.0f));
	_dialogNode->addChild(_playerCoinLabel, 10);

	// Initial render
	updatePlayerUI();
	updateGearGridUI();
	updateSelectedGearDetail();
}

void TrainingInspectorLayer::onEnter()
{
	Layer::onEnter();
	Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -500, false);
}

void TrainingInspectorLayer::onExit()
{
	Layer::onExit();
	Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
}

void TrainingInspectorLayer::update(float dt)
{
	// Keep player HP and alive/dead state synced in realtime
	updatePlayerUI();
}

void TrainingInspectorLayer::updatePlayerUI()
{
	auto player = getPlayer();
	if (!player)
		return;

	bool isAlive = (player->getState() != State::DEAD);
	if (isAlive)
	{
		_playerStatusLabel->setString("PLAYER ALIVE");
		_playerStatusLabel->setColor(ccc3(110, 225, 75));
		_killBtnLabel->setString("KILL");
	}
	else
	{
		int timer = player->getRebornTime();
		_playerStatusLabel->setString(format("RESPAWN IN {}S", timer > 0 ? timer : 2).c_str());
		_playerStatusLabel->setColor(ccc3(230, 60, 60));
		_killBtnLabel->setString("RESPAWN NOW");
	}

	uint32_t lv = player->getLV();
	_playerLvLabel->setString(format("LV {}", lv).c_str());

	// Update level star pips
	if (_playerLvStarsNode)
	{
		_playerLvStarsNode->removeAllChildren();
		for (uint32_t i = 0; i < lv && i < 6; ++i)
		{
			LayerColor *pip = LayerColor::create(ccc4(240, 140, 20, 255), 5.5f, 5.5f);
			pip->setPosition(Vec2(i * 7.5f, 0));
			_playerLvStarsNode->addChild(pip);
		}
	}

	// Update HP bar
	uint32_t currHP = player->getHP();
	uint32_t maxHP = player->getMaxHP();
	if (maxHP == 0) maxHP = 15500;
	float pct = clampf((float)currHP / (float)maxHP, 0.0f, 1.0f);
	_hpBarFill->setContentSize(CCSize(124.0f * pct, 14.0f));
	_hpBarText->setString(format("HP {} / {}", currHP, maxHP).c_str());

	// Update Player Gear Slots
	auto &gears = player->getGearArray();
	_playerGearCountLabel->setString(format("GEAR {}/3", gears.size()).c_str());

	for (int i = 0; i < 3; ++i)
	{
		if (i < (int)gears.size())
		{
			int gType = (int)gears[i];
			auto frame = getSpriteFrame("gear_{:02d}.png", gType);
			if (frame)
			{
				_playerGearIcons[i]->setDisplayFrame(frame);
				_playerGearIcons[i]->setScale(0.85f);
				_playerGearIcons[i]->setVisible(true);
			}
		}
		else
		{
			_playerGearIcons[i]->setVisible(false);
		}
	}
}

void TrainingInspectorLayer::updateGearGridUI()
{
	auto player = getPlayer();
	static const std::vector<GearType> s_emptyGears;
	const auto &playerGears = player ? player->getGearArray() : s_emptyGears;

	for (int i = 0; i < kTotalGears; ++i)
	{
		bool owned = false;
		for (auto g : playerGears)
		{
			if ((int)g == i)
			{
				owned = true;
				break;
			}
		}
		if (_gearGridSo[i])
		{
			_gearGridSo[i]->setVisible(owned);
		}
	}

	// Position selection box over the selected gear
	int col = _selectedGearIndex % 5;
	int row = _selectedGearIndex / 5;
	float gridStartX = 148.0f;
	float gridStartY = _dialogH - 32.0f;
	float cellStepX = 46.0f;
	float cellStepY = 40.0f;

	if (_selectionBox)
	{
		_selectionBox->setPosition(Vec2(gridStartX + col * cellStepX + 18.0f, gridStartY - row * cellStepY + 18.0f));
	}
}

void TrainingInspectorLayer::updateSelectedGearDetail()
{
	if (_selectedGearIndex < 0 || _selectedGearIndex >= kTotalGears)
		return;

	const auto &info = kGearsInfo[_selectedGearIndex];
	bool isSupportedGear = _selectedGearIndex < static_cast<int>(GearType::None);

	_gearTitleLabel->setString(info.title);

	if (!isSupportedGear)
	{
		_gearTagLabel->setString("LOCKED");
		_gearTagLabel->setColor(ccc3(150, 150, 150));
	}
	else if (info.isActive)
	{
		_gearTagLabel->setString("ACTIVE");
		_gearTagLabel->setColor(ccc3(56, 192, 232)); // Cyan
	}
	else
	{
		_gearTagLabel->setString("PASSIVE");
		_gearTagLabel->setColor(ccc3(88, 216, 88)); // Light green
	}

	_gearDescLabel->setString(isSupportedGear ? info.desc : "This gear is not available in this build.");

	// Check ownership by player
	auto player = getPlayer();
	bool playerOwns = false;
	if (player)
	{
		for (auto g : player->getGearArray())
		{
			if ((int)g == _selectedGearIndex)
			{
				playerOwns = true;
				break;
			}
		}
		_playerCoinLabel->setString(format("GOLD: {}", player->getCoin()).c_str());
	}

	if (playerOwns)
	{
		_buyBtn->setVisible(false);
		_sellBtn->setVisible(true);
	}
	else if (!isSupportedGear)
	{
		_buyBtn->setVisible(false);
		_sellBtn->setVisible(false);
	}
	else
	{
		_buyBtn->setVisible(true);
		_sellBtn->setVisible(false);
	}
}

void TrainingInspectorLayer::onMaxLvClicked(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
	}

	auto player = getPlayer();
	if (player)
	{
		player->setLV(6);
		player->setEXP(2500);
		player->setHPValue(player->getMaxHP());
		if (player->_hpBar)
		{
			auto frame = getSpriteFrame("hp_bottom6.png");
			if (frame)
				player->_hpBar->getHPBottom()->setDisplayFrame(frame);
		}
		updatePlayerUI();
	}
}

void TrainingInspectorLayer::onFullHpClicked(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
	}

	auto player = getPlayer();
	if (player)
	{
		player->setHPValue(player->getMaxHP());
		updatePlayerUI();
	}
}

void TrainingInspectorLayer::onKillOrRespawnClicked(Ref *sender)
{
	auto player = getPlayer();
	if (!player)
		return;

	if (player->getState() != State::DEAD)
	{
		// Kill player
		if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
		{
			SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
		}
		player->dead();
		updatePlayerUI();
	}
	else
	{
		// Respawn instantly
		if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
		{
			SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
		}
		player->unschedule(schedule_selector(Hero::reborn));
		player->reborn(0.0f);
		player->setHPValue(player->getMaxHP());
		player->idle();
		updatePlayerUI();
	}
}

void TrainingInspectorLayer::onBuyClicked(Ref *sender)
{
	auto player = getPlayer();
	if (!player)
		return;

	if (_selectedGearIndex < 0 || _selectedGearIndex >= kTotalGears ||
		_selectedGearIndex >= static_cast<int>(GearType::None))
		return;

	const auto &info = kGearsInfo[_selectedGearIndex];

	// Ensure player has slot space and enough coin
	if (player->getGearArray().size() >= 3)
	{
		if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
		{
			SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/cancel.ogg");
		}
		return;
	}

	if (player->getCoin() < info.cost)
	{
		if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
		{
			SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/cancel.ogg");
		}
		return;
	}

	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
	}

	GearType gType = static_cast<GearType>(_selectedGearIndex);
	if (player->setGear(gType))
	{
		if (getGameLayer() && getGameLayer()->getHudLayer())
		{
			getGameLayer()->getHudLayer()->updateGears();
		}
		updateGearGridUI();
		updateSelectedGearDetail();
	}
}

void TrainingInspectorLayer::onSellClicked(Ref *sender)
{
	auto player = getPlayer();
	if (!player)
		return;

	if (_selectedGearIndex < 0 || _selectedGearIndex >= kTotalGears)
		return;

	GearType gType = static_cast<GearType>(_selectedGearIndex);
	if (player->removeGear(gType, true))
	{
		if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
		{
			SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
		}
		if (getGameLayer() && getGameLayer()->getHudLayer())
		{
			getGameLayer()->getHudLayer()->updateGears();
		}
		updateGearGridUI();
		updateSelectedGearDetail();
	}
}

void TrainingInspectorLayer::onCloseClicked(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/cancel.ogg");
	}

	if (getGameLayer() && getGameLayer()->getHudLayer())
	{
		getGameLayer()->getHudLayer()->updateGears();
	}

	Director::sharedDirector()->popScene();

	if (getGameLayer())
	{
		getGameLayer()->_isGear = false;
	}
}

void TrainingInspectorLayer::keyBackClicked()
{
	onCloseClicked(nullptr);
}

bool TrainingInspectorLayer::ccTouchBegan(Touch *touch, Event *event)
{
	_touchStart = touch->getLocation();
	_touchMoved = false;
	return true;
}

void TrainingInspectorLayer::ccTouchMoved(Touch *touch, Event *event)
{
	if (_touchStart.getDistance(touch->getLocation()) > 8.0f)
	{
		_touchMoved = true;
	}
}

void TrainingInspectorLayer::ccTouchEnded(Touch *touch, Event *event)
{
	if (_touchMoved)
		return;

	Vec2 touchLoc = touch->getLocation();

	// Check if tapped on one of player's 3 gear slots
	auto player = getPlayer();
	for (int i = 0; i < 3; ++i)
	{
		if (_playerSlotRects[i].containsPoint(touchLoc))
		{
			if (player)
			{
				auto &gears = player->getGearArray();
				if (i < (int)gears.size())
				{
					// Tap to remove player gear
					if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
					{
						SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
					}
					if (player->removeGear(gears[i], false))
					{
						if (getGameLayer() && getGameLayer()->getHudLayer())
						{
							getGameLayer()->getHudLayer()->updateGears();
						}
						updatePlayerUI();
						updateGearGridUI();
						updateSelectedGearDetail();
					}
					return;
				}
				else if (gears.size() < 3 && _selectedGearIndex < static_cast<int>(GearType::None))
				{
					// Equip selected gear to player
					GearType gType = static_cast<GearType>(_selectedGearIndex);
					bool alreadyEquipped = std::find(gears.begin(), gears.end(), gType) != gears.end();
					if (!alreadyEquipped && player->setGear(gType))
					{
						if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
						{
							SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
						}
						if (getGameLayer() && getGameLayer()->getHudLayer())
						{
							getGameLayer()->getHudLayer()->updateGears();
						}
						updatePlayerUI();
						updateGearGridUI();
						updateSelectedGearDetail();
						return;
					}
				}
			}
		}
	}

	// Check if tapped on one of 15 gear grid cells
	for (int i = 0; i < kTotalGears; ++i)
	{
		if (_gearGridRects[i].containsPoint(touchLoc))
		{
			if (_selectedGearIndex != i)
			{
				_selectedGearIndex = i;
				if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
				{
					SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
				}
				updateGearGridUI();
				updateSelectedGearDetail();
			}
			return;
		}
	}
}
