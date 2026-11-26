#include "GearLayer.h"
#include "UI/NswosTheme.hpp"
#include "GameLayer.h"
#include "HudLayer.h"
#include "Core/Hero.hpp"

/*----------------------
init GearButton ;
----------------------*/

bool GearButton::init(const char *szImage)
{
	RETURN_FALSE_IF(!Sprite::init());

	if (!is_same(szImage, ""))
		initWithSpriteFrameName(szImage);

	setAnchorPoint(Vec2(0, 0));

	return true;
}

void GearButton::onEnter()
{
	Sprite::onEnter();
	Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -1, false);
}

void GearButton::onExit()
{
	Sprite::onExit();
	Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
}

CCRect GearButton::getRect()
{
	CCSize size = getContentSize();
	return CCRect(0, 0, size.width, size.height);
}

bool GearButton::containsTouchLocation(Touch *touch)
{
	return getRect().containsPoint(convertTouchToNodeSpace(touch));
}

void GearButton::setBtnType(GearType type, GearButtonType btnType, bool isBuyed)
{
	_gearType = type;
	_btnType = btnType;

	if (_btnType == GearButtonType::Buy)
	{
		Sprite *gearIcon = Sprite::createWithSpriteFrameName(format("gear_{:02d}.png", (int)_gearType).c_str());
		gearIcon->setPosition(Vec2(20, 30));
		addChild(gearIcon);
	}
	else
	{
		Sprite *gearIcon = Sprite::createWithSpriteFrameName(format("gear_{:02d}.png", (int)_gearType).c_str());
		gearIcon->setScale(0.75f);
		addChild(gearIcon);
	}

	if (isBuyed)
	{
		_isBuyed = true;
		soIcon = Sprite::createWithSpriteFrameName("gear_so.png");
		soIcon->setPosition(Vec2(getContentSize().width / 2, getContentSize().height / 2));
		addChild(soIcon);
	}
}

GearType GearButton::getBtnType()
{
	return _gearType;
}

void GearButton::click()
{
	if (_delegate->currentGear != _gearType && UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
	}

	if (_btnType == GearButtonType::Sell)
	{
		// Player tapped an equipped gear: sell and refund!
		if (getGameLayer() && getGameLayer()->currentPlayer && getGameLayer()->currentPlayer->removeGear(_gearType, true))
		{
			if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
			{
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
			}
			_delegate->updatePlayerGear();
			return;
		}
	}

	if (!_isBuyed)
	{
		_delegate->currentGear = _gearType;
	}

	auto frame = getSpriteFrame("gearDetail_{:02d}.png", (int)_gearType);
	_delegate->gearDetail->setDisplayFrame(frame);
	_delegate->updateGearDetail(_gearType);
}

bool GearButton::ccTouchBegan(Touch *touch, Event *event)
{
	// touch area
	if (!containsTouchLocation(touch) || soIcon)
	{
		return false;
	}
	else
	{
		_touchStart = touch->getLocation();
		_touchMoved = false;
		return true;
	}
}

void GearButton::ccTouchMoved(Touch *touch, Event *event)
{
	if (_touchStart.getDistance(touch->getLocation()) > 8.0f)
	{
		_touchMoved = true;
	}
}

void GearButton::ccTouchEnded(Touch *touch, Event *event)
{
	if (!_touchMoved)
	{
		click();
	}
}

void GearButton::playSound()
{
}

GearButton *GearButton::create(const char *szImage)
{
	GearButton *mb = new GearButton();
	if (mb && mb->init(szImage))
	{
		mb->autorelease();
		return mb;
	}
	else
	{
		delete mb;
		return nullptr;
	}
}

bool ScrewLayer::init()
{
	RETURN_FALSE_IF(!Layer::init());

	return true;
}

void ScrewLayer::onEnter()
{
	Layer::onEnter();
	Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, 0, true);
}

void ScrewLayer::onExit()
{
	Layer::onExit();
	Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
}

bool ScrewLayer::ccTouchBegan(Touch *touch, Event *event)
{
	prePosY = 0;
	return true;
}

