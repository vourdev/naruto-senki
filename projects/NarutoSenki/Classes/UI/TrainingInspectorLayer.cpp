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
	{ "SMOKE BOMB", true, 1000, "Raises movement speed for 6 seconds and turns\ninvisible for the first 3." },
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

CharacterBase *TrainingInspectorLayer::getTarget()
{
	auto gameLayer = getGameLayer();
	if (!gameLayer)
		return nullptr;

	// In Training mode, prefer the COM dummy hero as the inspection & control target
	for (auto hero : gameLayer->_CharacterArray)
	{
		if (hero && hero->isCom())
			return hero;
	}

	// Fallback to player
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

	// Dark semi-transparent dim over full screen
	LayerColor *blend = LayerColor::create(ccc4(0, 0, 0, 185), winSize.width, winSize.height);
	addChild(blend, 1);

	setupUI();

	scheduleUpdate();
	setKeypadEnabled(true);

	return true;
}

void TrainingInspectorLayer::setupUI()
{
	// Proportional dialog dimensions matching the reference mockup (aspect ratio ~1.61)
	_dialogW = 454.0f;
	_dialogH = 282.0f;
	_dialogX = (winSize.width - _dialogW) * 0.5f;
	_dialogY = (winSize.height - _dialogH) * 0.5f;

	_dialogNode = Node::create();
	_dialogNode->setPosition(Vec2(_dialogX, _dialogY));
	addChild(_dialogNode, 10);

	// Main dialog dark background box
	LayerColor *dialogBg = LayerColor::create(ccc4(14, 15, 18, 250), _dialogW, _dialogH);
	dialogBg->setAnchorPoint(Vec2(0, 0));
	dialogBg->setPosition(Vec2(0, 0));
	_dialogNode->addChild(dialogBg, 0);

	// Outer Red Borders
	ccColor4B redBorder = ccc4(180, 28, 28, 255);
	LayerColor *borderTop = LayerColor::create(redBorder, _dialogW, 1.5f);
	borderTop->setPosition(Vec2(0, _dialogH - 1.5f));
	_dialogNode->addChild(borderTop, 1);

	LayerColor *borderBottom = LayerColor::create(redBorder, _dialogW, 1.5f);
	borderBottom->setPosition(Vec2(0, 0));
	_dialogNode->addChild(borderBottom, 1);

	LayerColor *borderLeft = LayerColor::create(redBorder, 1.5f, _dialogH);
	borderLeft->setPosition(Vec2(0, 0));
	_dialogNode->addChild(borderLeft, 1);

	LayerColor *borderRight = LayerColor::create(redBorder, 1.5f, _dialogH);
	borderRight->setPosition(Vec2(_dialogW - 1.5f, 0));
	_dialogNode->addChild(borderRight, 1);

	// Top Decorative Scroll Header inside the dialog
	Sprite *scrollBar = Sprite::create("menu_bar3.png");
	if (scrollBar)
	{
		scrollBar->setTextureRect(CCRect(0, 0, _dialogW - 3.0f, 22.0f));
		scrollBar->setAnchorPoint(Vec2(0, 1));
		scrollBar->setPosition(Vec2(1.5f, _dialogH - 1.5f));
		_dialogNode->addChild(scrollBar, 2);
	}

	Sprite *stitchBar = Sprite::create("menu_bar2.png");
	if (stitchBar)
	{
		stitchBar->setTextureRect(CCRect(0, 0, _dialogW - 3.0f, 14.0f));
		stitchBar->setAnchorPoint(Vec2(0, 1));
		stitchBar->setPosition(Vec2(1.5f, _dialogH - 23.5f));
		_dialogNode->addChild(stitchBar, 2);
	}

	// Close Button ('X' icon) at top-right inside the decorative header
	MenuItem *closeItem = MenuItemSprite::create(
		Sprite::createWithSpriteFrameName("close_btn1.png"),
		Sprite::createWithSpriteFrameName("close_btn2.png"),
		this, menu_selector(TrainingInspectorLayer::onCloseClicked));
	if (closeItem)
	{
		closeItem->setScale(0.85f);
		closeItem->setPosition(Vec2(_dialogW - 18.0f, _dialogH - 18.0f));

		Menu *topMenu = Menu::create(closeItem, nullptr);
		topMenu->setPosition(Vec2(0, 0));
		_dialogNode->addChild(topMenu, 50);
	}

	// Vertical divider line between left panel and right panel
	LayerColor *panelDivider = LayerColor::create(ccc4(40, 42, 50, 255), 1.5f, _dialogH - 45.0f);
	panelDivider->setPosition(Vec2(166.0f, 8.0f));
	_dialogNode->addChild(panelDivider, 1);

	// ==================== LEFT PANEL: TARGET (DUMMY) INSPECTOR ====================
	auto target = getTarget();
	string targetName = target ? target->getName() : "Naruto";

	// Avatar sprite resolution
	_targetAvatar = Sprite::createWithSpriteFrameName(format("{}_avatar.png", targetName).c_str());
	if (!_targetAvatar)
		_targetAvatar = Sprite::createWithSpriteFrameName(format("{}_avator.png", targetName).c_str());
	if (!_targetAvatar)
		_targetAvatar = Sprite::createWithSpriteFrameName(format("{}_rp.png", targetName).c_str());
	if (!_targetAvatar)
		_targetAvatar = Sprite::create(format("Report/{}_rp.png", targetName).c_str());
	if (!_targetAvatar)
		_targetAvatar = Sprite::create(format("UI/{}_avatar.png", targetName).c_str());
	if (!_targetAvatar)
		_targetAvatar = Sprite::create(format("UI/{}_avator.png", targetName).c_str());
	if (!_targetAvatar)
		_targetAvatar = Sprite::createWithSpriteFrameName("Naruto_avatar.png");

	if (_targetAvatar)
	{
		float maxDim = std::max(_targetAvatar->getContentSize().width, _targetAvatar->getContentSize().height);
		if (maxDim > 0.0f)
			_targetAvatar->setScale(46.0f / maxDim);
		_targetAvatar->setPosition(Vec2(34.0f, 208.0f));
		_dialogNode->addChild(_targetAvatar, 5);
	}

	// Target Name (HD 2x supersampled)
	string displayName = targetName;
	for (auto &c : displayName) c = toupper(c);
	_targetNameLabel = CCLabelTTF::create(displayName.c_str(), "Fonts/njnaruto.ttf", 26);
	_targetNameLabel->setScale(0.5f);
	_targetNameLabel->setColor(ccc3(255, 255, 255));
	_targetNameLabel->setAnchorPoint(Vec2(0, 0.5f));
	_targetNameLabel->setPosition(Vec2(60.0f, 222.0f));
	_dialogNode->addChild(_targetNameLabel, 5);

	// Target Status: "DUMMY ALIVE" (lime green) or "DUMMY DEAD" (HD 2x supersampled)
	bool isDummy = target ? target->isCom() : true;
	_targetStatusLabel = CCLabelTTF::create(isDummy ? "DUMMY ALIVE" : "PLAYER ALIVE", "Fonts/njnaruto.ttf", 20);
	_targetStatusLabel->setScale(0.5f);
	_targetStatusLabel->setColor(ccc3(118, 224, 40));
	_targetStatusLabel->setAnchorPoint(Vec2(0, 0.5f));
	_targetStatusLabel->setPosition(Vec2(60.0f, 208.0f));
	_dialogNode->addChild(_targetStatusLabel, 5);

	// Target Level: "LV 6" (HD 2x supersampled)
	_targetLvLabel = CCLabelTTF::create("LV 6", "Fonts/njnaruto.ttf", 22);
	_targetLvLabel->setScale(0.5f);
	_targetLvLabel->setColor(ccc3(255, 255, 255));
	_targetLvLabel->setAnchorPoint(Vec2(0, 0.5f));
	_targetLvLabel->setPosition(Vec2(60.0f, 194.0f));
	_dialogNode->addChild(_targetLvLabel, 5);

	// 6 small orange star/square pips next to LV
	_targetLvStarsNode = Node::create();
	_targetLvStarsNode->setPosition(Vec2(92.0f, 191.0f));
	_dialogNode->addChild(_targetLvStarsNode, 5);

	// Realtime HP Bar (Width 150px, Height 16px)
	float hpBarW = 150.0f;
	float hpBarH = 16.0f;
	float hpBarX = 8.0f;
	float hpBarY = 162.0f;

	_hpBarBg = LayerColor::create(ccc4(12, 14, 16, 255), hpBarW, hpBarH);
	_hpBarBg->setPosition(Vec2(hpBarX, hpBarY));
	_dialogNode->addChild(_hpBarBg, 4);

	_hpBarFill = LayerColor::create(ccc4(65, 195, 80, 255), hpBarW, hpBarH);
	_hpBarFill->setPosition(Vec2(hpBarX, hpBarY));
	_dialogNode->addChild(_hpBarFill, 5);

	// 1px border around HP bar
	LayerColor *hpBorderTop = LayerColor::create(ccc4(35, 38, 45, 255), hpBarW, 1.0f);
	hpBorderTop->setPosition(Vec2(hpBarX, hpBarY + hpBarH - 1.0f));
	_dialogNode->addChild(hpBorderTop, 6);
	LayerColor *hpBorderBot = LayerColor::create(ccc4(35, 38, 45, 255), hpBarW, 1.0f);
	hpBorderBot->setPosition(Vec2(hpBarX, hpBarY));
	_dialogNode->addChild(hpBorderBot, 6);
	LayerColor *hpBorderL = LayerColor::create(ccc4(35, 38, 45, 255), 1.0f, hpBarH);
	hpBorderL->setPosition(Vec2(hpBarX, hpBarY));
	_dialogNode->addChild(hpBorderL, 6);
	LayerColor *hpBorderR = LayerColor::create(ccc4(35, 38, 45, 255), 1.0f, hpBarH);
	hpBorderR->setPosition(Vec2(hpBarX + hpBarW - 1.0f, hpBarY));
	_dialogNode->addChild(hpBorderR, 6);

	// Centered HP text (HD 2x supersampled)
	_hpBarText = CCLabelTTF::create("HP 15500 / 15500", "Fonts/njnaruto.ttf", 20);
	_hpBarText->setScale(0.5f);
	_hpBarText->setColor(ccc3(255, 255, 255));
	_hpBarText->setAnchorPoint(Vec2(0.5f, 0.5f));
	_hpBarText->setPosition(Vec2(hpBarX + hpBarW * 0.5f, hpBarY + hpBarH * 0.5f));
	_dialogNode->addChild(_hpBarText, 7);

	// Target Gears Header
	_gearCountLabel = CCLabelTTF::create("GEAR 0/3", "Fonts/njnaruto.ttf", 20);
	_gearCountLabel->setScale(0.5f);
	_gearCountLabel->setColor(ccc3(255, 255, 255));
	_gearCountLabel->setAnchorPoint(Vec2(0, 0.5f));
	_gearCountLabel->setPosition(Vec2(8.0f, 146.0f));
	_dialogNode->addChild(_gearCountLabel, 5);

	_tapToRemoveLabel = CCLabelTTF::create("TAP TO REMOVE", "Fonts/njnaruto.ttf", 18);
	_tapToRemoveLabel->setScale(0.5f);
	_tapToRemoveLabel->setColor(ccc3(180, 180, 180));
	_tapToRemoveLabel->setAnchorPoint(Vec2(1, 0.5f));
	_tapToRemoveLabel->setPosition(Vec2(158.0f, 146.0f));
	_dialogNode->addChild(_tapToRemoveLabel, 5);

	// Target 3 Gear Slots (Width 44px, Height 42px each)
	float slotY = 96.0f;
	for (int i = 0; i < 3; ++i)
	{
		float slotX = 10.0f + i * 50.0f;
		_gearSlots[i] = Sprite::create("UI/Training/gearbg.png");
		if (!_gearSlots[i])
			_gearSlots[i] = Sprite::create("UI/gearbg.png");

		if (_gearSlots[i])
		{
			_gearSlots[i]->setScaleX(44.0f / _gearSlots[i]->getContentSize().width);
			_gearSlots[i]->setScaleY(42.0f / _gearSlots[i]->getContentSize().height);
			_gearSlots[i]->setAnchorPoint(Vec2(0, 0));
			_gearSlots[i]->setPosition(Vec2(slotX, slotY));
			_dialogNode->addChild(_gearSlots[i], 5);
		}

		_gearIcons[i] = Sprite::create();
		_gearIcons[i]->setPosition(Vec2(slotX + 22.0f, slotY + 21.0f));
		_gearIcons[i]->setVisible(false);
		_dialogNode->addChild(_gearIcons[i], 6);

		// Glowing orange border on equipped slot
		_gearBorders[i] = Sprite::create("UI/Training/gear_border_orange.png");
		if (_gearBorders[i])
		{
			_gearBorders[i]->setPosition(Vec2(slotX + 22.0f, slotY + 21.0f));
			_gearBorders[i]->setVisible(false);
			_dialogNode->addChild(_gearBorders[i], 7);
		}

		_slotRects[i] = Rect(_dialogX + slotX, _dialogY + slotY, 44.0f, 42.0f);
	}

	// Action Buttons: MAX LV and FULL HP side by side
	_maxLvItem = MenuItemSprite::create(
		Sprite::create("UI/Training/btn_maxlv.png"),
		Sprite::create("UI/Training/btn_maxlv2.png"),
		this, menu_selector(TrainingInspectorLayer::onMaxLvClicked));
	if (_maxLvItem)
	{
		_maxLvItem->setScale(74.0f / _maxLvItem->getContentSize().width);
		_maxLvItem->setPosition(Vec2(44.0f, 68.0f));
	}

	_fullHpItem = MenuItemSprite::create(
		Sprite::create("UI/Training/btn_fullhp.png"),
		Sprite::create("UI/Training/btn_fullhp2.png"),
		this, menu_selector(TrainingInspectorLayer::onFullHpClicked));
	if (_fullHpItem)
	{
		_fullHpItem->setScale(74.0f / _fullHpItem->getContentSize().width);
		_fullHpItem->setPosition(Vec2(122.0f, 68.0f));
	}

	// Action Button: KILL / RESPAWN (proportional size and reduced top gap)
	bool isAlive = (target && target->getState() != State::DEAD);
	_wasTargetAlive = isAlive;

	const char *killNormal = isAlive ? "UI/Training/btn_kill.png" : "UI/Training/btn_respawn.png";
	const char *killPressed = isAlive ? "UI/Training/btn_kill2.png" : "UI/Training/btn_respawn2.png";
	_killItem = MenuItemSprite::create(
		Sprite::create(killNormal),
		Sprite::create(killPressed),
		this, menu_selector(TrainingInspectorLayer::onKillOrRespawnClicked));
	if (_killItem)
	{
		_killItem->setScale(134.0f / _killItem->getContentSize().width);
		_killItem->setPosition(Vec2(83.0f, 35.0f));
	}

	_actionMenu = Menu::create(_maxLvItem, _fullHpItem, _killItem, nullptr);
	_actionMenu->setPosition(Vec2(0, 0));
	_dialogNode->addChild(_actionMenu, 20);

	// ==================== RIGHT PANEL: 15 GEAR GRID ====================
	float gridStartX = 178.0f;
	float gridStartY = 194.0f;
	float stepX = 52.0f;
	float stepY = 48.0f;

	for (int i = 0; i < kTotalGears; ++i)
	{
		int row = i / 5;
		int col = i % 5;
		float cx = gridStartX + col * stepX;
		float cy = gridStartY - row * stepY;

		_gridBgs[i] = Sprite::create("UI/Training/gearbg.png");
		if (!_gridBgs[i])
			_gridBgs[i] = Sprite::create("UI/gearbg.png");

		if (_gridBgs[i])
		{
			_gridBgs[i]->setScaleX(44.0f / _gridBgs[i]->getContentSize().width);
			_gridBgs[i]->setScaleY(42.0f / _gridBgs[i]->getContentSize().height);
			_gridBgs[i]->setAnchorPoint(Vec2(0, 0));
			_gridBgs[i]->setPosition(Vec2(cx, cy));
			_dialogNode->addChild(_gridBgs[i], 5);
		}

		_gridIcons[i] = Sprite::createWithSpriteFrameName(format("gear_{:02d}.png", i).c_str());
		if (_gridIcons[i])
		{
			_gridIcons[i]->setScale(0.95f);
			_gridIcons[i]->setPosition(Vec2(cx + 22.0f, cy + 21.0f));
			_dialogNode->addChild(_gridIcons[i], 6);
		}

		// Glowing orange frame on equipped gear
		_gridEquippedBorders[i] = Sprite::create("UI/Training/gear_border_orange.png");
		if (_gridEquippedBorders[i])
		{
			_gridEquippedBorders[i]->setPosition(Vec2(cx + 22.0f, cy + 21.0f));
			_gridEquippedBorders[i]->setVisible(false);
			_dialogNode->addChild(_gridEquippedBorders[i], 7);
		}

		_gridRects[i] = Rect(_dialogX + cx, _dialogY + cy, 44.0f, 42.0f);
	}

	// Selection Box (Glowing orange frame with bright corners)
	_selectionBox = Sprite::create("UI/Training/gear_border_selected.png");
	if (!_selectionBox)
		_selectionBox = Sprite::create("UI/Training/gear_border_orange.png");
	if (_selectionBox)
	{
		_dialogNode->addChild(_selectionBox, 9);
	}

	// ==================== DETAIL PANEL (BOTTOM RIGHT) ====================
	_gearTitleLabel = CCLabelTTF::create("SMOKE BOMB", "Fonts/njnaruto.ttf", 28);
	_gearTitleLabel->setScale(0.5f);
	_gearTitleLabel->setColor(ccc3(255, 228, 110)); // Cream yellow
	_gearTitleLabel->setAnchorPoint(Vec2(0, 0.5f));
	_gearTitleLabel->setPosition(Vec2(178.0f, 74.0f));
	_dialogNode->addChild(_gearTitleLabel, 10);

	_gearTagLabel = CCLabelTTF::create("ACTIVE", "Fonts/njnaruto.ttf", 22);
	_gearTagLabel->setScale(0.5f);
	_gearTagLabel->setColor(ccc3(56, 192, 232)); // Bright cyan
	_gearTagLabel->setAnchorPoint(Vec2(1, 0.5f));
	_gearTagLabel->setPosition(Vec2(430.0f, 74.0f));
	_dialogNode->addChild(_gearTagLabel, 10);

	// Crisp HD description text: 2x supersampled (504x96 at 22pt scaled down to 252x48)
	_gearDescLabel = CCLabelTTF::create("", "Fonts/arial.ttf", 22, CCSize(504, 96), kCCTextAlignmentLeft);
	_gearDescLabel->setScale(0.5f);
	_gearDescLabel->setColor(ccc3(220, 222, 228));
	_gearDescLabel->setAnchorPoint(Vec2(0, 1.0f));
	_gearDescLabel->setPosition(Vec2(178.0f, 62.0f));
	_dialogNode->addChild(_gearDescLabel, 10);

	// Initial render
	updateTargetUI();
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
	updateTargetUI();
}

