#include "Core/Hero.hpp"
#include "GameLayer.h"
#include "HudLayer.h"
#include "cocos-ext.h"
#include "UI/NswosTheme.hpp"
#include "MyUtils/CCShake.h"
#include "GameMode/GameModeImpl.h"
#include "UI/HasSlainTemplate.h"
#include "UI/OugisCutInTemplate.h"
#include "Data/CharacterDisplayMeta.h"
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
	_vsLabel = nullptr;
	gameClock = nullptr;
	pauseNenu = nullptr;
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
	unschedule(schedule_selector(HudLayer::refreshScoreboardModal));
	closeScoreboardModal();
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

	addSprites("UI/HUD.plist");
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
	addSprites("UI/Ultimate/Ultimate.plist");
	addSingleSprite("UI/Ultimate/cut_mask.png", "ult_cut_mask.png");
	addSingleSprite("UI/Ultimate/lockEX.png", "ult_lockEX.png");
	nswos::overrideFrames();

	// HUD buttons: prefer full-res HD assets when present, falling back to legacy 1x frames
	for (auto file : {"n_attack", "joy_bg", "joy", "item1", "item2", "item3", "item4"})
	{
		const string hdPath = format("UI/NSWOS/hud/{}.png", file);
		const string fallbackPath = format("UI/NSWOS/hud/{}_1x.png", file);
		const string &path = FileUtils::sharedFileUtils()->isFileExist(hdPath) ? hdPath : fallbackPath;
		auto tex = TextureCache::sharedTextureCache()->addImage(path.c_str());
		if (!tex)
			continue;
		const string name = is_same(file, "n_attack") ? "nswos_n_attack.png"
						  : is_same(file, "joy_bg")	  ? "nswos_JoyStickBg.png"
						  : is_same(file, "joy")	  ? "nswos_JoyStick.png"
													  : format("nswos_{}.png", file);
		auto size = tex->getContentSize();
		SpriteFrameCache::sharedSpriteFrameCache()->addSpriteFrame(
			SpriteFrame::createWithTexture(tex, CCRect(0, 0, size.width, size.height)), name.c_str());
	}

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
	if (FileUtils::sharedFileUtils()->isFileExist(nswos::path("hero/head/" + charName)))
	{
		applyGearImage(Sprite::create(nswos::path("hero/head/" + charName).c_str()), true);
		return;
	}
	if (FileUtils::sharedFileUtils()->isFileExist(nswos::path("hero/head/Naruto")))
	{
		applyGearImage(Sprite::create(nswos::path("hero/head/Naruto").c_str()), true);
		return;
	}
	CCLOGERROR("No NSWOS hero/head art available for %s", charName.c_str());
}

void HudLayer::applyGearImage(Sprite *image, bool isHead)
{
	if (!image)
		return;
	if (!gearMenuSprite)
	{
		gearMenuSprite = MenuItemSprite::create(image, nullptr, nullptr, this, menu_selector(HudLayer::gearButtonClick));
		if (!gearMenuSprite)
			return;
		gearMenuSprite->setAnchorPoint(Vec2(0, 0));
		gearMenu = Menu::create(gearMenuSprite, nullptr);
		gearMenu->setTouchPriority(10);
		addChild(gearMenu, 100);
	}
	else
	{
		gearMenuSprite->setNormalImage(image);
	}
	// the head canvas covers the whole status panel (scaled like it); avatars keep their 1x size
	// heads are stored like the panel (same canvas, same scale), so they share its scale
	const float scale = isHead ? nswos::scale("hud/panel", kHudPanelScale) : 1.0f;
	gearMenuSprite->setScale(scale);
	gearMenu->setPosition(Vec2(0, winSize.height - image->getContentSize().height * scale));
}

void HudLayer::setGearAvatar(const string &frameName)
{
	if (!gearMenuSprite)
		return;
	auto hero = frameName.substr(0, frameName.find("_av"));
	if (FileUtils::sharedFileUtils()->isFileExist(nswos::path("hero/head/" + hero)))
	{
		applyGearImage(Sprite::create(nswos::path("hero/head/" + hero).c_str()), true);
	}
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
	btn->setDisplayFrame(frame);
}