void ScrewLayer::ccTouchMoved(Touch *touch, Event *event)
{
	// touch area
	Vec2 curPoint = touch->getLocation();
	if (prePosY == 0)
	{
		prePosY = curPoint.y;
	}
	else
	{
		float distanceY = curPoint.y - prePosY;
		if (getPositionY() < totalRow * 74 || distanceY < 0)
		{
			setPositionY(getPositionY() + distanceY);
		}

		if ((screwBar->getPositionY() > 90 || distanceY < 0) && screwBar->getPositionY() <= 122)
		{
			screwBar->setPositionY(screwBar->getPositionY() - distanceY);
		}

		if (screwBar->getPositionY() > 122)
		{
			screwBar->setPositionY(122);
		}

		if (screwBar->getPositionY() < 90)
		{
			screwBar->setPositionY(90);
		}

		prePosY = curPoint.y;
	}
};

void ScrewLayer::ccTouchEnded(Touch *touch, Event *event)
{
	prePosY = 0;
	// CCLOG("%f",getPositionY());
	// CCLOG("Height:%f",getContentSize().height);

	if (getPositionY() > totalRow * 74 - 74)
	{
		setPositionY(totalRow * 65);
	}

	if (getPositionY() < 76)
	{
		setPositionY(76);
	}

	if (screwBar->getPositionY() > 122)
	{
		screwBar->setPositionY(122);
	}

	if (screwBar->getPositionY() < 90)
	{
		screwBar->setPositionY(90);
	}
}

GearLayer::GearLayer()
{
}

GearLayer::~GearLayer()
{
	getGameLayer()->_isGear = false;
}