void TrainingInspectorLayer::updateTargetUI()
{
	auto target = getTarget();
	if (!target)
		return;

	bool isAlive = (target->getState() != State::DEAD);
	bool isDummy = target->isCom();

	if (isAlive)
	{
		_targetStatusLabel->setString(isDummy ? "DUMMY ALIVE" : "PLAYER ALIVE");
		_targetStatusLabel->setColor(ccc3(118, 224, 40));
	}
	else
	{
		int timer = target->getRebornTime();
		_targetStatusLabel->setString(format("RESPAWN IN {}S", timer > 0 ? timer : 2).c_str());
		_targetStatusLabel->setColor(ccc3(230, 60, 60));
	}

	if (_killItem && _wasTargetAlive != isAlive)
	{
		_wasTargetAlive = isAlive;
		if (isAlive)
		{
			_killItem->setNormalImage(Sprite::create("UI/Training/btn_kill.png"));
			_killItem->setSelectedImage(Sprite::create("UI/Training/btn_kill2.png"));
		}
		else
		{
			_killItem->setNormalImage(Sprite::create("UI/Training/btn_respawn.png"));
			_killItem->setSelectedImage(Sprite::create("UI/Training/btn_respawn2.png"));
		}
		_killItem->setScale(134.0f / _killItem->getContentSize().width);
	}

	uint32_t lv = target->getLV();
	_targetLvLabel->setString(format("LV {}", lv).c_str());

	// Update level star/square pips
	if (_targetLvStarsNode)
	{
		_targetLvStarsNode->removeAllChildren();
		for (uint32_t i = 0; i < lv && i < 6; ++i)
		{
			LayerColor *pip = LayerColor::create(ccc4(245, 140, 20, 255), 6.0f, 6.0f);
			pip->setPosition(Vec2(i * 8.0f, 0));
			_targetLvStarsNode->addChild(pip);
		}
	}

	// Update HP bar
	uint32_t currHP = target->getHP();
	uint32_t maxHP = target->getMaxHP();
	if (maxHP == 0) maxHP = 15500;
	float pct = clampf((float)currHP / (float)maxHP, 0.0f, 1.0f);
	_hpBarFill->setContentSize(CCSize(150.0f * pct, 16.0f));
	_hpBarText->setString(format("HP {} / {}", currHP, maxHP).c_str());

	// Update Target Gear Slots
	auto &gears = target->getGearArray();
	_gearCountLabel->setString(format("GEAR {}/3", gears.size()).c_str());

	for (int i = 0; i < 3; ++i)
	{
		if (i < (int)gears.size())
		{
			int gType = (int)gears[i];
			auto frame = getSpriteFrame("gear_{:02d}.png", gType);
			if (frame)
			{
				_gearIcons[i]->setDisplayFrame(frame);
				_gearIcons[i]->setScale(0.95f);
				_gearIcons[i]->setVisible(true);
			}
			if (_gearBorders[i])
			{
				_gearBorders[i]->setVisible(true);
			}
		}
		else
		{
			_gearIcons[i]->setVisible(false);
			if (_gearBorders[i])
			{
				_gearBorders[i]->setVisible(false);
			}
		}
	}
}

