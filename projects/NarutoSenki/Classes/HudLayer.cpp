#include "Core/Hero.hpp"
#include "GameLayer.h"
#include "HudLayer.h"
#include "MyUtils/CCShake.h"
#include "GameMode/GameModeImpl.h"
#include "UI/HasSlainTemplate.h"
#include <algorithm>

MiniIcon::MiniIcon()
{
}

MiniIcon::~MiniIcon()
{
	CCNotificationCenter::sharedNotificationCenter()->removeObserver(this, "updateMap");
}

bool MiniIcon::init(const char *szImage, bool isNotification)
{
	RETURN_FALSE_IF(!Sprite::init());

	initWithSpriteFrameName(szImage);

	if (isNotification)
	{
		setAnchorPoint(Vec2(0.5f, 0));
		CCNotificationCenter::sharedNotificationCenter()->addObserver(this, callfuncO_selector(MiniIcon::updateMap), "updateMap", nullptr);
	}
	else
	{
		setAnchorPoint(Vec2(0.5f, 0.5f));
	}

	return true;
}

void MiniIcon::updateMap(Ref *sender)
{
	auto poster = (CharacterBase *)sender;

	if (getCharId() == poster->getCharId())
	{
		if (poster->getState() == State::DEAD || poster->_isVisable == false)
		{
			setVisible(false);
		}
		else
		{
			setVisible(true);
			updatePosition(poster->getPosition());
		}
	}
}

void MiniIcon::updateState()
{
	auto frame = getSpriteFrame("tower_icon3.png");
	setDisplayFrame(frame);
}

void MiniIcon::updatePosition(Vec2 location)
{
	int x = floor(location.x / 32);
	int y = floor(location.y / 32) * 5;

	setPosition(Vec2(x, y));
	getGameLayer()->reorderChild(this, 500);
}

MiniIcon *MiniIcon::create(const char *szImage, bool isNotification)
{
	MiniIcon *mi = new MiniIcon();
	if (mi && mi->init(szImage, isNotification))
	{
		mi->autorelease();
		return mi;
	}
	else
	{
		delete mi;
		return nullptr;
	}
}

HudLayer::HudLayer()
{
	status_bar = nullptr;
	status_hpbar = nullptr;
	status_hpMark = nullptr;
	status_expbar = nullptr;
	nAttackButton = nullptr;
	skill1Button = nullptr;
	skill2Button = nullptr;
	skill3Button = nullptr;
	gearMenuSprite = nullptr;
	reportSprite = nullptr;
	hpLabel = nullptr;
	expLabel = nullptr;
	coinLabel = nullptr;
	killLabel = nullptr;
	deadLabel = nullptr;
	KonoLabel = nullptr;
	AkaLabel = nullptr;
	gameClock = nullptr;
	pauseNenu = nullptr;
	texUI = nullptr;
	uiBatch = nullptr;
	miniLayer = nullptr;
	_joyStick = nullptr;

	reportSPCSprite = nullptr;

	_isAllButtonLocked = false;

	skill4Button = nullptr;
	skill5Button = nullptr;
	ougisLayer = nullptr;

	gear1Button = nullptr;
	gear2Button = nullptr;
	gear3Button = nullptr;
	gearMenu = nullptr;
	optionMenu = nullptr;
	optionMenuItem = nullptr;

	item1Button = nullptr;
	item2Button = nullptr;
	item3Button = nullptr;
	item4Button = nullptr;
	openingSprite = nullptr;

	bcdLabel1 = nullptr;
	bcdLabel2 = nullptr;
}

void HudLayer::onEnter()
{
	if (getGameLayer()->_isExiting)
	{
		return;
	}
	Layer::onEnter();
}

void HudLayer::onExit()
{
	Layer::onExit();
	if (getGameLayer()->_isExiting)
	{
		_reportListArray.clear();
		_towerIconArray.clear();
	}
}

bool HudLayer::init()
{
	RETURN_FALSE_IF(!Layer::init());

	addSprites("UI.plist");
	registerCustomHeroUISprites();
	static const char *kKillBannerFiles[] = {
		"defeat_bg.png", "destroy_bg.png", "defeat.png", "defeat2.png",
		"destroy.png", "rp_ring.png", "rp_mask.png",
		"DoubleKill.png", "TripleKill.png", "KillingSpree.png", "Dominating.png",
		"Rampage.png", "Unstoppable.png", "GodLike.png", "HolyShit.png", "MonsterKill.png",
	};
	for (const char *fn : kKillBannerFiles)
	{
		addSingleSprite(format("UI/KillBanner/{}", fn), format("killbanner_{}", fn));
	}
	texUI = TextureCache::sharedTextureCache()->addImage("UI.png");
	// TODO: Remove batch node when upgrading to cocos2d-x V4
	uiBatch = SpriteBatchNode::createWithTexture(texUI);
	addChild(uiBatch);

	return true;
}

void HudLayer::JoyStickRelease()
{
	getGameLayer()->JoyStickRelease();
}

void HudLayer::JoyStickUpdate(Vec2 direction)
{
	getGameLayer()->JoyStickUpdate(direction);
}

void HudLayer::initGearButton(const string &charName)
{
	SpriteFrame *frame = nullptr;
	const char *suffixes[] = {
		"_avatar.png", "_avator.png", "_avatar", "_avator",
		"_select_s.png", "_small.png", "_select.png"
	};
	for (auto suffix : suffixes)
	{
		frame = getSpriteFrame(charName + suffix);
		if (frame) break;
	}

	if (!frame)
	{
		CCLOGERROR("Not found %s avatar/avator sprite, using fallback", charName.c_str());
		frame = getSpriteFrame("Naruto_avatar.png");
	}

	if (!frame)
	{
		CCLOGERROR("No avatar sprite frame available");
		return;
	}

	auto avatarSprite = Sprite::createWithSpriteFrame(frame);
	gearMenuSprite = MenuItemSprite::create(avatarSprite, nullptr, nullptr, this, menu_selector(HudLayer::gearButtonClick));
	if (gearMenuSprite == nullptr)
	{
		CCLOGERROR("Failed to create gearMenuSprite for %s", charName.c_str());
		return;
	}

	if (gearMenu)
		gearMenu->removeFromParent();
	gearMenuSprite->setAnchorPoint(Vec2(0, 0));
	gearMenu = Menu::create(gearMenuSprite, nullptr);
	gearMenu->setPosition(Vec2(0, winSize.height - gearMenuSprite->getContentSize().height));
	gearMenu->setTouchPriority(10);
	addChild(gearMenu, 100);
}

void HudLayer::setGearAvatar(const string &frameName)
{
	if (!gearMenuSprite)
		return;
	auto frame = getSpriteFrame(frameName);
	if (frame)
		gearMenuSprite->setNormalImage(Sprite::createWithSpriteFrame(frame));
}

void HudLayer::setSkillIcon(int index, const string &frameName)
{
	ActionButton *btn = nullptr;
	if (index == 1) btn = skill1Button;
	else if (index == 2) btn = skill2Button;
	else if (index == 3) btn = skill3Button;
	else if (index == 4) btn = skill4Button;
	else if (index == 5) btn = skill5Button;
	if (!btn)
		return;
	auto frame = getSpriteFrame(frameName);
	if (!frame)
		return;
	if (uiBatch && btn->getParent() == uiBatch && frame->getTexture() != uiBatch->getTexture())
	{
		btn->retain();
		btn->removeFromParentAndCleanup(false);
		addChild(btn, 10);
		btn->release();
		btn->setDisplayFrame(frame);
	}
	else if (uiBatch && btn->getParent() == this && frame->getTexture() == uiBatch->getTexture())
	{
		btn->setDisplayFrame(frame);
		btn->retain();
		btn->removeFromParentAndCleanup(false);
		uiBatch->addChild(btn);
		btn->release();
	}
	else
	{
		btn->setDisplayFrame(frame);
	}
}

void HudLayer::playGameOpeningAnimation()
{
	Vector<SpriteFrame *> spriteFrames;
	int i = 1;
	while (i < kComCount)
	{
		auto frame = getSpriteFrame("gameStart_00{}.png", i);
		spriteFrames.pushBack(frame);
		i += 1;
	}

	auto tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 0.1f);
	auto tempAction = Animate::create(tempAnimation);

	openingSprite = Sprite::createWithSpriteFrameName("gameStart_001.png");
	openingSprite->setPosition(Vec2(winSize.width / 2 + 32, winSize.height / 2));
	addChild(openingSprite, 5000);
	openingSprite->runAction(tempAction);
}