bool GearLayer::init(RenderTexture *snapshoot)
{
	nswos::overrideFrames(); // NSWOS art for this screen's BlackSoul frames
	RETURN_FALSE_IF(!Layer::init());

	SimpleAudioEngine::sharedEngine()->stopAllEffects();

	Texture2D *bgTexture = snapshoot->getSprite()->getTexture();
	Sprite *bg = Sprite::createWithTexture(bgTexture);
	bg->setAnchorPoint(Vec2(0, 0));
	bg->setFlipY(true);
	addChild(bg, 0);

	Layer *blend = LayerColor::create(ccc4(0, 0, 0, 150), winSize.width, winSize.height);
	addChild(blend, 1);

	Layer *gears_layer = Layer::create();

	gears_bg = Sprite::createWithSpriteFrameName("gears_bg.png");
	gears_bg->setPosition(Vec2(winSize.width / 2, winSize.height / 2 - 12));
	// the NSWOS panel has a solid frame: widen it so the gear list sits inside the frame
	gears_bg->setScaleX(1.08f);
	gears_bg->setScaleY(1.04f);
	gears_layer->addChild(gears_bg, 1);

	coinLabel = CCLabelBMFont::create("0", Fonts::Arial);
	coinLabel->setAnchorPoint(Vec2(0, 0));
	coinLabel->setPosition(Vec2(gears_bg->getPositionX() + 2, 58));
	gears_layer->addChild(coinLabel, 2);

	addChild(gears_layer, 10);

	ClippingNode *clipper = ClippingNode::create();
	Node *stencil = Sprite::createWithSpriteFrameName("screwMask.png");
	stencil->setAnchorPoint(Vec2(0, 0));
	clipper->setStencil(stencil);

	_screwLayer = ScrewLayer::create();
	_screwLayer->setAnchorPoint(Vec2(0, 0));
	_screwLayer->setPositionY(76);
	_screwLayer->gearNum = 12;

	for (int g = 9; g <= 11; ++g)
	{
		if (!getSpriteFrame("gear_{:02d}.png", g))
		{
			addSingleSprite(format("Gears/gear_{:02d}.png", g), format("gear_{:02d}.png", g));
			addSingleSprite(format("Gears/gearDetail_{:02d}.png", g), format("gearDetail_{:02d}.png", g));
		}
	}

	_screwLayer->screwBar = Sprite::createWithSpriteFrameName("screwBar.png");
	_screwLayer->screwBar->setAnchorPoint(Vec2(0.5f, 0));
	_screwLayer->screwBar->setPosition(Vec2(gears_bg->getPositionX() + 25, 126));
	addChild(_screwLayer->screwBar, 600);

	gearDetail = Sprite::createWithSpriteFrameName("gearDetail_00.png");
	gearDetail->setAnchorPoint(Vec2(0.5f, 1));
	gearDetail->setPosition(Vec2(gears_bg->getPositionX() + gears_bg->getContentSize().width / 2 - 54, 210));
	gearDetail->setVisible(false);
	addChild(gearDetail, 600);

	float detailCenterX = gears_bg->getPositionX() + gears_bg->getContentSize().width / 2 - 54;
	gearTitleLabel = CCLabelTTF::create("", "Arial", 18, CCSize(148, 0), kCCTextAlignmentCenter);
	gearTitleLabel->setColor(ccc3(255, 216, 96));
	gearTitleLabel->setScale(0.48f);
	gearTitleLabel->setAnchorPoint(Vec2(0.5f, 1));
	gearTitleLabel->setPosition(Vec2(detailCenterX, 214));
	addChild(gearTitleLabel, 601);

	gearDescLabel = CCLabelTTF::create("", "Arial", 16, CCSize(152, 0), kCCTextAlignmentLeft);
	gearDescLabel->setColor(ccc3(240, 240, 240));
	gearDescLabel->setScale(0.45f);
	gearDescLabel->setAnchorPoint(Vec2(0.5f, 1));
	gearDescLabel->setPosition(Vec2(detailCenterX, 194));
	addChild(gearDescLabel, 601);

	updateGearDetail(GearType::Gear00);

	MenuItem *buy_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("gearBuy_btn.png"),
											   Sprite::createWithSpriteFrameName("gearBuy_btn2.png"), this, menu_selector(GearLayer::onGearBuy));
	Menu *gearMenu = Menu::create(buy_btn, nullptr);
	gearMenu->setPosition(Vec2(gears_bg->getPositionX() + 78, 65));
	addChild(gearMenu, 600);
	clipper->setPosition(Vec2(gears_bg->getPositionX() - gears_bg->getContentSize().width / 2 + 4, 85));
	clipper->addChild(_screwLayer);
	addChild(clipper, 600);

	MenuItem *btm_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("close_btn1.png"),
											   Sprite::createWithSpriteFrameName("close_btn2.png"), this, menu_selector(GearLayer::onResume));
	Menu *overMenu = Menu::create(btm_btn, nullptr);
	overMenu->setPosition(Vec2(winSize.width / 2 + gears_bg->getContentSize().width / 2 - 12, winSize.height / 2 + gears_bg->getContentSize().height / 2 - 20));
	addChild(overMenu, 600);

	return true;
}

void GearLayer::confirmPurchase()
{
	// this function for keyboard buy event
	onGearBuy(nullptr);
	// refresh HUB
	getGameLayer()->getHudLayer()->updateGears();
}

void GearLayer::onResume(Ref *sender)
{
	getGameLayer()->getHudLayer()->updateGears();
	Director::sharedDirector()->popScene();

	getGameLayer()->_isGear = false;
}

void GearLayer::onGearBuy(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
	}

	if (getGameLayer()->currentPlayer->setGear(currentGear))
	{
		updatePlayerGear();
	}
}

void GearLayer::updatePlayerGear()
{
	if (currentGear_layer != nullptr)
	{
		currentGear_layer->removeFromParent();
		currentGear_layer = nullptr;
	}

	if (getGameLayer()->currentPlayer->getGearArray().size() > 0)
	{
		currentGear_layer = Layer::create();
		currentGear_layer->setAnchorPoint(Vec2(0, 0));
		int i = 0;
		for (auto gear : getGameLayer()->currentPlayer->getGearArray())
		{
			GearButton *btn = GearButton::create("");
			btn->setBtnType(gear, GearButtonType::Sell, false);
			btn->setPositionX(13 + i * 34);
			btn->setDelegate(this);
			currentGear_layer->addChild(btn);
			i++;
		}
		currentGear_layer->setPosition(Vec2(gears_bg->getPositionX() - gears_bg->getContentSize().width / 2 + 8, 64));
		addChild(currentGear_layer, 800);
	}

	coinLabel->setString(to_cstr(getGameLayer()->currentPlayer->getCoin()));
	updateGearList();
}