void TrainingInspectorLayer::updateGearGridUI()
{
	auto target = getTarget();
	static const std::vector<GearType> s_emptyGears;
	const auto &targetGears = target ? target->getGearArray() : s_emptyGears;

	for (int i = 0; i < kTotalGears; ++i)
	{
		bool owned = false;
		for (auto g : targetGears)
		{
			if ((int)g == i)
			{
				owned = true;
				break;
			}
		}
		if (_gridEquippedBorders[i])
		{
			_gridEquippedBorders[i]->setVisible(owned);
		}
	}

	// Position selection box over the selected gear
	int col = _selectedGearIndex % 5;
	int row = _selectedGearIndex / 5;
	float gridStartX = 178.0f;
	float gridStartY = 194.0f;
	float stepX = 52.0f;
	float stepY = 48.0f;

	if (_selectionBox)
	{
		_selectionBox->setPosition(Vec2(gridStartX + col * stepX + 22.0f, gridStartY - row * stepY + 21.0f));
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
		_gearTagLabel->setColor(ccc3(56, 192, 232)); // Bright cyan
	}
	else
	{
		_gearTagLabel->setString("PASSIVE");
		_gearTagLabel->setColor(ccc3(88, 216, 88)); // Light green
	}

	_gearDescLabel->setString(isSupportedGear ? info.desc : "This gear is not available in this build.");
}