void HudLayer::playGameOpeningAnimation()
{
	if (openingSprite)
	{
		openingSprite->removeFromParent();
		openingSprite = nullptr;
	}

	// NSWOS InGame Battle Start banner (gamestart.png) + self-cleaning 1.12s animation synced with voice.
	openingSprite = nswos::sprite("ingame/gamestart", 0.44f);
	if (openingSprite)
	{
		constexpr int kNswosOpeningTag = 9001;
		const float targetScale = openingSprite->getScale();
		openingSprite->setTag(kNswosOpeningTag);
		openingSprite->setScale(targetScale * 1.45f);
		openingSprite->setOpacity(0);
		openingSprite->setPosition(Vec2(winSize.width * 0.5f, winSize.height * 0.52f));
		addChild(openingSprite, 5000);

		auto enter = Spawn::createWithTwoActions(
			CCEaseBackOut::create(ScaleTo::create(0.16f, targetScale)),
			FadeIn::create(0.12f));
		auto hold = DelayTime::create(0.64f);
		auto exit = Spawn::createWithTwoActions(
			ScaleTo::create(0.32f, targetScale * 1.08f),
			FadeOut::create(0.32f));
		auto cleanup = CallFunc::create([this]() {
			if (openingSprite)
			{
				openingSprite->removeFromParent();
				openingSprite = nullptr;
			}
		});
		openingSprite->runAction(newSequence(enter, hold, exit, cleanup));
		return;
	}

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
	addChild(_joyStick, 5); // joystick art is not on the UI.png batch texture
#endif

	// Status panel: flame ornament with HP / EXP bars, hero head on the left (gear button).
	// Panel raw coordinates (748x206 canvas) map to the screen with panelK, top-left anchored.
	status_bar = nswos::sprite("hud/panel", kHudPanelScale);
	status_bar->setAnchorPoint(Vec2(0, 1));
	status_bar->setPosition(Vec2(0, winHeight));
	// The frame draws ON TOP of the bars (z 32 > 31): its hollowed trough clips the bar ends
	// at 100%, 50% and 0% instead of letting a rectangle spill over the gold border.
	addChild(status_bar, 32);
	const float panelK = kHudPanelScale * nswos::K;
	auto panelPoint = [&](float x, float y) { return Vec2(x * panelK, winHeight - y * panelK); };

	// Dark trough backing behind the bars; the panel frame covers everything outside the hollow.
	auto troughBack = [&](float x0, float x1, float yc, float h) {
		auto back = LayerColor::create(ccc4(12, 14, 18, 235), (x1 - x0) * panelK, h * panelK);
		back->setPosition(panelPoint(x0, yc + h / 2.0f));
		addChild(back, 29);
	};
	troughBack(274, 719, 88.5f, 15);
	troughBack(242, 607, 122.5f, 15);

	auto makeBar = [&](const char *key, float x0, float x1, float yc, float h) {
		auto bar = ProgressTimer::create(nswos::sprite(key, 1.0f));
		bar->setType(kCCProgressTimerTypeBar);
		bar->setMidpoint(Vec2(0, 0.5f));
		bar->setBarChangeRate(Vec2(1, 0));
		bar->setAnchorPoint(Vec2(0, 0.5f));
		bar->setPosition(panelPoint(x0, yc));
		bar->setScaleX((x1 - x0) * panelK / bar->getContentSize().width);
		bar->setScaleY(h * panelK / bar->getContentSize().height);
		bar->setPercentage(100);
		return bar;
	};

	// HP: status_hpbar stays a node other code hides/shows (setOpacity) on death and respawn
	status_hpbar = Sprite::create();
	status_hpbar->setCascadeOpacityEnabled(true);
	addChild(status_hpbar, 31);
	_hpFill = makeBar("hud/hpbar", 274, 719, 88.5f, 15);
	status_hpbar->addChild(_hpFill);

	status_hpMark = Sprite::create(); // the old HP dial mark has no counterpart in the new art
	addChild(status_hpMark, 45);

	status_expbar = makeBar("hud/expbar", 242, 607, 122.5f, 15);
	status_expbar->setPercentage(0);
	addChild(status_expbar, 31);

	MenuItem *menu_button = MenuItemSprite::create(Sprite::create(nswos::path("hud/minimap").c_str()), nullptr, nullptr, this, menu_selector(HudLayer::pauseButtonClick));
	menu_button->setScale(nswos::scale("hud/minimap", 0.42f));
	menu_button->setAnchorPoint(Vec2(1, 1));
	pauseNenu = Menu::create(menu_button, nullptr);
	pauseNenu->setPosition(Vec2(winWidth, winHeight));
	addChild(pauseNenu);

	// Kills / deaths / clock in one row under the minimap, gold (shop) button below it
	const float mapH = menu_button->boundingBox().size.height;
	const float rowY = winHeight - mapH - 10;
	const float textH = nswos::textScale(nswos::kFont, nswos::type::Body);
	const int matchLimit = getGameModeHandler() ? getGameModeHandler()->getMatchTimeLimitSeconds() : 0;
	const std::string clockText = matchLimit > 0
									  ? format("{:02d}:{:02d}", matchLimit / 60, matchLimit % 60)
									  : std::string("00:00");
	gameClock = CCLabelBMFont::create(clockText.c_str(), nswos::kFont);
	gameClock->setScale(textH);
	gameClock->setAnchorPoint(Vec2(1, 0.5f));
	gameClock->setPosition(Vec2(winWidth - 8, rowY));
	addChild(gameClock, 5000);

	auto deadIcon = nswos::sprite("hud/dead_icon", 0.30f);
	deadIcon->setPosition(Vec2(winWidth - 74, rowY));
	addChild(deadIcon, 5000);
	deadLabel = CCLabelBMFont::create("0", nswos::kFont);
	deadLabel->setScale(textH);
	deadLabel->setAnchorPoint(Vec2(0, 0.5f));
	deadLabel->setPosition(Vec2(winWidth - 66, rowY));
	addChild(deadLabel, 5001);

	auto killIcon = nswos::sprite("hud/kill_icon", 0.30f);
	killIcon->setPosition(Vec2(winWidth - 112, rowY));
	addChild(killIcon, 5000);
	killLabel = CCLabelBMFont::create("0", nswos::kFont);
	killLabel->setScale(textH);
	killLabel->setAnchorPoint(Vec2(0, 0.5f));
	killLabel->setPosition(Vec2(winWidth - 104, rowY));
	addChild(killLabel, 5001);

	// gold / shop button: shop_icon art 9-sliced so its width follows the gold amount
	_shopItem = MenuItem::create(this, menu_selector(HudLayer::gearButtonClick));
	_shopItem->setAnchorPoint(Vec2(1, 1));
	// keep ~10 units between the kill / death / clock row and the gold button
	_shopItem->setPosition(Vec2(winWidth - 6, rowY - 17));
	{
		// stored art 89 x 41: money bag inside the left cap (34 px), rim caps 10/9 px
		auto probe = Sprite::create(nswos::path("hud/shop_icon").c_str());
		const auto sz = probe->getContentSize();
		const float k = sz.height / 41.0f;
		_shopBg = extension::CCScale9Sprite::create(nswos::path("hud/shop_icon").c_str(),
			CCRect(0, 0, sz.width, sz.height), CCRect(34 * k, 9 * k, sz.width - 44 * k, sz.height - 18 * k));
		_shopBg->setAnchorPoint(Vec2(0, 0));
		_shopItem->addChild(_shopBg);
	}
	_shopMenu = Menu::create(_shopItem, nullptr);
	_shopMenu->setPosition(Vec2(0, 0));
	_shopMenu->setTouchPriority(10);
	addChild(_shopMenu, 5000);

	KonoLabel = CCLabelBMFont::create("0", Fonts::Blue);
	KonoLabel->setScale(0.34f);

	AkaLabel = CCLabelBMFont::create("0", Fonts::Red);
	AkaLabel->setScale(0.34f);

	// Score bar at the top centre: Konoha (blue) left, Akatsuki (red) right, symmetrically around "vs"
	auto killBg = nswos::sprite("hud/kill_bg", 0.5f);
	killBg->setPosition(Vec2(winWidth / 2, winHeight - killBg->boundingBox().size.height / 2));
	addChild(killBg, 4999);
	_killScoreY = killBg->getPositionY() + 2.0f;
	KonoLabel->setAnchorPoint(Vec2(1, 0.5f));
	AkaLabel->setAnchorPoint(Vec2(0, 0.5f));
	addChild(KonoLabel, 5000);
	addChild(AkaLabel, 5000);
	_vsLabel = CCLabelBMFont::create("vs", nswos::kFont);
	_vsLabel->setScale(nswos::textScale(nswos::kFont, nswos::type::Body * 0.96f));
	_vsLabel->setPosition(Vec2(winWidth / 2, _killScoreY + 0.8f));
	addChild(_vsLabel, 5000);
	updateKillScoreLayout();

	// Tap-to-open Live Scoreboard on the top-center score bar
	auto scoreBtn = MenuItem::create(this, menu_selector(HudLayer::onScoreboardTapped));
	if (scoreBtn)
	{
		const CCSize bgSz = killBg->boundingBox().size;
		scoreBtn->setContentSize(CCSize(MAX(bgSz.width + 12.0f, 112.0f), MAX(bgSz.height + 6.0f, 30.0f)));
		scoreBtn->setAnchorPoint(Vec2(0.5f, 0.5f));
		scoreBtn->setPosition(killBg->getPosition());
		_scoreMenu = Menu::create(scoreBtn, nullptr);
		_scoreMenu->setPosition(Vec2(0, 0));
		_scoreMenu->setTouchPriority(5);
		addChild(_scoreMenu, 5001);
	}
	initSpectatorBanner();

	extern GameMode s_GameMode;
	if (s_GameMode == GameMode::Musou)
	{
		// Single-screen survival: no team score, no minimap, no gear shop, no death row.
		killBg->setVisible(false);
		KonoLabel->setVisible(false);
		AkaLabel->setVisible(false);
		if (_vsLabel)
			_vsLabel->setVisible(false);
		if (_scoreMenu)
			_scoreMenu->setVisible(false);
		if (_shopMenu)
			_shopMenu->setVisible(false);
		deadIcon->setVisible(false);
		deadLabel->setVisible(false);
		killIcon->setVisible(false);
		killLabel->setVisible(false);

		// Top-right badge: skull on the dark splatter. Tapping it opens Pause, so Pause stays
		// reachable without the minimap button.
		if (pauseNenu)
			pauseNenu->setVisible(false);
		auto skull = Sprite::create(nswos::path("hud/musou_skull").c_str());
		float badgeScale = 0.47f;
		if (skull)
		{
			badgeScale = (winHeight * 0.28f) / MAX(1.0f, skull->getContentSize().height);
			auto skullItem = MenuItemSprite::create(skull, nullptr, nullptr, this, menu_selector(HudLayer::pauseButtonClick));
			skullItem->setAnchorPoint(Vec2(1, 1));
			skullItem->setScale(badgeScale);
			skullItem->setPosition(Vec2(0, 0));
			auto skullMenu = Menu::create(skullItem, nullptr);
			skullMenu->setPosition(Vec2(winWidth, winHeight));
			addChild(skullMenu, 5000);
		}

		// Spiky crimson kill count (Fonts::Red, 44px lineHeight) centered in the lower splatter
		// directly beneath the skull; +8*scale compensates for red.fnt glyph yoffset.
		constexpr float kMusouKillScale = 27.0f / 44.0f;
		const float badgeW = skull ? skull->getContentSize().width : 220.0f;
		const float badgeH = skull ? skull->getContentSize().height : 190.0f;
		const float killX = winWidth - (70.0f / 220.0f) * badgeW * badgeScale;
		const float killY = winHeight - (108.0f / 190.0f) * badgeH * badgeScale + 8.0f * kMusouKillScale;

		_musouKillLabel = CCLabelBMFont::create("0", Fonts::Red);
		_musouKillLabel->setScale(kMusouKillScale);
		_musouKillLabel->setAnchorPoint(Vec2(0.5f, 0.5f));
		_musouKillLabel->setPosition(Vec2(killX, killY));
		addChild(_musouKillLabel, 5001);

		gameClock->setAnchorPoint(Vec2(0.5f, 0.5f));
		gameClock->setPosition(Vec2(winWidth / 2, _killScoreY));
	}

	auto currentPlayer = getGameLayer()->currentPlayer;
	auto currCharName = currentPlayer->getName();
	initGearButton(currCharName);

	extern GameMode s_GameMode;
	if (s_GameMode == GameMode::Training)
	{
		initPracticeOptionButton();
		initAutoModeButton(); // COM AI ON/OFF in the AUTO slot
	}
	else if (!getGameLayer() || !getGameLayer()->isOnlineGame())
	{
		initAutoModeButton();
	}

	hpLabel = CCLabelBMFont::create(currentPlayer->getHP_Value().asString().c_str(), Fonts::Default);
	hpLabel->setScale(0.3f);
	hpLabel->setAnchorPoint(Vec2(1, 0.5f));
	hpLabel->setPosition(panelPoint(700, 88.5f) + Vec2(0, 1));

	addChild(hpLabel, 5000);

	int exp = (currentPlayer->getEXP() - (currentPlayer->getLV() - 1) * 500) * 100 / 500;
	if (exp > 100)
		exp = 100;
	if (exp < 0)
		exp = 0;
	expLabel = CCLabelBMFont::create(format("{}%", exp).c_str(), Fonts::Default);
	expLabel->setScale(0.26f);
	expLabel->setAnchorPoint(Vec2(1, 0.5f));
	expLabel->setPosition(panelPoint(590, 122.5f) + Vec2(0, 1));

	addChild(expLabel, 5000);

	// gold in the shop button (label kept as coinLabel: game modes and setCoin/offCoin update it)
	coinLabel = CCLabelBMFont::create(currentPlayer->getCoin_Value().asString().c_str(), nswos::kFont);
	coinLabel->setScale(nswos::textScale(nswos::kFont, 12.5f));
	coinLabel->setAnchorPoint(Vec2(1, 0.5f));
	addChild(coinLabel, 5001);
	_shopLabelW = -1;
	if (s_GameMode == GameMode::Musou)
	{
		coinLabel->setVisible(false);
	}
	else
	{
		layoutShopButton();
		schedule(schedule_selector(HudLayer::updateShopButton), 0.1f);
	}

	// init NATTACK Button
	nAttackButton = ActionButton::create(getSpriteFrame("nswos_n_attack.png") ? "nswos_n_attack.png" : "n_attack.png");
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

	const bool isFourSkillHero = (currCharName == HeroEnum::NagatoKid);
	if (!isFourSkillHero)
	{
		skill5Button = ActionButton::create(currCharName + "_skill5.png");
		skill5Button->setDelegate(this);
		skill5Button->setABType(OUGIS2);
		addActionButton(skill5Button);
	}

	// init Item
	item1Button = ActionButton::create(getSpriteFrame("nswos_item1.png") ? "nswos_item1.png" : "item1.png");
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
	item2Button = ActionButton::create(getSpriteFrame("nswos_item2.png") ? "nswos_item2.png" : "item2.png");
	item2Button->setCD(15000);
	item2Button->setDelegate(this);
	item2Button->setABType(GearItem);
	item2Button->_gearType = GearType::None;
	item2Button->_isLock = true;
	addActionButton(item2Button);
	item2Button->setVisible(false);

	item3Button = ActionButton::create(getSpriteFrame("nswos_item3.png") ? "nswos_item3.png" : "item3.png");
	item3Button->setCD(15000);
	item3Button->setDelegate(this);
	item3Button->setABType(GearItem);
	item3Button->_gearType = GearType::None;
	item3Button->_isLock = true;
	addActionButton(item3Button);
	item3Button->setVisible(false);

	item4Button = ActionButton::create(getSpriteFrame("nswos_item4.png") ? "nswos_item4.png" : "item4.png");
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
	if (skill5Button)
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
	// thumb room: the whole right cluster moves off the right and bottom edges
	for (Node *btn : {(Node *)nAttackButton, (Node *)skill1Button, (Node *)skill2Button, (Node *)skill3Button,
					  (Node *)skill4Button, (Node *)skill5Button, (Node *)item2Button, (Node *)item3Button, (Node *)item4Button})
		if (btn)
			btn->setPosition(btn->getPosition() + Vec2(-kHudMarginRight, kHudMarginBottom));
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
	if (skill5Button)
	{
		skill5Button->setPosition(Vec2(winWidth / 2 + (width + 8) * 2, 2));
		skill5Button->setScale(DESKTOP_UI_SCALE);
	}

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

	skill1Button->setMarkSprite("skill_freeze.png");
	skill2Button->setMarkSprite("skill_freeze.png");
	skill3Button->setMarkSprite("skill_freeze.png");
	extern GameMode s_GameMode;
	if (s_GameMode == GameMode::Training)
	{
		skill4Button->_isMarkVisable = false;
		skill4Button->setProgressMark();
		if (skill5Button)
		{
			skill5Button->_isMarkVisable = false;
			skill5Button->setProgressMark();
		}
	}
	else
	{
		skill4Button->setOugisMark();
		if (skill5Button)
			skill5Button->setOugisMark();
	}

	item1Button->setMarkSprite("skill_freeze.png");
	item2Button->setMarkSprite("skill_freeze.png");
	item3Button->setMarkSprite("skill_freeze.png");
	item4Button->setMarkSprite("skill_freeze.png");

	// init gear
	updateGears();
	if (s_GameMode != GameMode::Musou)
	{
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
				if (player->isGuardian() && currentPlayer && player->getGroup() == currentPlayer->getGroup())
					mi->setColor(ccc3(120, 235, 255));
				mi->_delegate = miniLayer;
				miniLayer->addChild(mi);
				mi->updatePosition(player->getSpawnPoint());
				mi->setCharId(player->getCharId());
			}
		}

		addChild(miniLayer, 500);
	}
	// Call after all addChild functions
	// thats can make ActionButton::setLock -> setMask work
	updateSpecialSkillButtons();

	_isInitPlayerHud = true;

	// default transform of every button = what the overlay creation formulas assume
	for (ActionButton *btn : std::initializer_list<ActionButton *>{
			 nAttackButton, skill1Button, skill2Button, skill3Button, skill4Button, skill5Button,
			 item1Button, item2Button, item3Button, item4Button})
		if (btn)
			btn->captureOverlayBase();
	applyCustomHudLayout();
	syncSkillRings();
	if (skill4Button)
		skill4Button->syncOugisOverlays();
	if (skill5Button)
		skill5Button->syncOugisOverlays();
	refreshBuffIndicators();
	schedule(schedule_selector(HudLayer::updateBuffTimers), 0.0f);
}