void HudLayer::initHeroInterface()
{
	auto winWidth = winSize.width;
	auto winHeight = winSize.height;
	float mScaleX = 1.0f;
	float mScaleY = 1.0f;

#if DEBUG || CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID || CC_TARGET_PLATFORM == CC_PLATFORM_IOS
	mScaleX = winWidth / 570;
	mScaleY = winHeight / 320;
	// init the joyStick
	_joyStick = JoyStick::create();
	// set relative position in large screen and small screen
	_joyStick->setPosition(Vec2(mScaleX * 28, mScaleY * 16));
	_joyStick->setDelegate(this);
	uiBatch->addChild(_joyStick);
#endif

	// produce status bar
	status_bar = Sprite::createWithSpriteFrameName("status_bar_bg.png");
	status_bar->setAnchorPoint(Vec2(0, 0));
	status_bar->setPosition(Vec2(0, winHeight - status_bar->getContentSize().height));
	uiBatch->addChild(status_bar);

	status_hpbar = Sprite::createWithSpriteFrameName("status_hpbar.png");
	status_hpbar->setPosition(Vec2(53, winHeight - 54));
	addChild(status_hpbar, 40);

	status_hpMark = Sprite::createWithSpriteFrameName("status_hpMark.png");
	status_hpMark->setAnchorPoint(Vec2(0, 0));
	status_hpMark->setPosition(Vec2(54, winHeight - 105));
	addChild(status_hpMark, 45);

	Sprite *tmpSprite = Sprite::createWithSpriteFrameName("status_ckrbar.png");
	status_expbar = ProgressTimer::create(tmpSprite);
	status_expbar->setType(kCCProgressTimerTypeRadial);
	status_expbar->setPercentage(0);
	status_expbar->setReverseDirection(true);
	status_expbar->setPosition(Vec2(54, winHeight - 54));
	addChild(status_expbar, 50);
	MenuItem *menu_button = MenuItemSprite::create(Sprite::createWithSpriteFrameName("minimap_bg.png"), nullptr, nullptr, this, menu_selector(HudLayer::pauseButtonClick));
	menu_button->setAnchorPoint(Vec2(1, 1));
	pauseNenu = Menu::create(menu_button, nullptr);
	pauseNenu->setPosition(Vec2(winWidth, winHeight));
	addChild(pauseNenu);

	Sprite *killIcon = Sprite::createWithSpriteFrameName("kill_icon.png");
	killIcon->setAnchorPoint(Vec2(0, 1));
	killIcon->setPosition(Vec2(winWidth - 114, winHeight - 46));
	addChild(killIcon, 5000);

	killLabel = CCLabelBMFont::create("0", Fonts::Default);
	killLabel->setScale(0.26f);
	killLabel->setAnchorPoint(Vec2(0, 1));
	killLabel->setPosition(Vec2(killIcon->getPositionX() + killIcon->getContentSize().width / 2 + 5, winHeight - 56));
	addChild(killLabel, 5001);

	Sprite *deadIcon = Sprite::createWithSpriteFrameName("dead_icon.png");
	deadIcon->setAnchorPoint(Vec2(0, 1));
	deadIcon->setPosition(Vec2(winWidth - 114 + 26, winHeight - 47));
	addChild(deadIcon, 5000);

	deadLabel = CCLabelBMFont::create("0", Fonts::Default);
	deadLabel->setScale(0.26f);
	deadLabel->setAnchorPoint(Vec2(0, 1));
	deadLabel->setPosition(Vec2(deadIcon->getPositionX() + deadIcon->getContentSize().width / 2 + 5, winHeight - 56));
	addChild(deadLabel, 5001);

	KonoLabel = CCLabelBMFont::create("0", Fonts::Blue);
	KonoLabel->setScale(0.35f);

	AkaLabel = CCLabelBMFont::create("0", Fonts::Red);
	AkaLabel->setScale(0.35f);

	if (getGameLayer()->playerGroup == Group::Konoha)
	{
		KonoLabel->setAnchorPoint(Vec2(1, 1));
		AkaLabel->setAnchorPoint(Vec2(0, 1));
		KonoLabel->setPosition(Vec2(winWidth - 42, winHeight - 46));
		AkaLabel->setPosition(Vec2(winWidth - 32, winHeight - 46));
	}
	else
	{
		AkaLabel->setAnchorPoint(Vec2(1, 1));
		KonoLabel->setAnchorPoint(Vec2(0, 1));
		AkaLabel->setPosition(Vec2(winWidth - 42, winHeight - 46));
		KonoLabel->setPosition(Vec2(winWidth - 32, winHeight - 46));
	}

	addChild(KonoLabel, 5000);
	addChild(AkaLabel, 5000);
	auto hengLabel = CCLabelBMFont::create(":", Fonts::Default);
	hengLabel->setScale(0.5f);
	hengLabel->setAnchorPoint(Vec2(0.5f, 1));
	hengLabel->setPosition(Vec2(winWidth - 37, KonoLabel->getPositionY() + 2));
	addChild(hengLabel, 5000);

	auto currentPlayer = getGameLayer()->currentPlayer;
	auto currCharName = currentPlayer->getName();
	initGearButton(currCharName);

	extern GameMode s_GameMode;
	if (s_GameMode == GameMode::Training)
	{
		initPracticeOptionButton();
	}
	else
	{
		initAutoModeButton();
	}

	hpLabel = CCLabelBMFont::create(currentPlayer->getHP_Value().asString().c_str(), Fonts::Default);
	hpLabel->setScale(0.35f);
	hpLabel->setPosition(Vec2(0, winHeight - 54));
	hpLabel->setAnchorPoint(Vec2(0, 0));

	addChild(hpLabel, 5000);

	int exp = (currentPlayer->getEXP() - (currentPlayer->getLV() - 1) * 500) * 100 / 500;
	if (exp > 100)
		exp = 100;
	if (exp < 0)
		exp = 0;
	expLabel = CCLabelBMFont::create(format("{}%", exp).c_str(), Fonts::Default);
	expLabel->setScale(0.35f);
	expLabel->setPosition(Vec2(94, winHeight - 54));
	expLabel->setAnchorPoint(Vec2(0.5f, 0));

	addChild(expLabel, 5000);

	gameClock = CCLabelBMFont::create("00:00", Fonts::Default);
	gameClock->setAnchorPoint(Vec2(0.5f, 0));
	gameClock->setScale(0.4f);
	gameClock->setPosition(Vec2(mScaleX * 25, 0));
	addChild(gameClock, 5000);

	coinLabel = CCLabelBMFont::create(currentPlayer->getCoin_Value().asString().c_str(), Fonts::Arial);
	coinLabel->setAnchorPoint(Vec2(0, 0));
	coinLabel->setPosition(Vec2(121, winHeight - 61));

	addChild(coinLabel, 5000);

	// init NATTACK Button
	nAttackButton = ActionButton::create("n_attack.png");
	nAttackButton->setDelegate(this);
	nAttackButton->setABType(NAttack);
	addActionButton(nAttackButton);

	// init SKIll Button

	skill1Button = ActionButton::create(currCharName + "_skill1.png");
	skill1Button->setDelegate(this);
	skill1Button->setABType(SKILL1);
	addActionButton(skill1Button);

	skill2Button = ActionButton::create(currCharName + "_skill2.png");
	skill2Button->setDelegate(this);
	skill2Button->setABType(SKILL2);
	addActionButton(skill2Button);

	skill3Button = ActionButton::create(currCharName + "_skill3.png");
	skill3Button->setDelegate(this);
	skill3Button->setABType(SKILL3);
	addActionButton(skill3Button);

	skill4Button = ActionButton::create(currCharName + "_skill4.png");
	skill4Button->setDelegate(this);
	skill4Button->setABType(OUGIS1);
	addActionButton(skill4Button);

	skill5Button = ActionButton::create(currCharName + "_skill5.png");
	skill5Button->setDelegate(this);
	skill5Button->setABType(OUGIS2);
	addActionButton(skill5Button);

	// init Item
	item1Button = ActionButton::create("item1.png");
	if (getGameLayer()->_isHardCoreGame)
	{
		item1Button->setCD(5000);
	}
	else
	{
		item1Button->setCD(3000);
	}

	item1Button->setDelegate(this);
	item1Button->setABType(Item1);
	item1Button->_cost = "50";
	addActionButton(item1Button);

	// init Item
	item2Button = ActionButton::create("item2.png");
	item2Button->setCD(15000);
	item2Button->setDelegate(this);
	item2Button->setABType(GearItem);
	item2Button->_gearType = GearType::None;
	item2Button->_isLock = true;
	addActionButton(item2Button);
	item2Button->setVisible(false);

	item3Button = ActionButton::create("item3.png");
	item3Button->setCD(15000);
	item3Button->setDelegate(this);
	item3Button->setABType(GearItem);
	item3Button->_gearType = GearType::None;
	item3Button->_isLock = true;
	addActionButton(item3Button);
	item3Button->setVisible(false);

	item4Button = ActionButton::create("item4.png");
	item4Button->setCD(15000);
	item4Button->setDelegate(this);
	item4Button->setABType(GearItem);
	item4Button->_gearType = GearType::None;
	item4Button->_isLock = true;
	addActionButton(item4Button);
	item4Button->setVisible(false);

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID) || (CC_TARGET_PLATFORM == CC_PLATFORM_IOS)
	nAttackButton->setPosition(Vec2(winWidth - 60, 8));
	skill1Button->setPosition(Vec2(winWidth - skill1Button->getContentSize().width - 64, 2));
	skill2Button->setPosition(Vec2(winWidth - 95, 50));
	skill3Button->setPosition(Vec2(winWidth - 44, 8 + nAttackButton->getContentSize().height + 8));
	skill4Button->setPosition(Vec2(skill1Button->getPositionX() - skill4Button->getContentSize().width - 8, 2));
	skill5Button->setPosition(Vec2(skill4Button->getPositionX() - skill5Button->getContentSize().width - 8, 2));

	item1Button->setPosition(Vec2(8, skill3Button->getPositionY() + skill3Button->getContentSize().height));
	item2Button->setPosition(Vec2(winWidth - 44, skill3Button->getPositionY() + skill3Button->getContentSize().height + 8));
	if (skill5Button)
		item3Button->setPosition(Vec2(skill5Button->getPositionX() - skill5Button->getContentSize().width - 8, 2));
	else if (skill4Button)
		item3Button->setPosition(Vec2(skill4Button->getPositionX() - skill4Button->getContentSize().width - 8, 2));
	else
		item3Button->setPosition(Vec2(skill1Button->getPositionX() - skill1Button->getContentSize().width - 8, 2));
	item4Button->setPosition(Vec2(skill2Button->getPositionX() - skill2Button->getContentSize().width - 8, skill2Button->getPositionY()));