void TrainingInspectorLayer::onMaxLvClicked(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
	}

	auto target = getTarget();
	if (target)
	{
		target->setLV(6);
		target->setEXP(2500);
		target->setHPValue(target->getMaxHP());
		if (target->_hpBar)
		{
			auto frame = getSpriteFrame("hp_bottom6.png");
			if (frame)
				target->_hpBar->getHPBottom()->setDisplayFrame(frame);
		}
		updateTargetUI();
	}
}

void TrainingInspectorLayer::onFullHpClicked(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
	}

	auto target = getTarget();
	if (target)
	{
		target->setHPValue(target->getMaxHP());
		updateTargetUI();
	}
}

void TrainingInspectorLayer::onKillOrRespawnClicked(Ref *sender)
{
	auto target = getTarget();
	if (!target)
		return;

	if (target->getState() != State::DEAD)
	{
		if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
		{
			SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
		}
		target->dead();
		updateTargetUI();
	}
	else
	{
		if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
		{
			SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
		}
		target->unschedule(schedule_selector(Hero::reborn));
		target->reborn(0.0f);
		target->setHPValue(target->getMaxHP());
		target->idle();
		updateTargetUI();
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
	auto target = getTarget();

	// Check if tapped on one of target's 3 equipped gear slots
	for (int i = 0; i < 3; ++i)
	{
		if (_slotRects[i].containsPoint(touchLoc))
		{
			if (target)
			{
				auto &gears = target->getGearArray();
				if (i < (int)gears.size())
				{
					// Tap to remove gear
					if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
					{
						SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/cancel.ogg");
					}
					if (target->removeGear(gears[i], false))
					{
						if (target->isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
						{
							getGameLayer()->getHudLayer()->updateGears();
						}
						updateTargetUI();
						updateGearGridUI();
						updateSelectedGearDetail();
					}
					return;
				}
				else if (gears.size() < 3 && _selectedGearIndex < static_cast<int>(GearType::None))
				{
					// Tap empty slot to equip selected gear
					GearType gType = static_cast<GearType>(_selectedGearIndex);
					bool alreadyEquipped = std::find(gears.begin(), gears.end(), gType) != gears.end();
					if (!alreadyEquipped && target->setGear(gType))
					{
						if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
						{
							SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
						}
						if (target->isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
						{
							getGameLayer()->getHudLayer()->updateGears();
						}
						updateTargetUI();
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
		if (_gridRects[i].containsPoint(touchLoc))
		{
			_selectedGearIndex = i;
			if (target && i < static_cast<int>(GearType::None))
			{
				auto &gears = target->getGearArray();
				GearType gType = static_cast<GearType>(i);
				bool alreadyEquipped = std::find(gears.begin(), gears.end(), gType) != gears.end();

				if (!alreadyEquipped)
				{
					// 1st click on unequipped gear: automatically equip it!
					if (gears.size() < 3 && target->setGear(gType))
					{
						if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
						{
							SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
						}
						if (target->isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
						{
							getGameLayer()->getHudLayer()->updateGears();
						}
					}
					else
					{
						if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
						{
							SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
						}
					}
				}
				else
				{
					// 2nd click (or clicking an already equipped gear): automatically remove it!
					if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
					{
						SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/cancel.ogg");
					}
					if (target->removeGear(gType, false))
					{
						if (target->isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
						{
							getGameLayer()->getHudLayer()->updateGears();
						}
					}
				}

				updateTargetUI();
				updateGearGridUI();
				updateSelectedGearDetail();
			}
			return;
		}
	}
}