void HudLayer::updateMusouKills(uint32_t kills)
{
	if (!_musouKillLabel)
		return;
	_musouKillLabel->setString(to_cstr(kills));
}

void HudLayer::updateKillScoreLayout()
{
	if (!KonoLabel || !AkaLabel || !_vsLabel)
		return;
	const float cx = winSize.width * 0.5f;
	const float vsW = _vsLabel->boundingBox().size.width;
	// Score digits (Fonts blue/red, lineHeight 44): 0.34 keeps them close to the "vs" size
	float scoreScale = 0.34f;
	KonoLabel->setScale(scoreScale);
	AkaLabel->setScale(scoreScale);
	const float gap = vsW * 0.5f + 4.5f;
	const float curDigits = KonoLabel->boundingBox().size.width + AkaLabel->boundingBox().size.width;
	if (curDigits + gap * 2.0f > 82.0f && curDigits > 0.0f)
	{
		scoreScale *= (82.0f - gap * 2.0f) / curDigits;
		KonoLabel->setScale(scoreScale);
		AkaLabel->setScale(scoreScale);
	}
	// the digit glyphs sit 8 font px below the label's vertical centre (yoffset 9,
	// height 42 in a 44 px line): lift them so they are centred on "vs"
	const float y = _killScoreY + 8.0f * scoreScale;
	KonoLabel->setPosition(Vec2(cx - gap, y));
	AkaLabel->setPosition(Vec2(cx + gap, y));
}

void HudLayer::addMapIcon(Hero *guardian)
{
	if (!miniLayer)
		return;

	for (auto player : getGameLayer()->_CharacterArray)
	{
		if (!player || !player->isGuardian())
			continue;
		if (guardian && player != guardian)
			continue;

		bool alreadyTracked = false;
		if (CCArray *children = miniLayer->getChildren())
		{
			Ref *child = nullptr;
			CCARRAY_FOREACH(children, child)
			{
				auto existing = dynamic_cast<MiniIcon *>(child);
				if (existing && existing->getCharId() == player->getCharId())
				{
					alreadyTracked = true;
					break;
				}
			}
		}
		if (alreadyTracked)
			continue;

		MiniIcon *mi = MiniIcon::create("guardian_icon.png", true);
		auto *gameLayer = getGameLayer();
		if (gameLayer && gameLayer->currentPlayer && player->getGroup() == gameLayer->currentPlayer->getGroup())
			mi->setColor(ccc3(120, 235, 255));
		mi->_delegate = miniLayer;
		miniLayer->addChild(mi);
		mi->updatePosition(player->getSpawnPoint());
		mi->setCharId(player->getCharId());
	}
}