void GearLayer::updateGearList()
{
	auto &gearBtns = _screwLayer->getGearBtnArray();
	if (!gearBtns.empty())
	{
		for (auto btn : gearBtns)
			btn->removeFromParent();
		gearBtns.clear();
	}

	currentGear = GearType::None;
	_screwLayer->totalRow = 4;
	for (uint8_t i = 0; i < _screwLayer->gearNum; i++)
	{
		int row = floor(i / 3.0f);
		int column = abs(3 * row - i);

		GearButton *btn;
		if (column >= 1)
		{
			btn = GearButton::create("value_1000.png");
		}
		else
		{
			btn = GearButton::create("value_500.png");
		}

		bool isBuyed = false;
		for (auto gear : getGameLayer()->currentPlayer->getGearArray())
		{
			if (static_cast<uint32_t>(gear) == i)
				isBuyed = true;
		}

		if (currentGear == GearType::None && !isBuyed)
		{
			currentGear = GearType(i);
			auto frame = getSpriteFrame("gearDetail_{:02d}.png", i);
			gearDetail->setDisplayFrame(frame);
			updateGearDetail(currentGear);
		}

		btn->setPosition(Vec2(6 + column * 46, -row * 60));
		btn->setAnchorPoint(Vec2(0, 0));
		btn->setBtnType(GearType(i), GearButtonType::Buy, isBuyed);
		btn->setDelegate(this);

		gearBtns.push_back(btn);
		_screwLayer->addChild(btn);
	}
	if (currentGear == GearType::None)
	{
		updateGearDetail(GearType::None);
	}
}

void GearLayer::updateGearDetail(GearType type)
{
	if (!gearTitleLabel || !gearDescLabel)
		return;

	static const char *kGearTitles[] = {
		"Ninja Boots",
		"Chakra Wristband",
		"Chakra Shuriken",
		"Kunai Trap",
		"Soldier Pill",
		"Ninjutsu Manual",
		"Substitution Log",
		"Special Riceball",
		"Chain Armor",
		"Akatsuki Cloak",
		"Flying Raijin Kunai",
		"Sage Scroll"
	};
	static const char *kGearDescs[] = {
		"Active (500): Boosts move speed and turns invisible for 3s.",
		"Passive (1000): Grants +25% bonus Chakra gain from all sources.",
		"Passive (1000): Hits on enemies or guardians grant +15% Chakra.",
		"Active (500): Places a hidden trap that knocks down & damages foes.",
		"Passive (1000): Normal attacks pierce DEF and deal +160 DMG.",
		"Passive (1000): Reduces skill CD by 5s & boosts crit rate/DMG.",
		"Active (500): Instantly escapes hitstun & stealths for 1.5s.",
		"Passive (1000): Increases Ramen heal to 3000 HP & cuts CD to 3s.",
		"Passive (1000): Grants +6000 Max HP & reduces damage taken by 25%.",
		"Passive (500): Grants +4000 Max HP & +1500 Ramen heal bonus.",
		"Passive (1000): Grants +40 Move Speed & +120 Normal Attack DMG.",
		"Passive (1000): Grants +200 Skill 1-3 DMG & +15% Chakra gain."
	};

	int idx = static_cast<int>(type);
	if (idx >= 0 && idx < 12)
	{
		gearTitleLabel->setString(kGearTitles[idx]);
		gearDescLabel->setString(kGearDescs[idx]);
	}
	else
	{
		gearTitleLabel->setString("All Sold Out");
		gearDescLabel->setString("You already own all gears in this battle.");
	}
}

GearLayer *GearLayer::create(RenderTexture *snapshoot)
{
	GearLayer *grl = new GearLayer();
	if (grl && grl->init(snapshoot))
	{
		grl->autorelease();
		return grl;
	}
	else
	{
		delete grl;
		return nullptr;
	}
}