#else
	float width = skill1Button->getContentSize().width;

	nAttackButton->setPosition(Vec2(winWidth + 100, -100));

	skill1Button->setPosition(Vec2(winWidth / 2 - (width + 8) * 2, 2));
	skill1Button->setScale(DESKTOP_UI_SCALE);
	skill2Button->setPosition(Vec2(winWidth / 2 - width - 8, 2));
	skill2Button->setScale(DESKTOP_UI_SCALE);
	skill3Button->setPosition(Vec2(winWidth / 2, 2));
	skill3Button->setScale(DESKTOP_UI_SCALE);
	skill4Button->setPosition(Vec2(winWidth / 2 + width + 8, 2));
	skill4Button->setScale(DESKTOP_UI_SCALE);
	skill5Button->setPosition(Vec2(winWidth / 2 + (width + 8) * 2, 2));
	skill5Button->setScale(DESKTOP_UI_SCALE);

	item1Button->setScale(DESKTOP_UI_SCALE);
	item2Button->setScale(DESKTOP_UI_SCALE);
	item3Button->setScale(DESKTOP_UI_SCALE);
	item4Button->setScale(DESKTOP_UI_SCALE);

	// Ramen	Item
	item1Button->setPosition(Vec2(8, 8 + nAttackButton->getContentSize().height + skill1Button->getContentSize().height));
	// First 	Item (Speed Up & Stealth)
	item3Button->setPosition(Vec2(winWidth - skill1Button->getContentSize().width - 64, 2));
	// Second 	Item (変わり身の術)
	item4Button->setPosition(Vec2(winWidth - 95, 50));
	// Third 	Item (Trap)
	item2Button->setPosition(Vec2(winWidth - 44, 8 + nAttackButton->getContentSize().height + 8));
#endif

	// Set mask
	skill1Button->setMarkSprite("skill_freeze.png");
	skill2Button->setMarkSprite("skill_freeze.png");
	skill3Button->setMarkSprite("skill_freeze.png");
	extern GameMode s_GameMode;
	if (s_GameMode == GameMode::Training)
	{
		skill4Button->_isMarkVisable = false;
		skill5Button->_isMarkVisable = false;
		skill4Button->setProgressMark();
		skill5Button->setProgressMark();
	}
	else
	{
		skill4Button->setOugisMark();
		skill5Button->setOugisMark();
	}

	item1Button->setMarkSprite("skill_freeze.png");
	item2Button->setMarkSprite("skill_freeze.png");
	item3Button->setMarkSprite("skill_freeze.png");
	item4Button->setMarkSprite("skill_freeze.png");

	// init gear
	updateGears();
	miniLayer = Layer::create();
	miniLayer->setAnchorPoint(Vec2(0, 0));
	miniLayer->setPosition(Vec2(winWidth - 112, winHeight - 38));

	for (auto tower : getGameLayer()->_TowerArray)
	{
		const char *path = "";
		MiniIcon *mi;
		if (tower->getGroup() == currentPlayer->getGroup())
			path = "tower_icon1.png";
		else
			path = "tower_icon2.png";
		mi = MiniIcon::create(path, false);
		mi->_delegate = miniLayer;
		miniLayer->addChild(mi);
		mi->updatePosition(tower->getSpawnPoint());
		mi->setCharId(tower->getCharId());

		_towerIconArray.push_back(mi);
	}

	for (auto player : getGameLayer()->_CharacterArray)
	{
		if (player->isPlayerOrCom())
		{
			MiniIcon *mi;
			const char *path = "";
			if (player->isPlayer())
			{
				path = "player_icon.png";
			}
			else if (player->isCom())
			{
				if (player->isGuardian())
				{
					path = "guardian_icon.png";
				}
				else
				{
					if (player->getGroup() == currentPlayer->getGroup())
					{
						path = "com_icon.png";
					}
					else
					{
						path = "enemy_icon.png";
					}
				}
			}

			mi = MiniIcon::create(path, true);
			mi->_delegate = miniLayer;
			miniLayer->addChild(mi);
			mi->updatePosition(player->getSpawnPoint());
			mi->setCharId(player->getCharId());
		}
	}

	addChild(miniLayer, 500);
	// Call after all addChild functions
	// thats can make ActionButton::setLock -> setMask work
	updateSpecialSkillButtons();

	_isInitPlayerHud = true;

	applyCustomHudLayout();
	refreshBuffIndicators();
	schedule(schedule_selector(HudLayer::updateBuffTimers), 0.0f);
}

void HudLayer::addMapIcon()
{
	for (auto player : getGameLayer()->_CharacterArray)
	{
		if (player->isGuardian())
		{
			MiniIcon *mi;
			const char *path = "guardian_icon.png";
			mi = MiniIcon::create(path, true);
			mi->_delegate = miniLayer;
			miniLayer->addChild(mi);
			mi->updatePosition(player->getSpawnPoint());
			mi->setCharId(player->getCharId());
		}
	}
}

void HudLayer::updateGears()
{
	if (!gear1Button && !gear2Button && !gear3Button)
	{
		gear1Button = ActionButton::create("gearbg.png");
		gear1Button->setPosition(Vec2(0, winSize.height - 92));
		gear1Button->setDelegate(this);
		gear1Button->setCD(15000);
		gear1Button->setABType(GearBtn);

		gear1Button->setMarkSprite("gear_freeze.png");
		gear1Button->_gearType = GearType::None;
		addChild(gear1Button, 200);

		gear2Button = ActionButton::create("gearbg.png");
		gear2Button->setPosition(Vec2(35, winSize.height - 112));
		gear2Button->setDelegate(this);
		gear2Button->setCD(15000);
		gear2Button->_gearType = GearType::None;
		gear2Button->setABType(GearBtn);
		gear2Button->setMarkSprite("gear_freeze.png");

		addChild(gear2Button, 200);

		gear3Button = ActionButton::create("gearbg.png");
		gear3Button->setPosition(Vec2(70, winSize.height - 92));
		gear3Button->setCD(15000);
		gear3Button->setDelegate(this);
		gear3Button->_gearType = GearType::None;

		gear3Button->setABType(GearBtn);
		gear3Button->setMarkSprite("gear_freeze.png");
		addChild(gear3Button, 200);
	}

	auto player = getGameLayer()->currentPlayer;
	if (!player)
		return;

	ActionButton *gearButtons[] = { gear1Button, gear2Button, gear3Button };
	for (auto button : gearButtons)
		button->clearGearType();

	const auto &gears = player->getGearArray();
	for (int i = 0; i < 3 && i < static_cast<int>(gears.size()); ++i)
		gearButtons[i]->setGearType(gears[i]);

	ActionButton *specialItems[] = { getItem2Button(), getItem3Button(), getItem4Button() };
	GearType specialGears[] = { GearType::Gear06, GearType::Gear00, GearType::Gear03 };
	for (int i = 0; i < 3; ++i)
	{
		auto button = specialItems[i];
		bool owned = std::find(gears.begin(), gears.end(), specialGears[i]) != gears.end();
		button->_gearType = owned ? specialGears[i] : GearType::None;
		button->_isLock = !owned;
		button->setVisible(owned);
	}
}