void HudLayer::updateGears()
{
	if (!gear1Button && !gear2Button && !gear3Button)
	{
		// three slanted gear slots filling the black bar under the chakra bar (panel art:
		// bar y 139..171, x ~200..386 at its centre line; slots 56 art px wide (24 tall) laid out
		// "space-around": equal free space around each slot, 62 px between centres)
		const float panelK = kHudPanelScale * nswos::K;
		const float slotXs[3] = {231.0f, 293.0f, 355.0f};
		const float slotY = 155.0f;
		const float slotW = 56.0f;
		ActionButton **btns[3] = {&gear1Button, &gear2Button, &gear3Button};
		for (int i = 0; i < 3; i++)
		{
			const Vec2 c(slotXs[i] * panelK, winSize.height - slotY * panelK);
			auto slot = nswos::sprite("hud/gear_slot", 0.30f);
			slot->setScale(slotW * panelK / slot->getContentSize().width);
			slot->setPosition(c);
			addChild(slot, 199);

			auto btn = ActionButton::create("gearbg.png");
			btn->setDelegate(this);
			btn->setCD(15000);
			btn->setABType(GearBtn);
			btn->_gearType = GearType::None;
			const float s = 9.0f * (slotW / 51.0f) / btn->getContentSize().height;
			btn->setScale(s);
			btn->setOpacity(0); // the slot art is the empty state
			btn->setPosition(c - Vec2(btn->getContentSize().width * s / 2, btn->getContentSize().height * s / 2));
			btn->setMarkSprite("gear_freeze.png");
			if (btn->markSprite)
			{
				btn->markSprite->setScale(s);
				btn->markSprite->setPosition(btn->getPosition());
			}
			if (btn->gearSign)
				btn->gearSign->setVisible(false);
			addChild(btn, 200);
			*btns[i] = btn;
		}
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
	for (auto *button : specialItems)
	{
		button->_gearType = GearType::None;
		button->_isLock = true;
		button->setVisible(false);
		button->syncActiveGearBadge(GearType::None);
	}

	auto bindActive = [&](ActionButton *btn, GearType gt) {
		if (!btn)
			return;
		btn->_gearType = gt;
		btn->_isLock = false;
		btn->setVisible(true);
		btn->syncActiveGearBadge(gt);
	};

	const std::pair<GearType, ActionButton *> preferredPairs[] = {
		{ GearType::Gear06, getItem2Button() },
		{ GearType::Gear00, getItem3Button() },
		{ GearType::Gear03, getItem4Button() },
	};
	for (const auto &pair : preferredPairs)
	{
		if (std::find(gears.begin(), gears.end(), pair.first) != gears.end())
			bindActive(pair.second, pair.first);
	}
	if (std::find(gears.begin(), gears.end(), GearType::Gear12) != gears.end())
	{
		for (auto *btn : specialItems)
		{
			if (btn && btn->_gearType == GearType::None)
			{
				bindActive(btn, GearType::Gear12);
				break;
			}
		}
	}
}

void HudLayer::setHPLose(float percent)
{
	if (!status_hpbar)
		return;

	if (_hpFill)
	{
		_hpFill->stopAllActions();
		_hpFill->runAction(ProgressTo::create(0.2f, MAX(0.0f, MIN(1.0f, percent)) * 100));
	}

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

	auto *gameLayer = getGameLayer();
	auto *player = gameLayer ? gameLayer->currentPlayer : nullptr;
	const uint32_t reqLv = isCRK2 ? 4u : 2u;
	const bool unlocked = player && (player->getLV() >= reqLv || (isCRK2 ? player->_isCanOugis2 : player->_isCanOugis1));
	if (!unlocked || btn->_isLock)
		return;

	if (btn->lockLabel1)
	{
		// Complete lock removal synchronously so repeated calls can never stack ScaleBy actions
		gameLayer->removeOugisMark(isCRK2 ? 2 : 1);
		return;
	}

	if (btn->ougismarkSprite)
		btn->ougismarkSprite->setVisible(false);
	btn->_isMarkVisable = false;

	if (!btn->hasProgressMark())
		btn->setProgressMark();
	btn->updateProgressMark();
}

void HudLayer::setEXPLose()
{
	int exp = getGameLayer()->currentPlayer->getEXP();
	int lvExp = (getGameLayer()->currentPlayer->getLV() - 1) * 500;
	float Percent = clampf((exp - lvExp) / 500.0f * 100.0f, 0.0f, 100.0f);

	status_expbar->setPercentage(Percent);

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

void HudLayer::updateShopButton(float dt)
{
	layoutShopButton();
}

void HudLayer::layoutShopButton()
{
	if (s_GameMode == GameMode::Musou)
	{
		if (_shopMenu)
			_shopMenu->setVisible(false);
		if (coinLabel)
			coinLabel->setVisible(false);
		return;
	}
	if (!_shopItem || !_shopBg || !coinLabel)
		return;
	const float labelW = coinLabel->getContentSize().width * coinLabel->getScaleX();
	if (labelW == _shopLabelW)
		return;
	_shopLabelW = labelW;
	// Gold button: 27 units tall, money bag on the left, gold amount fills the rest
	const float h = 27.0f;
	const float native = _shopBg->getOriginalSize().height;
	const float sc = h / native;
	const float bagW = 34.0f * sc * (native / 41.0f) + 2.0f, padR = 9.0f;
	const float w = MAX(70.0f, bagW + labelW + padR);
	_shopBg->setPreferredSize(CCSize(w / sc, native));
	_shopBg->setScale(sc);
	_shopItem->setContentSize(CCSize(w, h));
	const auto box = _shopItem->boundingBox();
	coinLabel->setPosition(Vec2(box.getMaxX() - padR, box.getMidY()));
}

void HudLayer::setCoin(const char *value)
{
	if (!coinLabel)
		return;
	auto cl = coinLabel->getString();
	int tempCoin = to_int(cl) + to_int(value);
	coinLabel->setString(to_cstr(tempCoin));
	if (s_GameMode == GameMode::Musou)
		coinLabel->setVisible(false);
}

bool HudLayer::offCoin(const char *value)
{
	if (!coinLabel)
		return false;
	auto cl = coinLabel->getString();
	int tempCoin = to_int(cl);
	if (s_GameMode == GameMode::Musou)
		coinLabel->setVisible(false);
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

// Single-kill cue. Streak banners (createSPCReport) carry their own voice; a lone kill used to be
// silent. Towers never play it.
static void playSingleKillSound(const string &dead)
{
	if (dead == kRoleTower || !nswos::options::isVoiceEnabled())
		return;
	SimpleAudioEngine::sharedEngine()->playEffect(KILL1_SOUND);
}

void HudLayer::attachBountyLabel(Node *banner, uint32_t bounty)
{
	if (!banner || bounty == 0)
		return;
	auto label = CCLabelBMFont::create(format("BOUNTY +{}", bounty).c_str(), nswos::kFont);
	if (!label)
		return;
	const float bannerScale = banner->getScale() > 0.0f ? banner->getScale() : 1.0f;
	label->setScale(nswos::textScale(nswos::kFont, nswos::type::Body) * 0.8f / bannerScale);
	label->setColor(ccc3(255, 210, 60));
	label->setAnchorPoint(Vec2(0.5f, 1.0f));
	label->setPosition(Vec2(banner->getContentSize().width / 2, -4.0f / bannerScale));
	banner->addChild(label, 10);
}

void HudLayer::setReport(const string &slayer, const string &dead, uint32_t killNum, uint32_t bounty)
{
	bool isDisplay = _reportListArray.empty();
	ReportData reportData{
		.slayer = slayer,
		.dead = dead,
		.num = 1,
		.kills = killNum,
		.bounty = bounty,
		.isDisplay = isDisplay,
	};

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
		playSingleKillSound(dead);
		if (banner)
		{
			attachBountyLabel(banner, bounty);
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

	_reportListArray.push_back(reportData);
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
		if (data.isDisplay)
			continue;

		auto banner = static_cast<HasSlainTemplate *>(createReport(data.slayer, data.dead));
		reportSprite = banner;
		if (banner)
		{
			attachBountyLabel(banner, data.bounty);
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
					data2.isDisplay)
				{
					num2 += 1;
				}
			}

			if (num2 >= 1)
			{
				if (reportSPCSprite)
				{
					reportSPCSprite->stopAllActions();
					unschedule(schedule_selector(HudLayer::updateSPCReprot));
					reportSPCSprite->removeFromParent();
					reportSPCSprite = nullptr;
				}
				reportSPCSprite = createSPCReport(data.kills, num2);
				const float targetScale = reportSPCSprite->getContentSize().width > 0.0f
											  ? 152.0f / reportSPCSprite->getContentSize().width
											  : 1.0f;
				if (num2 == 1)
				{
					reportSPCSprite->setScale(targetScale);
					reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 118));
					addChild(reportSPCSprite, 500);
					auto fn = FadeIn::create(0.8f);
					auto mv = MoveBy::create(0.8f, Vec2(0, 10));
					auto sp = Spawn::createWithTwoActions(fn, mv);
					auto delay2 = DelayTime::create(0.9f);
					auto call2 = CallFunc::create(std::bind(&HudLayer::clearSPCReport, this));
					reportSPCSprite->runAction(newSequence(sp, delay2, FadeOut::create(0.35f), call2));
				}
				else
				{
					reportSPCSprite->setScale(targetScale * 2.0f);
					reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 112));
					addChild(reportSPCSprite, 500);
					auto st = ScaleTo::create(0.8f, targetScale, targetScale);
					auto call2 = CallFunc::create(std::bind(&HudLayer::stopSPCReport, this));
					reportSPCSprite->runAction(newSequence(st, call2));

					auto sk = RepeatForever::create(CCShake::create(0.2f, 4));
					reportSPCSprite->runAction(sk);

					schedule(schedule_selector(HudLayer::updateSPCReprot), 0.2f);
				}
			}
			else
			{
				playSingleKillSound(data.dead);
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
		hideBuffTooltip();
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
	{
		hideBuffTooltip();
		return;
	}

	constexpr float kSlotSize = 32.0f;
	constexpr float kSpacingX = 40.0f;
	constexpr float kSpacingY = 38.0f;
	constexpr int kColsPerRow = 6;
	CCArray *touchItems = CCArray::create();
	bool tooltipStillActive = false;

	for (size_t i = 0; i < buffs.size(); ++i)
	{
		const auto &buff = buffs[i];
		if (buff.key == _buffTooltipKey)
			tooltipStillActive = true;

		const int col = static_cast<int>(i % kColsPerRow);
		const int row = static_cast<int>(i / kColsPerRow);

		auto slotNode = Node::create();
		slotNode->setContentSize(CCSize(kSlotSize, kSlotSize));
		slotNode->setAnchorPoint(Vec2(0.0f, 1.0f));
		slotNode->setPosition(Vec2(col * kSpacingX, -row * kSpacingY));

		// an empty iconFrame means the source has no art: keep the plain dark slot instead of
		// borrowing the player's own skill icon / portrait
		SpriteFrame *iconFrame = !buff.iconFrame.empty() ? getSpriteFrame(buff.iconFrame) : nullptr;
		if (!iconFrame && !buff.iconFrame.empty())
			iconFrame = getSpriteFrame(player->getName() + "_skill1.png");
		if (!iconFrame && !buff.iconFrame.empty())
		{
			const string slainPath = nswos::path("hero/slain/" + player->getName());
			if (FileUtils::sharedFileUtils()->isFileExist(slainPath))
			{
				if (auto tex = TextureCache::sharedTextureCache()->addImage(slainPath.c_str()))
				{
					const CCSize sz = tex->getContentSize();
					iconFrame = SpriteFrame::createWithTexture(tex, CCRect(0, 0, sz.width, sz.height));
				}
			}
		}
		if (!iconFrame && !buff.iconFrame.empty())
		{
			const string fallbackSlain = nswos::path("hero/slain/Naruto");
			if (FileUtils::sharedFileUtils()->isFileExist(fallbackSlain))
			{
				if (auto tex = TextureCache::sharedTextureCache()->addImage(fallbackSlain.c_str()))
				{
					const CCSize sz = tex->getContentSize();
					iconFrame = SpriteFrame::createWithTexture(tex, CCRect(0, 0, sz.width, sz.height));
				}
			}
		}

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
			label->setScale(0.32f);
			label->setPosition(Vec2(kSlotSize * 0.5f, kSlotSize * 0.5f));
			slotNode->addChild(label, 3);

			slotUI.progress = progress;
			slotUI.label = label;
			slotUI.lastSec = sec;
		}

		// Invisible tap target covering the circular buff icon to open/toggle full buff tooltip
		auto hitBox = Sprite::create();
		hitBox->setTextureRect(CCRect(0, 0, kSlotSize + 4.0f, kSlotSize + 4.0f));
		hitBox->setOpacity(0);
		auto hitItem = MenuItemSprite::create(hitBox, nullptr, nullptr, this, menu_selector(HudLayer::onBuffMenuItemTapped));
		hitItem->setTag(static_cast<int>(i));
		hitItem->setAnchorPoint(Vec2(0.0f, 1.0f));
		hitItem->setPosition(Vec2(col * kSpacingX - 2.0f, -row * kSpacingY + 2.0f));
		touchItems->addObject(hitItem);

		_buffSlots.push_back(slotUI);
		_buffContainer->addChild(slotNode);
	}

	if (touchItems->count() > 0)
	{
		auto buffMenu = Menu::createWithArray(touchItems);
		buffMenu->setPosition(Vec2(0.0f, 0.0f));
		_buffContainer->addChild(buffMenu, 10);
	}

	if (!tooltipStillActive && !_buffTooltipKey.empty())
		hideBuffTooltip();
}

void HudLayer::onBuffMenuItemTapped(Ref *sender)
{
	auto *item = dynamic_cast<Node *>(sender);
	auto *gameLayer = getGameLayer();
	auto *player = gameLayer ? gameLayer->currentPlayer : nullptr;
	if (!item || !player)
		return;

	const int idx = item->getTag();
	const auto &buffs = player->getActiveBuffs();
	if (idx >= 0 && idx < static_cast<int>(buffs.size()))
		onBuffSlotTapped(buffs[idx].key);
}