void HudLayer::setHPLose(float percent)
{
	if (!status_hpbar)
		return;

	RotateTo *ra = RotateTo::create(0.2f, -((1 - percent) * 180), -((1 - percent) * 180));
	status_hpbar->runAction(ra);

	if (getGameLayer() && getGameLayer()->currentPlayer && hpLabel)
	{
		uint32_t hp = getGameLayer()->currentPlayer->getHP();
		hpLabel->setString(to_cstr(hp));
	}
}

void HudLayer::setCKRLose(bool isCRK2)
{
	ActionButton *btn = isCRK2 ? skill5Button : skill4Button;
	if (!btn)
		return;

	if (btn->lockLabel1)
	{
		if (btn->ougismarkSprite)
			btn->ougismarkSprite->setVisible(false);
		btn->_isMarkVisable = false;
		auto su = ScaleBy::create(0.2f, 1.1f);
		auto call = CallFunc::create(std::bind(&ActionButton::setProgressMark, btn));
		auto seq = newSequence(su, su->reverse(), call);
		btn->runAction(seq);
		return;
	}

	if (btn->ougismarkSprite)
		btn->ougismarkSprite->setVisible(false);
	btn->_isMarkVisable = false;

	if (!btn->clipper)
		btn->setProgressMark();
	btn->updateProgressMark();
}

void HudLayer::setEXPLose()
{
	int exp = getGameLayer()->currentPlayer->getEXP();
	int lvExp = (getGameLayer()->currentPlayer->getLV() - 1) * 500;
	float Percent = (exp - lvExp) / 500.0f * 100;
	if (Percent > 100)
		Percent = 100;

	// RotateTo* ra=RotateTo::create(0.2f,((1-Percent/100)*90),((1-Percent/100)*90));
	// status_expbar->runAction(ra);
	status_expbar->setPercentage((1 + Percent / 100) * 50);

	if (exp >= 2500)
	{
		status_expbar->setPercentage(100);
		expLabel->setString("Max");
	}
	else
	{
		expLabel->setString(format("{}%", (int)Percent).c_str());
	}
}

void HudLayer::setTowerState(int charId)
{
	for (auto mi : _towerIconArray)
	{
		if (mi->getCharId() == charId)
		{
			mi->updateState();
		}
	}
}

void HudLayer::setCoin(const char *value)
{
	auto cl = coinLabel->getString();
	int tempCoin = to_int(cl) + to_int(value);
	coinLabel->setString(to_cstr(tempCoin));
}

bool HudLayer::offCoin(const char *value)
{
	auto cl = coinLabel->getString();
	int tempCoin = to_int(cl);
	if (tempCoin - to_int(value) >= 0)
	{
		tempCoin -= to_int(value);
		coinLabel->setString(to_cstr(tempCoin));
		getGameLayer()->currentPlayer->minusCoin(to_uint(value));
		return true;
	}
	else
	{
		return false;
	}
}

void HudLayer::setReport(const string &slayer, const string &dead, uint32_t killNum)
{
	bool isDisplay = _reportListArray.empty();

	if (isDisplay)
	{
		if (reportSprite)
		{
			reportSprite->stopAllActions();
			reportSprite->removeFromParent();
			reportSprite = nullptr;
		}
		auto banner = static_cast<HasSlainTemplate *>(createReport(slayer, dead));
		reportSprite = banner;
		if (banner)
		{
			addChild(banner, 500);
			banner->playNotification(std::bind(&HudLayer::setReportCache, this));
		}
		else
		{
			// The queue only advances from the banner's end callback: without a banner, advance it
			// on the next frame so later kill reports are not blocked forever.
			runAction(CallFunc::create(std::bind(&HudLayer::setReportCache, this)));
		}
	}

	_reportListArray.push_back({
		.slayer = slayer,
		// .char1Id = charId,
		.dead = dead,
		.num = 1,
		.kills = killNum,
		.isDisplay = isDisplay,
	});
}

void HudLayer::setReportCache()
{
	if (reportSprite)
	{
		reportSprite->stopAllActions();
		reportSprite->removeFromParent();
		reportSprite = nullptr;
	}

	for (auto &data : _reportListArray)
	{
		if (data.isDisplay) // TODO: Improve performance
			continue;

		auto banner = static_cast<HasSlainTemplate *>(createReport(data.slayer, data.dead));
		reportSprite = banner;
		if (banner)
		{
			addChild(banner, 500);
			banner->playNotification(std::bind(&HudLayer::setReportCache, this));
		}
		else
		{
			runAction(CallFunc::create(std::bind(&HudLayer::setReportCache, this)));
		}

		if (data.dead != kRoleTower)
		{
			int num2 = 0;
			for (auto &data2 : _reportListArray)
			{
				if (data2.slayer == data.slayer &&
					data2.dead != kRoleTower &&
					// data2.charId == data.charId &&
					data2.isDisplay)
				{
					num2 += 1;
				}
			}

			if (num2 == 1)
			{
				if (reportSPCSprite)
				{
					reportSPCSprite->stopAllActions();
					reportSPCSprite->removeFromParent();
				}
				reportSPCSprite = createSPCReport(data.kills, num2);
				reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 118));
				addChild(reportSPCSprite, 500);
				auto fn = FadeIn::create(0.8f);
				auto mv = MoveBy::create(0.8f, Vec2(0, 10));
				auto sp = Spawn::createWithTwoActions(fn, mv);
				auto delay2 = DelayTime::create(1.6f);
				auto call2 = CallFunc::create(std::bind(&HudLayer::clearSPCReport, this));
				auto seq2 = newSequence(sp, delay2, call2);
				reportSPCSprite->runAction(seq2);
			}
			else if (num2 >= 2)
			{
				if (reportSPCSprite)
				{
					reportSPCSprite->stopAllActions();
					reportSPCSprite->removeFromParent();
				}
				reportSPCSprite = createSPCReport(data.kills, num2);
				reportSPCSprite->setScale(2.0);
				reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 112));
				addChild(reportSPCSprite, 500);
				auto st = ScaleTo::create(0.8f, 1.0f, 1.0f);
				auto call2 = CallFunc::create(std::bind(&HudLayer::stopSPCReport, this));
				auto seq2 = newSequence(st, call2);
				reportSPCSprite->runAction(seq2);

				auto sk = RepeatForever::create(CCShake::create(0.2f, 4));
				reportSPCSprite->runAction(sk);

				schedule(schedule_selector(HudLayer::updateSPCReprot), 0.2f);
			}
		}

		data.isDisplay = true;
		return;
	}

	_reportListArray.clear();
}

void HudLayer::setBuffDisplay(const char *buffName, float buffStayTime)
{
	refreshBuffIndicators();
}