void HudLayer::onBuffSlotTapped(const std::string &key)
{
	auto gameLayer = getGameLayer();
	auto player = gameLayer ? gameLayer->currentPlayer : nullptr;
	if (!player)
	{
		hideBuffTooltip();
		return;
	}

	if (_buffTooltipKey == key && _buffTooltipNode)
	{
		hideBuffTooltip();
		return;
	}

	const auto &buffs = player->getActiveBuffs();
	const ActiveBuff *found = nullptr;
	for (size_t i = 0; i < buffs.size(); ++i)
	{
		if (buffs[i].key == key)
		{
			found = &buffs[i];
			break;
		}
	}
	if (!found)
	{
		hideBuffTooltip();
		return;
	}

	hideBuffTooltip();
	_buffTooltipKey = key;
	_buffTooltipTTL = 4.0f;

	constexpr int kColsPerRow = 6;
	const int rows = static_cast<int>((buffs.size() - 1) / kColsPerRow) + 1;
	// The card hugs its text: header and body are built first, then the panel is sized to
	// the wider of the two (was a fixed 212 wide card for one-word buffs too).
	constexpr float kPad = 11.0f, kMinW = 96.0f, kMaxW = 260.0f;
	const float kBodyScale = nswos::textScale(nswos::kFont, nswos::type::Caption * 1.05f);

	std::string timePart = (found->timed && found->duration > 0.0f)
		? format("{}s", static_cast<int>(ceilf(MAX(0.1f, found->remaining))))
		: "ACTIVE";
	const std::string tagStr = found->shortTag.empty() ? "BUFF+" : found->shortTag;
	_buffTooltipHeader = CCLabelBMFont::create(format("{}  |  {}", tagStr, timePart).c_str(), nswos::kFont);
	_buffTooltipHeader->setAnchorPoint(Vec2(0.0f, 0.5f));
	_buffTooltipHeader->setColor(nswos::kColorCyan);
	_buffTooltipHeader->setScale(nswos::textScale(nswos::kFont, nswos::type::Caption * 1.12f));

	const std::string descStr = found->detail.empty() ? "Active buff effect." : found->detail;
	// measure unwrapped first: a label created with a wrap width may report that width
	_buffTooltipBody = CCLabelBMFont::create(descStr.c_str(), nswos::kFont);
	if (_buffTooltipBody->getContentSize().width * kBodyScale > kMaxW - 2 * kPad)
		_buffTooltipBody = CCLabelBMFont::create(descStr.c_str(), nswos::kFont, (kMaxW - 2 * kPad) / kBodyScale, kCCTextAlignmentLeft);
	_buffTooltipBody->setAnchorPoint(Vec2(0.0f, 1.0f));
	_buffTooltipBody->setColor(nswos::kColorText);
	_buffTooltipBody->setScale(kBodyScale);

	const float headerW = _buffTooltipHeader->getContentSize().width * _buffTooltipHeader->getScale();
	const float bodyW = MIN(_buffTooltipBody->getContentSize().width * kBodyScale, kMaxW - 2 * kPad);
	const float bodyH = _buffTooltipBody->getContentSize().height * kBodyScale;
	const float cardW = clampf(MAX(headerW, bodyW) + 2 * kPad, kMinW, kMaxW);
	const float cardH = MAX(46.0f, 22.0f + bodyH + 7.0f);
	const float cardX = 6.0f;
	const float cardY = winSize.height - (118.0f + rows * 38.0f + 4.0f) - cardH;

	_buffTooltipNode = Node::create();
	_buffTooltipNode->setPosition(Vec2(cardX, cardY));

	if (auto panelBg = nswos::panelSized(cardW, cardH))
	{
		panelBg->setAnchorPoint(Vec2(0.0f, 0.0f));
		panelBg->setPosition(Vec2(0.0f, 0.0f));
		panelBg->setOpacity(238);
		_buffTooltipNode->addChild(panelBg, 0);
	}
	auto divider = LayerColor::create(ccc4(185, 195, 210, 75), cardW - 2 * (kPad - 1.0f), 1.0f);
	divider->setPosition(Vec2(kPad - 1.0f, cardH - 19.0f));
	_buffTooltipNode->addChild(divider, 1);

	_buffTooltipHeader->setPosition(Vec2(kPad, cardH - 11.0f));
	_buffTooltipNode->addChild(_buffTooltipHeader, 2);
	_buffTooltipBody->setPosition(Vec2(kPad, cardH - 22.0f));
	_buffTooltipNode->addChild(_buffTooltipBody, 2);

	addChild(_buffTooltipNode, 455);
}

void HudLayer::hideBuffTooltip()
{
	if (_buffTooltipNode)
	{
		_buffTooltipNode->removeFromParent();
		_buffTooltipNode = nullptr;
	}
	_buffTooltipHeader = nullptr;
	_buffTooltipBody = nullptr;
	_buffTooltipKey.clear();
	_buffTooltipTTL = 0.0f;
}

void HudLayer::updateBuffTimers(float dt)
{
	if (_buffTooltipNode)
	{
		_buffTooltipTTL -= dt;
		if (_buffTooltipTTL <= 0.0f)
			hideBuffTooltip();
	}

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
				if (_buffTooltipHeader && buff.key == _buffTooltipKey)
				{
					const std::string tagStr = buff.shortTag.empty() ? "BUFF+" : buff.shortTag;
					_buffTooltipHeader->setString(format("{} ({}s)", tagStr, sec).c_str());
				}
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
		// keep the banner's normal size (the 152 px width it shrank to) and fade it out right
		// after the shake; it used to snap to 2x (scale 1.0) and sit still for 1.6 s first
		const float w = reportSPCSprite->getContentSize().width;
		reportSPCSprite->setScale(w > 0.0f ? 152.0f / w : 1.0f);
		auto fade = FadeOut::create(0.35f);
		auto call = CallFunc::create(std::bind(&HudLayer::clearSPCReport, this));
		reportSPCSprite->runAction(newSequence(DelayTime::create(0.25f), fade, call));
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
	const bool isVoice = nswos::options::isVoiceEnabled();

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
	closeScoreboardModal();
	getGameLayer()->onPause();
}

void HudLayer::gearButtonClick(Ref *sender)
{
	if (!_isAllButtonLocked)
	{
		closeScoreboardModal();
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
	auto player = getGameLayer() ? getGameLayer()->currentPlayer : nullptr;
	if (!player)
		return false;
	if (s_GameMode == GameMode::Training)
		return true;

	if (!isCKR2)
	{
		if (player->getLV() < 2 && !player->_isCanOugis1)
			return false;
		return player->getCKR() >= 15000;
	}
	else
	{
		if (player->getLV() < 4 && !player->_isCanOugis2)
			return false;
		return player->getCKR2() >= 25000;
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
		// online too: the host and every joiner pause for the same CutIn (OugiStart)
		Ref *pObject;
		CCArray *childArray = getChildren();
		CCARRAY_FOREACH(childArray, pObject)
		{
			Node *object = (Node *)pObject;
			object->pauseSchedulerAndActions();
		}

		ougisLayer = Layer::create();
		const bool isAllySide = (group == getGameLayer()->playerGroup);
		if (auto cutInView = OugisCutInTemplate::create(name, group, isAllySide))
		{
			ougisLayer->addChild(cutInView);
		}

		ougisLayer->setPosition(Vec2(0, 0));
		addChild(ougisLayer, -100);

		auto delay = DelayTime::create(1.0f);
		auto call = CallFunc::create(std::bind(&HudLayer::removeOugis, this));
		ougisLayer->runAction(newSequence(delay, call));
	}
}

void HudLayer::removeOugis()
{
	if (!ougisLayer)
		return;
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
	if (skill4Button) skill4Button->setVisible(isVisable);
	if (skill5Button) skill5Button->setVisible(isVisable);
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

	// update the gear button: head art of the new form, else its avatar
	initGearButton(charName);

	auto cache = SpriteFrameCache::sharedSpriteFrameCache();
	SpriteFrame *frame;

#define updateButtonInfo(index)                                        \
	frame = getSpriteFrame(charName + "_skill" #index ".png");       \
	if (skill##index##Button)                                          \
	{                                                                  \
		if (frame != nullptr)                                          \
		{                                                              \
			skill##index##Button->setDisplayFrame(frame);              \
		}                                                              \
		skill##index##Button->setCD(player->_sAttackCD##index * 1000); \
		skill##index##Button->_isColdChanged = true;                   \
	}

#define updateOugiButtonInfo(index)                              \
	frame = getSpriteFrame(charName + "_skill" #index ".png"); \
	if (skill##index##Button)                                    \
	{                                                            \
		if (frame != nullptr)                                    \
		{                                                        \
			skill##index##Button->setDisplayFrame(frame);        \
		}                                                        \
		skill##index##Button->_isColdChanged = true;             \
	}

	updateButtonInfo(1);
	updateButtonInfo(2);
	updateButtonInfo(3);
	updateOugiButtonInfo(4);
	updateOugiButtonInfo(5);
	updateSpecialSkillButtons();

	// Clear stale locks only when HUD ownership transfers between different units,
	// preserving intentional mode/kit locks (1v1, Lee, Kankuro) and avoiding false flashes.
	const bool ownerChanged = (_skillButtonOwner != nullptr && _skillButtonOwner != player);
	auto *heroPlayer = dynamic_cast<Hero *>(player);
	const bool enableSkill4 = !heroPlayer || heroPlayer->isEnableSkill04();
	const bool enableSkill5 = !heroPlayer || heroPlayer->isEnableSkill05();
	if (skill4Button)
	{
		if (ownerChanged && skill4Button->_isLock && !player->_isOnlySkillLocked && enableSkill4)
			skill4Button->unLock(true);
		skill4Button->resetOugiTransitionState();
		setCKRLose(false);
		skill4Button->syncOugisOverlays();
	}
	if (skill5Button)
	{
		if (ownerChanged && skill5Button->_isLock && !player->_isOnlySkillLocked && enableSkill5)
			skill5Button->unLock(true);
		skill5Button->resetOugiTransitionState();
		setCKRLose(true);
		skill5Button->syncOugisOverlays();
	}
	_skillButtonOwner = player;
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
	if (skill4Button) skill4Button->reset();
	if (skill5Button) skill5Button->reset();
}

void HudLayer::addActionButton(ActionButton *btn)
{
	if (!btn)
		return;
	addChild(btn, 10);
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

	// Positions were saved for the screen width at save time. Buttons on the right half keep
	// their distance to the right edge (screen width changes, e.g. after the fullscreen update).
	// Old saves have no hud_ref_w: the default attack button sits 60 units from the right edge.
	float refW = ud->getFloatForKey("hud_ref_w", -1.0f);
	if (refW <= 0)
	{
		const float natkX = ud->getFloatForKey("hud_natk_x", -1.0f);
		refW = natkX >= 0 ? natkX + 60.0f : winSize.width;
	}
	const float shiftX = winSize.width - refW;

	auto applyBtn = [this, ud, globalScale, refW, shiftX](Node *node, const char *key) {
		if (!node)
			return;
		float x = ud->getFloatForKey(format("hud_{}_x", key).c_str(), -1.0f);
		if (x >= refW / 2)
			x += shiftX;
		float y = ud->getFloatForKey(format("hud_{}_y", key).c_str(), -1.0f);
		if (x >= 0.0f && y >= 0.0f)
			node->setPosition(Vec2(x, y));
		float scale = ud->getFloatForKey(format("hud_{}_s", key).c_str(), globalScale);
		if (scale < 0.5f || scale > 2.0f)
			scale = 1.0f;
		node->setScale(scale);
		// keep buttons clear of the right / bottom edges (saves made before the margin existed)
		if (node != _joyStick)
		{
			const float w = node->getContentSize().width * scale;
			Vec2 p = node->getPosition();
			p.x = MIN(p.x, winSize.width - kHudMarginRight - w);
			p.y = MAX(p.y, kHudMarginBottom);
			node->setPosition(p);
		}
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
	// cooldown marks, ougi lock/progress/blink and gear signs are HudLayer siblings of the
	// buttons: move and rescale them with their buttons
	for (ActionButton *btn : std::initializer_list<ActionButton *>{
			 nAttackButton, skill1Button, skill2Button, skill3Button, skill4Button, skill5Button,
			 item1Button, item2Button, item3Button, item4Button})
		if (btn)
			btn->syncOverlays();
	syncSkillRings();
}

// Black bevel ring over the Kenshin skill icons; follows the button position and scale
void HudLayer::syncSkillRings()
{
	for (auto btn : {skill1Button, skill2Button, skill3Button, skill4Button, skill5Button})
	{
		if (!btn)
			continue;
		auto &ring = _skillRings[btn];
		if (!ring)
		{
			ring = nswos::sprite("hud/skill_ring", 0.30f);
			addChild(ring, 60);
		}
		const auto size = btn->getContentSize();
		ring->setScale(nswos::scale("hud/skill_ring", 0.30f) * btn->getScale() * size.width / 44.0f);
		ring->setPosition(btn->getPosition() + Vec2(size.width * btn->getScale() / 2, size.height * btn->getScale() / 2));
		ring->setVisible(btn->isVisible());
	}
}

bool HudLayer::isManualInputBlocked() const
{
	return _isAllButtonLocked || (getGameLayer() && getGameLayer()->isPlayerManualInputBlocked());
}

void HudLayer::initAutoModeButton()
{
	extern GameMode s_GameMode;
	// Training has no AUTO: the same top-bar button toggles the dummy COM AI instead
	_autoIsComAi = (s_GameMode == GameMode::Training);

	addSingleSprite("UI/auto_btn_off.png", "auto_btn_off.png");
	addSingleSprite("UI/auto_btn_on.png", "auto_btn_on.png");
	addSingleSprite("UI/com_ai_btn_off.png", "com_ai_btn_off.png");
	addSingleSprite("UI/com_ai_btn_on.png", "com_ai_btn_on.png");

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

	const char *offFrame = _autoIsComAi ? "com_ai_btn_off.png" : "auto_btn_off.png";
	auto normalFace = makeFace(offFrame, false);
	auto selectedFace = makeFace(offFrame, true);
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

	if (_autoIsComAi)
	{
		auto training = dynamic_cast<ModeTraining *>(getGameModeHandler());
		updateComAiButtonState(training && training->dummyAIEnabled, false);
	}
	else
		updateAutoButtonState(getGameLayer() && getGameLayer()->isAutoMode(), false);
}

void HudLayer::onAutoModeToggle(Ref *sender)
{
	if (_autoIsComAi)
	{
		onPracticeToggleAI(sender);
		return;
	}
	if (getGameLayer())
		getGameLayer()->toggleAutoMode();
}

void HudLayer::setTopToggleFace(bool enabled)
{
	if (!_autoMenuItem)
		return;
	const char *frameName = _autoIsComAi ? (enabled ? "com_ai_btn_on.png" : "com_ai_btn_off.png")
										 : (enabled ? "auto_btn_on.png" : "auto_btn_off.png");
	auto frame = getSpriteFrame(frameName);
	if (!frame)
		return;
	auto norm = Sprite::createWithSpriteFrame(frame);
	norm->setScale(0.5f);
	auto sel = Sprite::createWithSpriteFrame(frame);
	sel->setScale(0.5f);
	sel->setColor(ccc3(210, 210, 210));
	_autoMenuItem->setNormalImage(norm);
	_autoMenuItem->setSelectedImage(sel);
}

void HudLayer::updateComAiButtonState(bool enabled, bool showBanner)
{
	setTopToggleFace(enabled);
	if (showBanner)
		showTopToggleToast(enabled ? "COM AI: ON" : "COM AI: OFF", enabled);
}

void HudLayer::showTopToggleToast(const char *text, bool enabled)
{
	constexpr int kAutoToastTag = 9411;
	removeChildByTag(kAutoToastTag, true);

	auto toast = CCLabelBMFont::create(text, nswos::kFont);
	toast->setScale(0.46f * nswos::K);
	toast->setColor(enabled ? ccc3(160, 240, 170) : ccc3(235, 195, 120));
	toast->setPosition(Vec2(winSize.width * 0.5f, winSize.height * 0.72f));
	toast->setTag(kAutoToastTag);
	addChild(toast, 5100);
	toast->runAction(newSequence(
		DelayTime::create(0.75f),
		FadeOut::create(0.35f),
		CallFunc::create([toast]() { toast->removeFromParent(); })
	));
}

void HudLayer::updateAutoButtonState(bool enabled, bool showBanner)
{
	if (_autoIsComAi)
		return; // Training: the top-bar button shows COM AI, not AUTO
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
		showTopToggleToast(enabled ? "AUTO MODE: ON" : "AUTO MODE: OFF", enabled);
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

void HudLayer::reduceClosestSkillCD(int ms)
{
	ActionButton *skills[] = { skill1Button, skill2Button, skill3Button };
	ActionButton *best = nullptr;
	uint32_t minRem = UINT32_MAX;
	for (auto *btn : skills)
	{
		if (btn && btn->getTimeCount() > 0 && btn->getTimeCount() < minRem)
		{
			minRem = btn->getTimeCount();
			best = btn;
		}
	}
	if (best)
		best->reduceCooldown(ms);
}

void HudLayer::initPracticeOptionButton()
{
	// Same style as the DETAIL / UNDO buttons of the character select (NswosSelect.textButton):
	// select/button_bg smoke strip at art scale 0.14, brush caption, bleeding off the right edge
	auto normal = nswos::sprite("select/button_bg", 0.14f);
	auto pressed = nswos::sprite("select/button_bg", 0.14f);
	if (!normal || !pressed)
		return;
	pressed->setColor(ccc3(190, 190, 190));
	for (auto spr : {normal, pressed})
	{
		spr->setAnchorPoint(Vec2(0, 0));
		auto label = CCLabelBMFont::create("OPTION", nswos::kFont);
		label->setScale(0.34f * nswos::K / spr->getScale());
		label->setPosition(Vec2(spr->getContentSize().width / 2, spr->getContentSize().height / 2));
		spr->addChild(label);
	}

	optionMenuItem = MenuItemSprite::create(normal, pressed, nullptr, this, menu_selector(HudLayer::gearButtonClick));
	optionMenuItem->setContentSize(normal->boundingBox().size);
	optionMenuItem->setAnchorPoint(Vec2(0.5f, 0.5f));
	optionMenuItem->setPosition(Vec2(0, 0));

	if (optionMenu)
	{
		optionMenu->removeFromParent();
		optionMenu = nullptr;
	}
	optionMenu = Menu::create(optionMenuItem, nullptr);
	optionMenu->setPosition(Vec2(winSize.width - nswos::u(38), winSize.height * 0.52f));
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
	updateComAiButtonState(training->dummyAIEnabled, true);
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

void HudLayer::initSpectatorBanner()
{
	if (_spectatorMenu)
		return;

	constexpr float kPillW = 228.0f;
	constexpr float kPillH = 22.0f;

	auto makePillState = [&](bool pressed) -> Node * {
		auto n = Node::create();
		n->setContentSize(CCSize(kPillW, kPillH));
		if (auto bg = nswos::panelSized(kPillW, kPillH))
		{
			bg->setAnchorPoint(Vec2(0.0f, 0.0f));
			bg->setPosition(Vec2(0.0f, 0.0f));
			bg->setOpacity(pressed ? 245 : 220);
			n->addChild(bg, 0);
		}
		return n;
	};

	auto normal = makePillState(false);
	auto selected = makePillState(true);
	selected->setScale(0.97f);
	_spectatorItem = MenuItemSprite::create(normal, selected, nullptr, this, menu_selector(HudLayer::onSpectatorSwitch));
	if (!_spectatorItem)
		return;
	_spectatorItem->setAnchorPoint(Vec2(0.5f, 0.5f));
	_spectatorItem->setPosition(Vec2(winSize.width * 0.5f, 22.0f));

	_spectatorLabel = CCLabelBMFont::create("", nswos::kFont);
	_spectatorLabel->setScale(nswos::textScale(nswos::kFont, nswos::type::Caption * 1.05f));
	_spectatorLabel->setColor(nswos::kColorCyan);
	_spectatorLabel->setPosition(Vec2(kPillW * 0.5f, kPillH * 0.5f + 0.5f));
	_spectatorItem->addChild(_spectatorLabel, 2);

	_spectatorMenu = Menu::create(_spectatorItem, nullptr);
	_spectatorMenu->setPosition(Vec2(0, 0));
	_spectatorMenu->setTouchPriority(-55);
	_spectatorMenu->setVisible(false);
	addChild(_spectatorMenu, 450);
}

void HudLayer::updateSpectatorBanner()
{
	if (!_spectatorMenu || !_spectatorLabel)
		return;

	auto gl = getGameLayer();
	Hero *target = gl ? gl->_spectateTarget : nullptr;
	if (!target || !gl->currentPlayer || gl->currentPlayer->getState() != State::DEAD ||
		ougisLayer != nullptr || _scoreboardModal != nullptr)
	{
		if (_spectatorMenu->isVisible())
		{
			_spectatorMenu->setVisible(false);
			_lastSpectateHero.clear();
		}
		return;
	}

	int aliveCount = 0;
	for (auto h : gl->_CharacterArray)
	{
		if (!h || h == gl->currentPlayer || h->isClone() || h->isSummon() || h->isKugutsu() || h->isGuardian() ||
			h->getName() == "Dummy" || h->getName() == "Dummy1" || h->getName() == "Dummy2")
			continue;
		if (h->isPlayerOrCom() && h->getGroup() == gl->currentPlayer->getGroup() && h->getState() != State::DEAD)
			aliveCount++;
	}
	const bool multiple = aliveCount > 1;
	const std::string &heroName = target->getName();
	if (!_spectatorMenu->isVisible() || heroName != _lastSpectateHero || multiple != _lastSpectateMultiple)
	{
		_lastSpectateHero = heroName;
		_lastSpectateMultiple = multiple;
		std::string disp = CharacterDisplayMeta::getBaseDisplayName(heroName);
		if (disp.empty())
			disp = heroName;
		_spectatorLabel->setString(multiple
			? format("Spectating: {} | Tap to Switch", disp).c_str()
			: format("Spectating: {}", disp).c_str());
	}
	_spectatorMenu->setVisible(true);
}

void HudLayer::onSpectatorSwitch(Ref *sender)
{
	if (!getGameLayer())
		return;
	nswos::playUiSfx(nswos::UiSfx::Click);
	getGameLayer()->cycleSpectateTarget();
	updateSpectatorBanner();
}

void HudLayer::onScoreboardTapped(Ref *sender)
{
	auto gl = getGameLayer();
	if (!gl || gl->_isPause || gl->_isGear || ougisLayer)
		return;
	nswos::playUiSfx(nswos::UiSfx::Click);
	if (_scoreboardModal)
		closeScoreboardModal();
	else
		openScoreboardModal();
}

namespace
{
// Scoreboard panel geometry, shared by the modal chrome and the rows (proportional to the screen).
// The options/panel art (493x200) is stretched to the frame: a transparent shadow margin and a
// grey bevel take ~22 texels on each side, so everything is laid out inside `in*`.
struct ScoreboardFrame
{
	float w, h, left, bot, top, right;
	float inLeft, inRight, inTop, inBot; // content area inside the bevel
};
ScoreboardFrame scoreboardFrame(const CCSize &win)
{
	ScoreboardFrame f;
	f.w = MIN(win.width * 0.86f, 620.0f);
	f.h = MIN(win.height * 0.86f, 300.0f);
	f.left = (win.width - f.w) * 0.5f;
	f.bot = (win.height - f.h) * 0.5f;
	f.top = f.bot + f.h;
	f.right = f.left + f.w;
	const float sx = f.w / 493.0f, sy = f.h / 200.0f;
	f.inLeft = f.left + 24.0f * sx + 8.0f;
	f.inRight = f.right - 24.0f * sx - 8.0f;
	f.inTop = f.top - 18.0f * sy - 8.0f;
	f.inBot = f.bot + 22.0f * sy + 8.0f;
	return f;
}
} // namespace

void HudLayer::openScoreboardModal()
{
	if (_scoreboardModal || !getGameLayer())
		return;

	_scoreboardModal = Layer::create();
	// above every HUD element (clock, kill/dead counters, shop and AUTO buttons use 5000-5100)
	addChild(_scoreboardModal, 6000);

	// Dimmed backdrop that closes on tap outside the modal panel
	auto dim = LayerColor::create(ccc4(0, 0, 0, 145), winSize.width, winSize.height);
	dim->setPosition(Vec2(0, 0));
	_scoreboardModal->addChild(dim, 0);

	auto outsideItem = MenuItem::create(this, menu_selector(HudLayer::onScoreboardTapped));
	outsideItem->setContentSize(winSize);
	outsideItem->setAnchorPoint(Vec2(0, 0));
	outsideItem->setPosition(Vec2(0, 0));
	auto outsideMenu = Menu::create(outsideItem, nullptr);
	outsideMenu->setPosition(Vec2(0, 0));
	outsideMenu->setTouchPriority(-130);
	_scoreboardModal->addChild(outsideMenu, 1);

	const ScoreboardFrame frame = scoreboardFrame(winSize);
	const float modalW = frame.w;
	const float modalH = frame.h;

	// Absorb taps inside the modal panel so they don't close the dialog or pan the camera
	auto absorbItem = MenuItem::create(nullptr, nullptr);
	absorbItem->setContentSize(CCSize(modalW, modalH));
	absorbItem->setAnchorPoint(Vec2(0.5f, 0.5f));
	absorbItem->setPosition(Vec2(winSize.width * 0.5f, winSize.height * 0.5f));
	auto absorbMenu = Menu::create(absorbItem, nullptr);
	absorbMenu->setPosition(Vec2(0, 0));
	absorbMenu->setTouchPriority(-134);
	_scoreboardModal->addChild(absorbMenu, 2);

	if (auto panelBg = nswos::panelSized(modalW, modalH))
	{
		panelBg->setPosition(Vec2(winSize.width * 0.5f, winSize.height * 0.5f));
		panelBg->setOpacity(242);
		_scoreboardModal->addChild(panelBg, 3);
	}

	constexpr float kCloseSz = 22.0f;
	const float closeX = frame.inRight - kCloseSz * 0.5f + 4.0f;

	const float headerY = frame.inTop - 8.0f;
	auto titleLbl = CCLabelBMFont::create("SCOREBOARD", nswos::kFont);
	titleLbl->setAnchorPoint(Vec2(0.0f, 0.5f));
	titleLbl->setScale(nswos::textScale(nswos::kFont, nswos::type::Body * 1.08f));
	titleLbl->setColor(nswos::kColorWarmGold);
	titleLbl->setPosition(Vec2(frame.inLeft, headerY));
	_scoreboardModal->addChild(titleLbl, 5);

	_scoreboardHeaderScore = CCLabelBMFont::create("", nswos::kFont);
	_scoreboardHeaderScore->setScale(nswos::textScale(nswos::kFont, nswos::type::Body * 1.05f));
	_scoreboardHeaderScore->setColor(nswos::kColorText);
	_scoreboardHeaderScore->setPosition(Vec2(winSize.width * 0.5f, headerY));
	_scoreboardModal->addChild(_scoreboardHeaderScore, 5);

	_scoreboardTitleClock = CCLabelBMFont::create("00:00", nswos::kFont);
	_scoreboardTitleClock->setAnchorPoint(Vec2(1.0f, 0.5f));
	_scoreboardTitleClock->setScale(nswos::textScale(nswos::kFont, nswos::type::Caption * 1.08f));
	_scoreboardTitleClock->setColor(nswos::kColorMuted);
	_scoreboardTitleClock->setPosition(Vec2(closeX - kCloseSz * 0.5f - 8.0f, headerY));
	_scoreboardModal->addChild(_scoreboardTitleClock, 5);

	// close button: NSWOS icon plate tucked cleanly inside the panel's top-right inner bezel
	auto makeCloseFace = [&](bool pressed) -> Node * {
		auto plate = Sprite::create(nswos::path("buttons/icon").c_str());
		if (!plate)
			return Node::create();
		plate->setScaleX(kCloseSz / plate->getContentSize().width);
		plate->setScaleY(kCloseSz / plate->getContentSize().height);
		if (pressed)
			plate->setColor(ccc3(200, 200, 200));
		auto x = CCLabelBMFont::create("X", nswos::kFont);
		x->setColor(pressed ? nswos::kColorText : nswos::kColorWarmGold);
		x->setPosition(Vec2(plate->getContentSize().width * 0.5f, plate->getContentSize().height * 0.5f));
		// the plate is stretched non-uniformly; undo it on the glyph
		x->setScaleX(nswos::textScale(nswos::kFont, nswos::type::Body * 1.0f) / MAX(0.01f, plate->getScaleX()));
		x->setScaleY(nswos::textScale(nswos::kFont, nswos::type::Body * 1.0f) / MAX(0.01f, plate->getScaleY()));
		plate->addChild(x);
		auto holder = Node::create();
		holder->setContentSize(CCSize(kCloseSz, kCloseSz));
		plate->setAnchorPoint(Vec2(0, 0));
		holder->addChild(plate);
		return holder;
	};
	auto closeItem = CCMenuItemSprite::create(makeCloseFace(false), makeCloseFace(true), this,
											  menu_selector(HudLayer::onScoreboardTapped));
	closeItem->setContentSize(CCSize(kCloseSz, kCloseSz));
	closeItem->setAnchorPoint(Vec2(0.5f, 0.5f));
	closeItem->setPosition(Vec2(closeX, headerY));
	auto closeMenu = Menu::create(closeItem, nullptr);
	closeMenu->setPosition(Vec2(0, 0));
	closeMenu->setTouchPriority(-135);
	_scoreboardModal->addChild(closeMenu, 6);

	const float dividerY = headerY - 13.0f;
	auto topDiv = LayerColor::create(ccc4(185, 195, 210, 72), frame.inRight - frame.inLeft, 1.0f);
	topDiv->setPosition(Vec2(frame.inLeft, dividerY));
	_scoreboardModal->addChild(topDiv, 4);

	auto midDiv = LayerColor::create(ccc4(185, 195, 210, 48), 1.0f, (dividerY - 6.0f) - frame.inBot);
	midDiv->setPosition(Vec2(winSize.width * 0.5f, frame.inBot));
	_scoreboardModal->addChild(midDiv, 4);

	_scoreboardRowsLayer = Node::create();
	_scoreboardModal->addChild(_scoreboardRowsLayer, 5);

	rebuildScoreboardRows();
	updateSpectatorBanner();
	schedule(schedule_selector(HudLayer::refreshScoreboardModal), 0.5f);
}

void HudLayer::closeScoreboardModal()
{
	unschedule(schedule_selector(HudLayer::refreshScoreboardModal));
	if (_scoreboardModal)
	{
		_scoreboardModal->removeFromParent();
		_scoreboardModal = nullptr;
	}
	_scoreboardRowsLayer = nullptr;
	_scoreboardTitleClock = nullptr;
	_scoreboardHeaderScore = nullptr;
	updateSpectatorBanner();
}

void HudLayer::refreshScoreboardModal(float dt)
{
	if (!_scoreboardModal)
	{
		unschedule(schedule_selector(HudLayer::refreshScoreboardModal));
		return;
	}
	rebuildScoreboardRows();
}

void HudLayer::rebuildScoreboardRows()
{
	if (!_scoreboardModal || !_scoreboardRowsLayer || !getGameLayer())
		return;
	_scoreboardRowsLayer->removeAllChildren();

	auto gl = getGameLayer();
	if (_scoreboardTitleClock && gameClock)
		_scoreboardTitleClock->setString(gameClock->getString());
	if (_scoreboardHeaderScore && KonoLabel && AkaLabel)
	{
		const bool konohaSide = (gl->playerGroup == Group::Konoha);
		const char *konoStr = konohaSide ? KonoLabel->getString() : AkaLabel->getString();
		const char *akaStr = konohaSide ? AkaLabel->getString() : KonoLabel->getString();
		_scoreboardHeaderScore->setString(
			format("KONOHA {}  -  {} AKATSUKI", konoStr, akaStr).c_str());
	}

	std::vector<Hero *> konoha;
	std::vector<Hero *> akatsuki;
	for (auto hero : gl->_CharacterArray)
	{
		if (!hero || hero->isClone() || hero->isSummon() || hero->isKugutsu() || hero->isGuardian() ||
			hero->getName() == "Dummy" || hero->getName() == "Dummy1" || hero->getName() == "Dummy2")
			continue;
		if (hero->isKonohaGroup())
			konoha.push_back(hero);
		else
			akatsuki.push_back(hero);
	}

	const ScoreboardFrame frame = scoreboardFrame(winSize);
	constexpr float kColGap = 14.0f; // each column keeps half of it from the centre divider
	const float colW = (frame.inRight - frame.inLeft - kColGap) * 0.5f;
	const float contentTop = frame.inTop - 8.0f - 13.0f - 13.0f; // team header line under the title divider
	// rows fill the space down to the inner edge (4 rows max: modes are up to 4 VS 4)
	const float rowGap = 4.0f;
	const float rowsTop = contentTop - 22.0f;
	const float rowH = MIN(46.0f, ((rowsTop - frame.inBot) - 3 * rowGap) / 4.0f);

	auto drawColumn = [&](const std::vector<Hero *> &team, float colLeft, bool isKonoha) {
		auto hdr = CCLabelBMFont::create(isKonoha ? "KONOHA" : "AKATSUKI", nswos::kFont);
		hdr->setAnchorPoint(Vec2(0.0f, 0.5f));
		hdr->setScale(nswos::textScale(nswos::kFont, nswos::type::Caption * 1.1f));
		hdr->setColor(isKonoha ? nswos::kColorCyan : nswos::kCrimson);
		hdr->setPosition(Vec2(colLeft + 4.0f, contentTop));
		_scoreboardRowsLayer->addChild(hdr);

		const float avSz = MIN(rowH - 10.0f, 34.0f);
		const float textLeft = colLeft + 6.0f + avSz + 7.0f;
		const float textMaxW = MAX(40.0f, colW - (textLeft - colLeft) - 6.0f);
		const float statPitch = clampf(textMaxW * 0.16f, 20.0f, 30.0f);
		const float kX = textLeft + 10.0f;
		const float dX = kX + statPitch;
		const float fX = dX + statPitch;

		// column titles sit cleanly over the bottom stat values without crowding the team title
		auto colTitle = [&](const char *text, float x, Vec2 anchor) {
			auto t = CCLabelBMFont::create(text, nswos::kFont);
			t->setAnchorPoint(anchor);
			t->setScale(nswos::textScale(nswos::kFont, nswos::type::Caption * 0.85f));
			t->setColor(nswos::kColorMuted);
			t->setPosition(Vec2(x, contentTop - 11.0f));
			_scoreboardRowsLayer->addChild(t);
		};
		// Stat titles sit on their own line under the team name, so "AKATSUKI" can never
		// touch "K" on any aspect ratio.
		colTitle("K", kX - 2.0f, Vec2(0.5f, 0.5f));
		colTitle("D", dX - 2.0f, Vec2(0.5f, 0.5f));
		colTitle("F", fX - 2.0f, Vec2(0.5f, 0.5f));
		colTitle("ITEMS", colLeft + colW - 6.0f, Vec2(1.0f, 0.5f));

		const float firstRowTop = rowsTop;
		for (size_t i = 0; i < team.size() && i < 4; ++i)
		{
			Hero *hero = team[i];
			const float ryTop = firstRowTop - static_cast<float>(i) * (rowH + rowGap);
			const float ryBot = ryTop - rowH;
			const float ryMid = (ryTop + ryBot) * 0.5f;
			const bool isMe = (hero == gl->currentPlayer);

			auto rowBg = LayerColor::create(
				isMe ? ccc4(28, 42, 60, 195) : ccc4(16, 20, 28, 175),
				colW, rowH);
			rowBg->setPosition(Vec2(colLeft, ryBot));
			_scoreboardRowsLayer->addChild(rowBg, 0);

			// Small portrait icon
			const string smallRel = nswos::path("result/small/" + hero->getName());
			Sprite *avatar = nullptr;
			if (FileUtils::sharedFileUtils()->isFileExist(smallRel))
				avatar = Sprite::create(smallRel.c_str());
			if (!avatar)
				avatar = Sprite::create(nswos::path("result/small/Naruto").c_str());
			if (avatar && avatar->getContentSize().width > 0)
			{
				avatar->setScale(avSz / MAX(avatar->getContentSize().width, avatar->getContentSize().height));
				avatar->setPosition(Vec2(colLeft + 6.0f + avSz * 0.5f, ryMid));
				_scoreboardRowsLayer->addChild(avatar, 1);
			}

			// Top line inside row card: full Hero name + (YOU) / [DEAD], scaled to textMaxW
			std::string disp = CharacterDisplayMeta::getBaseDisplayName(hero->getName());
			if (disp.empty())
				disp = hero->getName();
			if (isMe)
				disp += " (YOU)";
			else if (hero->getState() == State::DEAD)
				disp += " [DEAD]";

			const float yName = ryMid + rowH * 0.21f;
			const float yStat = ryMid - rowH * 0.21f;

			auto nameLbl = CCLabelBMFont::create(disp.c_str(), nswos::kFont);
			nameLbl->setAnchorPoint(Vec2(0.0f, 0.5f));
			const float baseNameScale = nswos::textScale(nswos::kFont, nswos::type::Caption * 0.94f);
			const float rawNameW = MAX(1.0f, nameLbl->getContentSize().width);
			nameLbl->setScale(MIN(baseNameScale, textMaxW / rawNameW));
			nameLbl->setColor(isMe ? nswos::kColorWarmGold : nswos::kColorText);
			nameLbl->setPosition(Vec2(textLeft, yName));
			_scoreboardRowsLayer->addChild(nameLbl, 1);

			// Bottom line inside row card: K, D, F icons + values and bought gear icons
			auto addStat = [&](const char *iconKey, uint32_t val, float xPos) {
				if (auto ic = Sprite::create(nswos::path(iconKey).c_str()))
				{
					if (ic->getContentSize().height > 0)
					{
						ic->setScale(9.5f / ic->getContentSize().height);
						ic->setPosition(Vec2(xPos - 7.0f, yStat));
						_scoreboardRowsLayer->addChild(ic, 1);
					}
				}
				auto valLbl = CCLabelBMFont::create(to_cstr(val), nswos::kFont);
				valLbl->setAnchorPoint(Vec2(0.0f, 0.5f));
				valLbl->setScale(nswos::textScale(nswos::kFont, nswos::type::Caption * 0.90f));
				valLbl->setColor(nswos::kColorText);
				valLbl->setPosition(Vec2(xPos + 0.5f, yStat));
				_scoreboardRowsLayer->addChild(valLbl, 1);
			};
			addStat("result/kill_icon", hero->getKillNum(), kX);
			addStat("result/dead_icon", hero->_deadNum, dX);
			addStat("result/frog_icon", hero->_flogNum, fX);

			// Up to 6 bought gear icons right-aligned on the bottom line
			int gIdx = 0;
			const float gearStartX = colLeft + colW - 11.0f;
			const float availGearW = MAX(24.0f, gearStartX - (fX + 16.0f));
			const float gearStep = MIN(13.5f, availGearW / 6.0f);
			const auto &gears = hero->getGearArray();
			for (auto it = gears.rbegin(); it != gears.rend() && gIdx < 6; ++it, ++gIdx)
			{
				auto gearIcon = Sprite::createWithSpriteFrameName(format("gear_{:02d}.png", (int)(*it)).c_str());
				if (gearIcon && gearIcon->getContentSize().width > 0)
				{
					gearIcon->setScale(11.5f / gearIcon->getContentSize().width);
					gearIcon->setPosition(Vec2(gearStartX - gIdx * gearStep, yStat));
					_scoreboardRowsLayer->addChild(gearIcon, 1);
				}
			}
		}
	};

	drawColumn(konoha, frame.inLeft, true);
	drawColumn(akatsuki, frame.inRight - colW, false);
}