void HudLayer::refreshBuffIndicators()
{
	_buffSlots.clear();

	auto gameLayer = getGameLayer();
	auto player = gameLayer ? gameLayer->currentPlayer : nullptr;
	if (!player)
	{
		if (_buffContainer)
			_buffContainer->removeAllChildren();
		return;
	}

	if (!_buffContainer)
	{
		_buffContainer = Node::create();
		_buffContainer->setAnchorPoint(Vec2(0.0f, 1.0f));
		_buffContainer->setPosition(Vec2(6.0f, winSize.height - 118.0f));
		addChild(_buffContainer, 450);
	}

	_buffContainer->removeAllChildren();
	const auto &buffs = player->getActiveBuffs();
	if (buffs.empty())
		return;

	constexpr float kSlotSize = 26.0f;
	constexpr float kSpacingX = 29.0f;
	constexpr float kSpacingY = 29.0f;
	constexpr int kColsPerRow = 6;

	for (size_t i = 0; i < buffs.size(); ++i)
	{
		const auto &buff = buffs[i];
		const int col = static_cast<int>(i % kColsPerRow);
		const int row = static_cast<int>(i / kColsPerRow);

		auto slotNode = Node::create();
		slotNode->setContentSize(CCSize(kSlotSize, kSlotSize));
		slotNode->setAnchorPoint(Vec2(0.0f, 1.0f));
		slotNode->setPosition(Vec2(col * kSpacingX, -row * kSpacingY));

		SpriteFrame *iconFrame = !buff.iconFrame.empty() ? getSpriteFrame(buff.iconFrame) : nullptr;
		if (!iconFrame)
			iconFrame = getSpriteFrame(player->getName() + "_skill1.png");
		if (!iconFrame)
			iconFrame = getSpriteFrame(player->getName() + "_avatar.png");

		auto stencil = Sprite::createWithSpriteFrameName("skill_freeze.png");
		const CCSize stencilSize = stencil->getContentSize();
		const float circleScale = (stencilSize.width > 0.0f) ? (kSlotSize / stencilSize.width) : 1.0f;
		stencil->setAnchorPoint(Vec2(0.5f, 0.5f));
		stencil->setPosition(Vec2(kSlotSize * 0.5f, kSlotSize * 0.5f));
		stencil->setScale(circleScale);

		auto clipper = ClippingNode::create(stencil);
		clipper->setAlphaThreshold(0.05f);
		clipper->setPosition(Vec2(0.0f, 0.0f));

		auto darkBg = Sprite::createWithSpriteFrameName("skill_freeze.png");
		darkBg->setAnchorPoint(Vec2(0.5f, 0.5f));
		darkBg->setPosition(Vec2(kSlotSize * 0.5f, kSlotSize * 0.5f));
		darkBg->setScale(circleScale);
		darkBg->setColor(ccc3(20, 24, 32));
		darkBg->setOpacity(200);
		clipper->addChild(darkBg, 0);

		if (iconFrame)
		{
			auto iconSprite = Sprite::createWithSpriteFrame(iconFrame);
			const CCSize sz = iconSprite->getContentSize();
			if (sz.width > 0.0f && sz.height > 0.0f)
				iconSprite->setScale(MIN(kSlotSize / sz.width, kSlotSize / sz.height));
			iconSprite->setPosition(Vec2(kSlotSize * 0.5f, kSlotSize * 0.5f));
			clipper->addChild(iconSprite, 1);
		}
		slotNode->addChild(clipper, 1);

		BuffSlotUI slotUI;
		if (buff.timed && buff.duration > 0.0f)
		{
			auto freezeSprite = Sprite::createWithSpriteFrameName("skill_freeze.png");
			auto progress = ProgressTimer::create(freezeSprite);
			progress->setType(kCCProgressTimerTypeRadial);
			progress->setReverseDirection(true);
			progress->setAnchorPoint(Vec2(0.5f, 0.5f));
			progress->setPosition(Vec2(kSlotSize * 0.5f, kSlotSize * 0.5f));
			progress->setScale(circleScale);
			progress->setPercentage(clampf((buff.remaining / buff.duration) * 100.0f, 0.0f, 100.0f));
			slotNode->addChild(progress, 2);

			const int sec = static_cast<int>(ceilf(MAX(0.1f, buff.remaining)));
			auto label = CCLabelBMFont::create(to_cstr(sec), Fonts::Default);
			label->setAnchorPoint(Vec2(0.5f, 0.5f));
			label->setScale(0.26f);
			label->setPosition(Vec2(kSlotSize * 0.5f, kSlotSize * 0.5f));
			slotNode->addChild(label, 3);

			slotUI.progress = progress;
			slotUI.label = label;
			slotUI.lastSec = sec;
		}
		_buffSlots.push_back(slotUI);
		_buffContainer->addChild(slotNode);
	}
}

void HudLayer::updateBuffTimers(float dt)
{
	if (_buffSlots.empty())
		return;

	auto gameLayer = getGameLayer();
	auto player = gameLayer ? gameLayer->currentPlayer : nullptr;
	if (!player)
		return;

	const auto &buffs = player->getActiveBuffs();
	if (buffs.size() != _buffSlots.size())
	{
		refreshBuffIndicators();
		return;
	}

	for (size_t i = 0; i < buffs.size(); ++i)
	{
		const auto &buff = buffs[i];
		auto &slot = _buffSlots[i];
		if (!buff.timed || buff.duration <= 0.0f)
			continue;

		if (slot.progress)
			slot.progress->setPercentage(clampf((buff.remaining / buff.duration) * 100.0f, 0.0f, 100.0f));

		if (slot.label)
		{
			const int sec = static_cast<int>(ceilf(MAX(0.1f, buff.remaining)));
			if (sec != slot.lastSec)
			{
				slot.lastSec = sec;
				slot.label->setString(to_cstr(sec));
			}
		}
	}
}

void HudLayer::updateBuffDisplay(float dt)
{
	if (bcdLabel1)
	{
		int bcdValue1 = to_int(bcdLabel1->getString());
		if (bcdValue1 > 0)
		{
			bcdLabel1->setString(to_cstr(bcdValue1 - 1));
		}
		else
		{
			bcdLabel1->removeFromParent();
			bcdLabel1 = nullptr;
			_buffCount--;
		}
	}
}

void HudLayer::updateBuffDisplay2(float dt)
{
	if (bcdLabel2)
	{
		int bcdValue2 = to_int(bcdLabel2->getString());
		if (bcdValue2 > 0)
		{
			bcdLabel2->setString(to_cstr(bcdValue2 - 1));
		}
		else
		{
			bcdLabel2->removeFromParent();
			bcdLabel2 = nullptr;
			_buffCount--;
		}
	}
}

void HudLayer::clearBuffDisplay(Sprite *bs)
{
	if (bs->getTag() == 0)
	{
		auto call = CallFunc::create(std::bind(&HudLayer::clearBuffDisplay, this, bs));
		auto delay = DelayTime::create(4.0f);
		bs->setTag(1);
		auto fade = FadeOut::create(0.5f);
		auto fadeseq = RepeatForever::create(newSequence(fade, fade->reverse()));
		auto seq = newSequence(delay, call);
		bs->runAction(seq);
		bs->runAction(fadeseq);
	}
	else
	{
		bs->removeFromParent();
	}
}

void HudLayer::clearSPCReport()
{
	if (reportSPCSprite)
	{
		reportSPCSprite->stopAllActions();
		reportSPCSprite->removeFromParent();
		reportSPCSprite = nullptr;
	}
}

void HudLayer::stopSPCReport()
{
	if (reportSPCSprite)
	{
		reportSPCSprite->stopAllActions();
		unschedule(schedule_selector(HudLayer::updateSPCReprot));
		reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 112));
		reportSPCSprite->setScale(1.0f);
		auto delay = DelayTime::create(1.6f);
		auto call = CallFunc::create(std::bind(&HudLayer::clearSPCReport, this));
		reportSPCSprite->runAction(newSequence(delay, call));
	}
}

void HudLayer::updateSPCReprot(float dt)
{
	if (reportSPCSprite)
	{
		reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 112));
	}
}

static Sprite *createStreakBannerSprite(const char *nswosFrame, const char *legacyFrame)
{
	SpriteFrame *frame = getSpriteFrame(nswosFrame);
	if (!frame)
		frame = getSpriteFrame(legacyFrame);
	return frame ? Sprite::createWithSpriteFrame(frame) : Sprite::create();
}

Sprite *HudLayer::createSPCReport(uint32_t killNum, int num)
{
	const bool isVoice = UserDefault::sharedUserDefault()->getBoolForKey("isVoice");

	struct StreakTier
	{
		const char *nswosFrame;
		const char *legacyFrame;
		const char *audio;
	};

	const StreakTier *tier = nullptr;
	if (num == 1)
	{
		static const StreakTier kDoubleTiers[] = {
			{"killbanner_DoubleKill.png", "DoubleKill_rpf.png", "Audio/Menu/kill2_1.ogg"},
			{"killbanner_KillingSpree.png", "KillingSpree_rpf.png", "Audio/Menu/kill2_2.ogg"},
			{"killbanner_Unstoppable.png", "Unstoppable_rpf.png", "Audio/Menu/kill2_3.ogg"},
			{"killbanner_GodLike.png", "GodLike_rpf.png", "Audio/Menu/kill2_4.ogg"},
		};
		const int idx = (killNum < 10) ? 0 : (killNum < 20) ? 1 : (killNum < 30) ? 2 : 3;
		tier = &kDoubleTiers[idx];
	}
	else if (num == 2)
	{
		static const StreakTier kTripleTiers[] = {
			{"killbanner_TripleKill.png", "TripleKill_rpf.png", "Audio/Menu/kill3_1.ogg"},
			{"killbanner_Dominating.png", "Dominating_rpf.png", "Audio/Menu/kill3_2.ogg"},
			{"killbanner_Rampage.png", "Rampage_rpf.png", "Audio/Menu/kill3_3.ogg"},
			{"killbanner_HolyShit.png", "HolyShit_rpf.png", "Audio/Menu/kill3_4.ogg"},
		};
		const int idx = (killNum < 10) ? 0 : (killNum < 20) ? 1 : (killNum < 30) ? 2 : 3;
		tier = &kTripleTiers[idx];
	}
	else
	{
		static const StreakTier kMonsterTier = {
			"killbanner_MonsterKill.png", "MonsterKill_rpf.png", "Audio/Menu/kill4.ogg"
		};
		tier = &kMonsterTier;
	}

	reportSPCSprite = createStreakBannerSprite(tier->nswosFrame, tier->legacyFrame);
	if (isVoice && tier->audio)
		SimpleAudioEngine::sharedEngine()->playEffect(tier->audio);

	return reportSPCSprite;
}

Node *HudLayer::createReport(const string &slayer, const string &dead)
{
	HasSlainTemplate::EventData event;
	event.killerId = slayer;
	event.targetId = dead;
	event.isTowerDestroy = (dead == kRoleTower);
	return HasSlainTemplate::create(event);
}

void HudLayer::attackButtonClick(ABType type)
{
	getGameLayer()->attackButtonClick(type);
}

void HudLayer::gearButtonClick(GearType type)
{
	getGameLayer()->gearButtonClick(type);
}

void HudLayer::attackButtonRelease()
{
	getGameLayer()->attackButtonRelease();
}

void HudLayer::pauseButtonClick(Ref *sender)
{
	getGameLayer()->onPause();
}

void HudLayer::gearButtonClick(Ref *sender)
{
	if (!_isAllButtonLocked)
	{
		getGameLayer()->onGear();
	}
}

bool HudLayer::getSkillFinish()
{
	return getGameLayer()->getSkillFinish();
}

bool HudLayer::getOugisEnable(bool isCKR2)
{
	extern GameMode s_GameMode;
	if (s_GameMode == GameMode::Training)
		return true;

	if (!isCKR2)
	{
		uint32_t ckr = getGameLayer()->currentPlayer->getCKR();
		return ckr >= 15000;
	}
	else
	{
		uint32_t ckr2 = getGameLayer()->currentPlayer->getCKR2();
		return ckr2 >= 25000;
	}
}

void HudLayer::costCKR(uint32_t value, bool isCKR2)
{
	extern GameMode s_GameMode;
	if (s_GameMode == GameMode::Training)
		return;

	if (!isCKR2)
	{
		uint32_t ckr = getGameLayer()->currentPlayer->getCKR();
		ckr = ckr >= value ? ckr - value : 0;

		getGameLayer()->currentPlayer->setCKR(ckr);
		setCKRLose(false);
	}
	else
	{
		uint32_t ckr2 = getGameLayer()->currentPlayer->getCKR2();
		ckr2 = ckr2 >= value ? ckr2 - value : 0;

		getGameLayer()->currentPlayer->setCKR2(ckr2);
		setCKRLose(true);
	}
}

void HudLayer::setOugis(const string &name, Group group)
{
	if (!ougisLayer)
	{
		Ref *pObject;
		CCArray *childArray = getChildren();
		CCARRAY_FOREACH(childArray, pObject)
		{
			Node *object = (Node *)pObject;
			object->pauseSchedulerAndActions();
		}

		ougisLayer = Layer::create();
		int startPosY = 0;
		int startPosX = 0;
		int endPosX = 0;
		Sprite *CutBg;
		const char *cutPath1;
		const char *cutPath2;
		if (getGameLayer()->playerGroup == Group::Konoha)
		{
			cutPath1 = "CutBg.png";
			cutPath2 = "CutBg2.png";
		}
		else
		{
			cutPath1 = "CutBg2.png";
			cutPath2 = "CutBg.png";
		}

		bool isKonohaGroup = group == Group::Konoha;
		if (isKonohaGroup)
		{
			startPosY = 0;
			startPosX = -48;
			endPosX = 0;
			CutBg = Sprite::createWithSpriteFrameName(cutPath1);
			CutBg->setAnchorPoint(Vec2(0, 0));
		}
		else
		{
			startPosY = winSize.height / 2;
			startPosX = winSize.width + 48;
			endPosX = winSize.width;
			CutBg = Sprite::createWithSpriteFrameName(cutPath2);
			CutBg->setFlipX(true);
			CutBg->setAnchorPoint(Vec2(1, 0.5f));
		}

		CutBg->setPosition(Vec2(startPosX, startPosY));
		CutBg->runAction(MoveTo::create(0.3f, Vec2(endPosX, startPosY)));
		ougisLayer->addChild(CutBg);

		Vector<SpriteFrame *> spriteFrames;
		for (int i = 1; i <= 8; i++)
		{
			auto frame = getSpriteFrame("CutLine_{:02d}.png", i);
			spriteFrames.pushBack(frame);
		}

		auto tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 0.1f);
		auto tempAction = Animate::create(tempAnimation);

		Sprite *CutLine = Sprite::createWithSpriteFrameName("CutLine_01.png");
		if (isKonohaGroup)
		{
			CutLine->setAnchorPoint(Vec2(0, 0));
			CutLine->setPosition(Vec2(-48, 0));
			CutLine->runAction(tempAction);
			CutLine->runAction(MoveTo::create(0.3f, Vec2(0, 0)));
		}
		else
		{
			CutLine->setFlipX(true);
			CutLine->setAnchorPoint(Vec2(1, 0.5f));
			CutLine->setPosition(Vec2(winSize.width + 48, winSize.height / 2));
			CutLine->runAction(tempAction);
			CutLine->runAction(MoveTo::create(0.3f, Vec2(winSize.width, winSize.height / 2)));
		}

		ougisLayer->addChild(CutLine);

		Sprite *CutLineUP = Sprite::createWithSpriteFrameName("CutLineUP.png");
		if (isKonohaGroup)
		{
			CutLineUP->setAnchorPoint(Vec2(0, 0));
			CutLineUP->setPosition(Vec2(-48, 2));
			CutLineUP->runAction(MoveTo::create(0.3f, Vec2(-1, 1)));
		}
		else
		{
			CutLineUP->setFlipX(true);
			CutLineUP->setAnchorPoint(Vec2(1, 0.5f));
			CutLineUP->setPosition(Vec2(winSize.width + 48, winSize.height / 2 + 2));
			CutLineUP->runAction(MoveTo::create(0.3f, Vec2(winSize.width + 1, winSize.height / 2 + 1)));
		}

		ougisLayer->addChild(CutLineUP);

		string cutName = name;
		// Own CutIn first (ImmortalSasuke/SasukeRinnegan ship their own art); alias is a fallback.
		if ((cutName == HeroEnum::ImmortalSasuke || cutName == HeroEnum::SasukeRinnegan) &&
			!getSpriteFrame(format("{}_CutIn.png", cutName)))
			cutName = HeroEnum::SasukeImmortal;
		else if (cutName == HeroEnum::SageNaruto)
			cutName = HeroEnum::NarutoSage;
		else if (cutName == HeroEnum::RikudoNaruto)
			cutName = HeroEnum::NarutoRikudo;
		else if (cutName == HeroEnum::SageJiraiya)
			cutName = HeroEnum::JiraiyaSage;

		SpriteFrame *cutInFrame = getSpriteFrame(format("{}_CutIn.png", cutName));
		if (!cutInFrame)
		{
			cutInFrame = getSpriteFrame("Naruto_CutIn.png");
		}
		Sprite *CutIn = cutInFrame ? Sprite::createWithSpriteFrame(cutInFrame) : Sprite::create();
		if (isKonohaGroup)
		{
			CutIn->setAnchorPoint(Vec2(0, 0));
			CutIn->setPosition(Vec2(-200, 10));
			CutIn->runAction(MoveTo::create(0.3f, Vec2(0, 10)));
		}
		else
		{
			CutIn->setAnchorPoint(Vec2(1, 0));
			CutIn->setPosition(Vec2(winSize.width + 200, winSize.height / 2 + 10 - CutBg->getContentSize().height / 2));
			CutIn->runAction(MoveTo::create(0.3f, Vec2(winSize.width, winSize.height / 2 + 10 - CutBg->getContentSize().height / 2)));
		}
		ougisLayer->addChild(CutIn);

		Sprite *CutLineDown = Sprite::createWithSpriteFrameName("CutLineDown.png");
		if (isKonohaGroup)
		{
			CutLineDown->setAnchorPoint(Vec2(0, 0));
			CutLineDown->setPosition(Vec2(-48, 0));
			CutLineDown->runAction(MoveTo::create(0.3f, Vec2(0, 0)));
		}
		else
		{
			CutLineDown->setFlipX(true);
			CutLineDown->setAnchorPoint(Vec2(1, 0));
			CutLineDown->setPosition(Vec2(winSize.width + 48, winSize.height / 2 - CutBg->getContentSize().height / 2));
			CutLineDown->runAction(MoveTo::create(0.3f, Vec2(winSize.width, winSize.height / 2 - CutBg->getContentSize().height / 2)));
		}

		ougisLayer->addChild(CutLineDown);

		ougisLayer->setPosition(Vec2(0, 0));
		addChild(ougisLayer, -100);

		auto delay = DelayTime::create(1.0f);
		auto call = CallFunc::create(std::bind(&HudLayer::removeOugis, this));
		ougisLayer->runAction(newSequence(delay, call));
	}
}

void HudLayer::removeOugis()
{
	ougisLayer->removeFromParent();
	ougisLayer = nullptr;

	Ref *pObject;
	CCArray *childArray = getChildren();
	CCARRAY_FOREACH(childArray, pObject)
	{
		Node *object = (Node *)pObject;
		object->resumeSchedulerAndActions();
	}

	getGameLayer()->removeOugis();
}

void HudLayer::initSkillButtons()
{
	// TODO: For Ino ougi2 (Player can control other character's skills)
}

void HudLayer::setSkillButtons(bool isVisable)
{
	// skills
	skill1Button->setVisible(isVisable);
	skill2Button->setVisible(isVisable);
	skill3Button->setVisible(isVisable);
	skill4Button->setVisible(isVisable);
	skill5Button->setVisible(isVisable);
	// items
	item1Button->setVisible(isVisable);
	item2Button->setVisible(isVisable);
	item3Button->setVisible(isVisable);
	item4Button->setVisible(isVisable);
}

void HudLayer::updateSkillButtons()
{
	auto player = getGameLayer()->currentPlayer;
	if (!player)
		return;
	auto charName = player->getName();
	if (charName.length() == 0)
		return;

	// update avator
	string uiCharName = charName;
	SpriteFrame *avatarFrame = nullptr;
	const char *suffixes[] = {
		"_avatar.png", "_avator.png", "_avatar", "_avator",
		"_select_s.png", "_small.png", "_select.png"
	};
	for (auto suffix : suffixes)
	{
		avatarFrame = getSpriteFrame(uiCharName + suffix);
		if (avatarFrame) break;
	}
	if (!avatarFrame)
		avatarFrame = getSpriteFrame("Naruto_avatar.png");
	if (avatarFrame && gearMenuSprite)
		gearMenuSprite->setNormalImage(Sprite::createWithSpriteFrame(avatarFrame));

	auto cache = SpriteFrameCache::sharedSpriteFrameCache();
	SpriteFrame *frame;

#define updateButtonInfo(index)                                                    \
	frame = getSpriteFrame(uiCharName + "_skill" #index ".png");                   \
	if (skill##index##Button)                                                      \
	{                                                                              \
		if (frame != nullptr)                                                      \
		{                                                                          \
			if (uiBatch && skill##index##Button->getParent() == uiBatch && frame->getTexture() != uiBatch->getTexture()) \
			{                                                                      \
				skill##index##Button->retain();                                    \
				skill##index##Button->removeFromParentAndCleanup(false);           \
				addChild(skill##index##Button, 10);                                \
				skill##index##Button->release();                                   \
				skill##index##Button->setDisplayFrame(frame);                      \
			}                                                                      \
			else if (uiBatch && skill##index##Button->getParent() == this && frame->getTexture() == uiBatch->getTexture()) \
			{                                                                      \
				skill##index##Button->setDisplayFrame(frame);                      \
				skill##index##Button->retain();                                    \
				skill##index##Button->removeFromParentAndCleanup(false);           \
				uiBatch->addChild(skill##index##Button);                           \
				skill##index##Button->release();                                   \
			}                                                                      \
			else                                                                   \
			{                                                                      \
				skill##index##Button->setDisplayFrame(frame);                      \
			}                                                                      \
		}                                                                          \
		skill##index##Button->setCD(player->_sAttackCD##index * 1000);             \
		skill##index##Button->_isColdChanged = true;                               \
	}

#define updateOugiButtonInfo(index)                                                \
	frame = getSpriteFrame(uiCharName + "_skill" #index ".png");                   \
	if (skill##index##Button)                                                      \
	{                                                                              \
		if (frame != nullptr)                                                      \
		{                                                                          \
			if (uiBatch && skill##index##Button->getParent() == uiBatch && frame->getTexture() != uiBatch->getTexture()) \
			{                                                                      \
				skill##index##Button->retain();                                    \
				skill##index##Button->removeFromParentAndCleanup(false);           \
				addChild(skill##index##Button, 10);                                \
				skill##index##Button->release();                                   \
				skill##index##Button->setDisplayFrame(frame);                      \
			}                                                                      \
			else if (uiBatch && skill##index##Button->getParent() == this && frame->getTexture() == uiBatch->getTexture()) \
			{                                                                      \
				skill##index##Button->setDisplayFrame(frame);                      \
				skill##index##Button->retain();                                    \
				skill##index##Button->removeFromParentAndCleanup(false);           \
				uiBatch->addChild(skill##index##Button);                           \
				skill##index##Button->release();                                   \
			}                                                                      \
			else                                                                   \
			{                                                                      \
				skill##index##Button->setDisplayFrame(frame);                      \
			}                                                                      \
		}                                                                          \
		skill##index##Button->_isColdChanged = true;                               \
	}

	updateButtonInfo(1);
	updateButtonInfo(2);
	updateButtonInfo(3);
	updateOugiButtonInfo(4);
	updateOugiButtonInfo(5);
	updateSpecialSkillButtons();
}

void HudLayer::updateSpecialSkillButtons()
{
	auto currentPlayer = getGameLayer()->currentPlayer;
	if (currentPlayer == nullptr)
	{
		CCLOGERROR("Current player is null.");
		return;
	}

	skill1Button->setDoubleSkill(currentPlayer->_sAttack1isDouble);
	skill2Button->setDoubleSkill(currentPlayer->_sAttack2isDouble);
	skill3Button->setDoubleSkill(currentPlayer->_sAttack3isDouble);
	skill1Button->setCD(currentPlayer->_sAttackCD1 * 1000);
	skill2Button->setCD(currentPlayer->_sAttackCD2 * 1000);
	skill3Button->setCD(currentPlayer->_sAttackCD3 * 1000);
	skill1Button->_isColdChanged = true;
	skill2Button->_isColdChanged = true;
	skill3Button->_isColdChanged = true;
	if (skill1Button->_isLock)
		skill1Button->unLock();
	if (skill2Button->_isLock)
		skill2Button->unLock();
	if (skill3Button->_isLock)
		skill3Button->unLock();
}

void HudLayer::resetSkillButtons()
{
	skill1Button->reset();
	skill2Button->reset();
	skill3Button->reset();
	skill4Button->reset();
	skill5Button->reset();
}

void HudLayer::addActionButton(ActionButton *btn)
{
	if (!btn)
		return;
	if (uiBatch && btn->getTexture() == uiBatch->getTexture())
	{
		uiBatch->addChild(btn);
	}
	else
	{
		addChild(btn, 10);
	}
}

void HudLayer::applyCustomHudLayout()
{
	auto ud = UserDefault::sharedUserDefault();
	if (!ud->getBoolForKey("hud_custom_enabled", false))
		return;

	// legacy saves only have one global scale; per-button hud_<key>_s overrides it
	float globalScale = ud->getFloatForKey("hud_scale", 1.0f);
	if (globalScale < 0.5f || globalScale > 2.0f)
		globalScale = 1.0f;

	auto applyBtn = [ud, globalScale](Node *node, const char *key) {
		if (!node)
			return;
		float x = ud->getFloatForKey(format("hud_{}_x", key).c_str(), -1.0f);
		float y = ud->getFloatForKey(format("hud_{}_y", key).c_str(), -1.0f);
		if (x >= 0.0f && y >= 0.0f)
			node->setPosition(Vec2(x, y));
		float scale = ud->getFloatForKey(format("hud_{}_s", key).c_str(), globalScale);
		if (scale < 0.5f || scale > 2.0f)
			scale = 1.0f;
		node->setScale(scale);
	};

	applyBtn(_joyStick, "joy");
	applyBtn(nAttackButton, "natk");
	applyBtn(skill1Button, "sk1");
	applyBtn(skill2Button, "sk2");
	applyBtn(skill3Button, "sk3");
	applyBtn(skill4Button, "sk4");
	applyBtn(skill5Button, "sk5");
	applyBtn(item1Button, "it1");
	applyBtn(item2Button, "it2");
	applyBtn(item3Button, "it3");
	applyBtn(item4Button, "it4");
}

bool HudLayer::isManualInputBlocked() const
{
	return _isAllButtonLocked || (getGameLayer() && getGameLayer()->isPlayerManualInputBlocked());
}

void HudLayer::initAutoModeButton()
{
	extern GameMode s_GameMode;
	if (s_GameMode == GameMode::Training)
		return;

	addSingleSprite("UI/auto_btn_off.png", "auto_btn_off.png");
	addSingleSprite("UI/auto_btn_on.png", "auto_btn_on.png");

	auto makeFace = [](const char *frameName, bool pressedTint) -> Sprite * {
		auto frame = getSpriteFrame(frameName);
		auto sp = frame ? Sprite::createWithSpriteFrame(frame) : Sprite::create();
		if (sp)
		{
			sp->setScale(0.5f);
			if (pressedTint)
				sp->setColor(ccc3(210, 210, 210));
		}
		return sp;
	};

	auto normalFace = makeFace("auto_btn_off.png", false);
	auto selectedFace = makeFace("auto_btn_off.png", true);
	if (!normalFace)
		return;

	_autoMenuItem = MenuItemSprite::create(
		normalFace,
		selectedFace ? selectedFace : normalFace,
		nullptr,
		this,
		menu_selector(HudLayer::onAutoModeToggle)
	);
	_autoMenuItem->setAnchorPoint(Vec2(0.5f, 0.5f));
	_autoMenuItem->setPosition(Vec2(0.0f, 0.0f));

	if (_autoMenu)
	{
		_autoMenu->removeFromParent();
		_autoMenu = nullptr;
	}

	// Top bar badge placed cleanly to the left of minimap_bg (minimap_bg width=121, banner y=winHeight-80)
	_autoMenu = Menu::create(_autoMenuItem, nullptr);
	_autoMenu->setPosition(Vec2(winSize.width - 156.0f, winSize.height - 16.0f));
	addChild(_autoMenu, 5000);

	updateAutoButtonState(getGameLayer() && getGameLayer()->isAutoMode(), false);
}

void HudLayer::onAutoModeToggle(Ref *sender)
{
	if (getGameLayer())
		getGameLayer()->toggleAutoMode();
}

void HudLayer::updateAutoButtonState(bool enabled, bool showBanner)
{
	if (_autoMenuItem)
	{
		const char *frameName = enabled ? "auto_btn_on.png" : "auto_btn_off.png";
		auto frame = getSpriteFrame(frameName);
		if (frame)
		{
			auto norm = Sprite::createWithSpriteFrame(frame);
			norm->setScale(0.5f);
			auto sel = Sprite::createWithSpriteFrame(frame);
			sel->setScale(0.5f);
			sel->setColor(ccc3(210, 210, 210));
			_autoMenuItem->setNormalImage(norm);
			_autoMenuItem->setSelectedImage(sel);
		}
	}

	const GLubyte controlOpacity = enabled ? 185 : 255;
	if (_joyStick) _joyStick->setOpacity(controlOpacity);
	if (nAttackButton) nAttackButton->setOpacity(controlOpacity);
	if (skill1Button) skill1Button->setOpacity(controlOpacity);
	if (skill2Button) skill2Button->setOpacity(controlOpacity);
	if (skill3Button) skill3Button->setOpacity(controlOpacity);
	if (skill4Button) skill4Button->setOpacity(controlOpacity);
	if (skill5Button) skill5Button->setOpacity(controlOpacity);
	if (item1Button) item1Button->setOpacity(controlOpacity);
	if (item2Button) item2Button->setOpacity(controlOpacity);
	if (item3Button) item3Button->setOpacity(controlOpacity);
	if (item4Button) item4Button->setOpacity(controlOpacity);

	if (showBanner)
	{
		constexpr int kAutoToastTag = 9411;
		removeChildByTag(kAutoToastTag, true);

		auto toast = CCLabelTTF::create(enabled ? "AUTO MODE: ON" : "AUTO MODE: OFF", "Arial", 14);
		toast->setColor(enabled ? ccc3(130, 255, 160) : ccc3(255, 220, 140));
		toast->setPosition(Vec2(winSize.width * 0.5f, winSize.height * 0.72f));
		toast->setTag(kAutoToastTag);
		addChild(toast, 5100);
		toast->runAction(newSequence(
			DelayTime::create(0.75f),
			FadeOut::create(0.35f),
			CallFunc::create([toast]() { toast->removeFromParent(); })
		));
	}
}

void HudLayer::notifySkillUsed(ABType type)
{
	ActionButton *btn = nullptr;
	switch (type)
	{
	case SKILL1: btn = skill1Button; break;
	case SKILL2: btn = skill2Button; break;
	case SKILL3: btn = skill3Button; break;
	case Item1:  btn = item1Button;  break;
	default:     break;
	}
	if (btn)
		btn->beganAnimation();
}

void HudLayer::notifyGearUsed(GearType type)
{
	ActionButton *items[] = { item2Button, item3Button, item4Button };
	for (auto *btn : items)
	{
		if (btn && btn->_gearType == type && btn->isVisible())
		{
			btn->beganAnimation();
			break;
		}
	}
}

void HudLayer::initPracticeOptionButton()
{
	auto ws = winSize;
	auto winWidth = ws.width;
	auto winHeight = ws.height;

	addSingleSprite("UI/option_btn.png", "option_btn.png");
	auto frame = getSpriteFrame("option_btn.png");
	Sprite *optNormal = nullptr;
	Sprite *optSelected = nullptr;
	if (frame)
	{
		optNormal = Sprite::createWithSpriteFrame(frame);
		optSelected = Sprite::createWithSpriteFrame(frame);
	}
	else
	{
		optNormal = Sprite::create("UI/option_btn.png");
		optSelected = Sprite::create("UI/option_btn.png");
	}

	if (!optNormal)
	{
		CCLOGERROR("Failed to load UI/option_btn.png for Training mode");
		return;
	}

	if (optSelected)
	{
		optSelected->setColor(ccc3(200, 200, 200));
	}

	optionMenuItem = MenuItemSprite::create(
		optNormal,
		optSelected ? optSelected : optNormal,
		nullptr,
		this,
		menu_selector(HudLayer::gearButtonClick)
	);

	if (optionMenu)
	{
		optionMenu->removeFromParent();
		optionMenu = nullptr;
	}

	optionMenuItem->setAnchorPoint(Vec2(0.5f, 0.5f));
	optionMenuItem->setPosition(Vec2(0, 0));

	optionMenu = Menu::create(optionMenuItem, nullptr);
	optionMenu->setPosition(Vec2(winWidth - 48.0f, winHeight * 0.52f));
	addChild(optionMenu, 5000);
}

void HudLayer::initPracticeControls()
{
	// Clean HUD: debug cheat buttons removed as requested
}

void HudLayer::onPracticeResetCD(Ref *sender)
{
	resetSkillButtons();
	if (item1Button) item1Button->reset();
	auto player = getGameLayer()->currentPlayer;
	if (player)
	{
		player->setHPValue(player->getMaxHP());
		player->increaseAllCkrs(50000);
		player->_isCanOugis1 = true;
		player->_isCanOugis2 = true;
		setHPLose(player->getHpPercent());
	}
}

void HudLayer::onPracticeToggleAI(Ref *sender)
{
	auto training = dynamic_cast<ModeTraining *>(getGameModeHandler());
	if (!training)
		return;
	training->dummyAIEnabled = !training->dummyAIEnabled;
	if (_practiceAiLabel)
	{
		_practiceAiLabel->setString(training->dummyAIEnabled ? "[AI:ON]" : "[AI:OFF]");
		_practiceAiLabel->setColor(training->dummyAIEnabled ? ccc3(255, 110, 110) : ccc3(255, 220, 120));
	}
	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (hero && hero->isCom())
		{
			if (training->dummyAIEnabled)
			{
				hero->doAI();
			}
			else
			{
				hero->unschedule(schedule_selector(CharacterBase::setAI));
				hero->idle();
			}
		}
	}
}

void HudLayer::onPracticeResetPos(Ref *sender)
{
	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (!hero)
			continue;
		if (hero->isPlayer())
		{
			hero->setPosition(Vec2(1460, 80));
			hero->_isFlipped = false;
			hero->setFlipX(false);
			hero->setHPValue(hero->getMaxHP());
			hero->increaseAllCkrs(50000);
			setHPLose(hero->getHpPercent());
		}
		else if (hero->isCom())
		{
			hero->setPosition(Vec2(1610, 80));
			hero->_isFlipped = true;
			hero->setFlipX(true);
			hero->setMaxHPValue(50000, false);
			hero->setHPValue(50000, false);
		}
		hero->idle();
	}
	resetSkillButtons();
}

void HudLayer::onPracticeAddGold(Ref *sender)
{
	auto player = getGameLayer()->currentPlayer;
	if (player)
	{
		player->addCoin(9999);
		if (coinLabel)
			coinLabel->setString(to_cstr(player->getCoin()));
	}
}
