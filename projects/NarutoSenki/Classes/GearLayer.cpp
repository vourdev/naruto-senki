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
	soIcon = nullptr;

	// NSWOS gear cell (same art as the Training popup): slot, icon, price under the slot
	setContentSize(CCSize(GearLayer::kCellW, GearLayer::kCellH));
	auto slot = Sprite::create("UI/Training/gearbg.png");
	if (slot)
	{
		slot->setScaleX(GearLayer::kCellW / slot->getContentSize().width);
		slot->setScaleY(GearLayer::kCellH / slot->getContentSize().height);
		slot->setAnchorPoint(Vec2(0, 0));
		addChild(slot, 0);
	}
	if (auto icon = Sprite::createWithSpriteFrameName(format("gear_{:02d}.png", (int)_gearType).c_str()))
	{
		icon->setScale((GearLayer::kCellH - 8) / MAX(icon->getContentSize().width, icon->getContentSize().height));
		icon->setPosition(Vec2(GearLayer::kCellW / 2, GearLayer::kCellH / 2));
		addChild(icon, 1);
	}

	if (_btnType == GearButtonType::Buy)
	{
		auto price = CCLabelBMFont::create(to_cstr(GearLayer::priceOf(_gearType)), nswos::kFont);
		price->setScale(nswos::textScale(nswos::kFont, nswos::type::Caption));
		price->setColor(nswos::kColorWarmGold);
		price->setPosition(Vec2(GearLayer::kCellW / 2, -6));
		addChild(price, 2);
	}

	if (isBuyed)
	{
		_isBuyed = true;
		// owned: dimmed cell with an OWNED tag (soIcon also blocks touches, see ccTouchBegan)
		soIcon = Sprite::create();
		soIcon->setContentSize(getContentSize());
		auto shade = LayerColor::create(ccc4(0, 0, 0, 150), GearLayer::kCellW, GearLayer::kCellH);
		soIcon->addChild(shade);
		auto tag = CCLabelBMFont::create("OWNED", nswos::kFont);
		tag->setScale(nswos::textScale(nswos::kFont, nswos::type::Caption));
		tag->setColor(nswos::kColorSuccess);
		tag->setPosition(Vec2(GearLayer::kCellW / 2, GearLayer::kCellH / 2));
		soIcon->addChild(tag);
		soIcon->setAnchorPoint(Vec2(0, 0));
		addChild(soIcon, 3);
	}
}

GearType GearButton::getBtnType()
{
	return _gearType;
}

void GearButton::click()
{
	if (_delegate->currentGear != _gearType)
	{
		nswos::playUiSfx(nswos::UiSfx::Click);
	}

	if (_btnType == GearButtonType::Sell)
	{
		// Player tapped an equipped gear: sell and refund!
		if (getGameLayer() && getGameLayer()->currentPlayer && getGameLayer()->currentPlayer->removeGear(_gearType, true))
		{
			nswos::playUiSfx(nswos::UiSfx::Confirm);
			_delegate->updatePlayerGear();
			return;
		}
	}

	if (!_isBuyed)
	{
		_delegate->currentGear = _gearType;
	}

	_delegate->updateGearDetail(_gearType);
	_delegate->highlight(this);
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
	if (_screwLayer)
		_screwLayer->release();
	getGameLayer()->_isGear = false;
}

int GearLayer::priceOf(GearType type)
{
	// active gears (first of each row of three) cost 500, passive ones 1000 (CharacterBase::setGear)
	return (static_cast<int>(type) % 3 == 0) ? 500 : 1000;
}

bool GearLayer::init(RenderTexture *snapshoot)
{
	nswos::overrideFrames(); // NSWOS art for this screen's BlackSoul frames
	RETURN_FALSE_IF(!Layer::init());

	SimpleAudioEngine::sharedEngine()->stopAllEffects();
	nswos::playUiSfx(nswos::UiSfx::PopupOpen);

	Texture2D *bgTexture = snapshoot->getSprite()->getTexture();
	Sprite *bg = Sprite::createWithTexture(bgTexture);
	bg->setAnchorPoint(Vec2(0, 0));
	bg->setFlipY(true);
	addChild(bg, 0);

	addChild(LayerColor::create(ccc4(0, 0, 0, 160), winSize.width, winSize.height), 1);

	for (int g = 9; g <= 11; ++g)
	{
		if (!getSpriteFrame("gear_{:02d}.png", g))
		{
			addSingleSprite(format("Gears/gear_{:02d}.png", g), format("gear_{:02d}.png", g));
			addSingleSprite(format("Gears/gearDetail_{:02d}.png", g), format("gearDetail_{:02d}.png", g));
		}
	}

	// NSWOS shop panel: [grid 4x3 | detail], equipped slots along the bottom
	const float cx = winSize.width / 2, cy = winSize.height / 2;
	const float pw = 470, ph = 296;
	_panelOrigin = Vec2(cx - pw / 2, cy - ph / 2);
	gears_bg = nswos::panelSized(pw, ph);
	gears_bg->setPosition(Vec2(cx, cy));
	addChild(gears_bg, 2);

	auto title = CCLabelBMFont::create("NINJA GEAR", nswos::kFont);
	title->setScale(nswos::textScale(nswos::kFont, nswos::type::Title));
	title->setAnchorPoint(Vec2(0, 0.5f));
	title->setPosition(_panelOrigin + Vec2(20, ph - 22));
	addChild(title, 5);

	coinLabel = CCLabelBMFont::create("0", nswos::kFont);
	coinLabel->setScale(nswos::textScale(nswos::kFont, nswos::type::Heading));
	coinLabel->setColor(nswos::kColorWarmGold);
	coinLabel->setAnchorPoint(Vec2(1, 0.5f));
	coinLabel->setPosition(_panelOrigin + Vec2(pw - 52, ph - 22));
	addChild(coinLabel, 5);
	auto goldTag = CCLabelBMFont::create("GOLD", nswos::kFont);
	goldTag->setScale(nswos::textScale(nswos::kFont, nswos::type::Caption));
	goldTag->setColor(nswos::kColorMuted);
	goldTag->setAnchorPoint(Vec2(1, 0.5f));
	goldTag->setPosition(coinLabel->getPosition() + Vec2(-70, 0));
	addChild(goldTag, 5);
	_goldTag = goldTag;

	auto closeBtn = nswos::makeButton("X", nswos::ButtonVariant::Icon, 26.0f, 24.0f, this, menu_selector(GearLayer::onResume));
	closeBtn->setPosition(_panelOrigin + Vec2(pw - 24, ph - 22));

	auto divider = LayerColor::create(ccc4(192, 139, 86, 150), 1.5f, ph - 64);
	divider->setPosition(_panelOrigin + Vec2(kGridX + 4 * kPitchX + 8, 20));
	addChild(divider, 4);

	// detail column
	const float detailX = kGridX + 4 * kPitchX + 20;
	const float detailW = pw - detailX - 18;
	_detailCenterX = _panelOrigin.x + detailX + detailW / 2;
	gearTitleLabel = CCLabelBMFont::create("", nswos::kFont, detailW, kCCTextAlignmentCenter);
	gearTitleLabel->setColor(nswos::kColorWarmGold);
	gearTitleLabel->setScale(nswos::textScale(nswos::kFont, nswos::type::Heading));
	gearTitleLabel->setAnchorPoint(Vec2(0.5f, 1));
	gearTitleLabel->setPosition(Vec2(_detailCenterX, _panelOrigin.y + ph - 48));
	addChild(gearTitleLabel, 5);

	gearTagLabel = CCLabelBMFont::create("", nswos::kFont);
	gearTagLabel->setScale(nswos::textScale(nswos::kFont, nswos::type::Caption));
	gearTagLabel->setPosition(Vec2(_detailCenterX, _panelOrigin.y + ph - 72));
	addChild(gearTagLabel, 5);

	gearDescLabel = CCLabelBMFont::create("", nswos::kFontSerif, detailW, kCCTextAlignmentCenter);
	gearDescLabel->setColor(nswos::kColorText);
	gearDescLabel->setScale(nswos::textScale(nswos::kFontSerif, nswos::type::Body));
	gearDescLabel->setAnchorPoint(Vec2(0.5f, 1));
	gearDescLabel->setPosition(Vec2(_detailCenterX, _panelOrigin.y + ph - 86));
	addChild(gearDescLabel, 5);

	auto buyBtn = nswos::makeButton("BUY", nswos::ButtonVariant::Primary, 120.0f, 28.0f, this, menu_selector(GearLayer::onGearBuy));
	buyBtn->setPosition(Vec2(_detailCenterX, _panelOrigin.y + kEquipY + 14));
	auto menu = Menu::create(buyBtn, closeBtn, nullptr);
	menu->setPosition(Vec2(0, 0));
	addChild(menu, 6);

	// equipped row (tap to sell)
	auto equipped = CCLabelBMFont::create("EQUIPPED  (tap to sell)", nswos::kFont);
	equipped->setScale(nswos::textScale(nswos::kFont, nswos::type::Caption));
	equipped->setColor(nswos::kColorMuted);
	equipped->setAnchorPoint(Vec2(0, 0.5f));
	equipped->setPosition(_panelOrigin + Vec2(kGridX, kEquipY + kCellH + 10));
	addChild(equipped, 5);
	for (int i = 0; i < 3; i++)
	{
		auto slot = Sprite::create("UI/Training/gearbg.png");
		if (!slot)
			continue;
		slot->setScaleX(kCellW / slot->getContentSize().width);
		slot->setScaleY(kCellH / slot->getContentSize().height);
		slot->setAnchorPoint(Vec2(0, 0));
		slot->setOpacity(150);
		slot->setPosition(_panelOrigin + Vec2(kGridX + i * kPitchX, kEquipY));
		addChild(slot, 5);
	}

	_selection = Sprite::create("UI/Training/gear_border_selected.png");
	if (!_selection)
		_selection = Sprite::create("UI/Training/gear_border_orange.png");
	_selection->setAnchorPoint(Vec2(0, 0));
	_selection->setScaleX((kCellW + 4) / _selection->getContentSize().width);
	_selection->setScaleY((kCellH + 4) / _selection->getContentSize().height);
	_selection->runAction(RepeatForever::create(newSequence(FadeTo::create(0.45f, 120), FadeTo::create(0.45f, 255))));
	addChild(_selection, 8);

	// kept for the ScrewLayer API (button list); the grid no longer scrolls
	_screwLayer = ScrewLayer::create();
	_screwLayer->gearNum = 12;
	_screwLayer->screwBar = nullptr;
	_screwLayer->retain();

	gearDetail = nullptr;
	updatePlayerGear();
	return true;
}

void GearLayer::highlight(GearButton *btn)
{
	if (!_selection || !btn)
		return;
	_selection->setVisible(true);
	_selection->setPosition(btn->getPosition() + Vec2(-2, -2));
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
	nswos::playUiSfx(nswos::UiSfx::PopupClose);
	getGameLayer()->getHudLayer()->updateGears();
	Director::sharedDirector()->popScene();

	getGameLayer()->_isGear = false;
}

void GearLayer::onGearBuy(Ref *sender)
{
	if (getGameLayer()->currentPlayer->setGear(currentGear))
	{
		nswos::playUiSfx(nswos::UiSfx::Confirm);
		updatePlayerGear();
	}
	else
	{
		nswos::playUiSfx(nswos::UiSfx::Error);
		gearTagLabel->stopAllActions();
		gearTagLabel->setString(getGameLayer()->currentPlayer->getGearArray().size() >= 3 ? "GEAR SLOTS FULL" : "NOT ENOUGH GOLD");
		gearTagLabel->setColor(ccc3(255, 110, 100));
	}
}

void GearLayer::updatePlayerGear()
{
	if (currentGear_layer != nullptr)
	{
		currentGear_layer->removeFromParent();
		currentGear_layer = nullptr;
	}

	currentGear_layer = Layer::create();
	int i = 0;
	for (auto gear : getGameLayer()->currentPlayer->getGearArray())
	{
		GearButton *btn = GearButton::create("");
		btn->setBtnType(gear, GearButtonType::Sell, false);
		btn->setPosition(_panelOrigin + Vec2(kGridX + i * kPitchX, kEquipY));
		btn->setDelegate(this);
		currentGear_layer->addChild(btn);
		i++;
	}
	addChild(currentGear_layer, 7);

	coinLabel->setString(to_cstr(getGameLayer()->currentPlayer->getCoin()));
	_goldTag->setPosition(coinLabel->getPosition() + Vec2(-coinLabel->boundingBox().size.width - 6, 0));
	updateGearList();
}

void GearLayer::updateGearList()
{
	auto &gearBtns = _screwLayer->getGearBtnArray();
	for (auto btn : gearBtns)
		btn->removeFromParent();
	gearBtns.clear();

	currentGear = GearType::None;
	GearButton *first = nullptr;
	for (uint8_t i = 0; i < _screwLayer->gearNum; i++)
	{
		const int row = i / 4, column = i % 4;

		bool isBuyed = false;
		for (auto gear : getGameLayer()->currentPlayer->getGearArray())
		{
			if (static_cast<uint32_t>(gear) == i)
				isBuyed = true;
		}

		GearButton *btn = GearButton::create("");
		btn->setBtnType(GearType(i), GearButtonType::Buy, isBuyed);
		btn->setDelegate(this);
		btn->setPosition(_panelOrigin + Vec2(kGridX + column * kPitchX, kGridTop - row * kPitchY));
		addChild(btn, 6);
		gearBtns.push_back(btn);

		if (!first && !isBuyed)
		{
			first = btn;
			currentGear = GearType(i);
		}
	}

	updateGearDetail(currentGear);
	if (first)
		highlight(first);
	else if (_selection)
		_selection->setVisible(false);
}

void GearLayer::updateGearDetail(GearType type)
{
	if (!gearTitleLabel || !gearDescLabel || !gearTagLabel)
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
		string desc = kGearDescs[idx];
		const auto colon = desc.find("): ");
		const bool active = desc.rfind("Active", 0) == 0;
		gearTitleLabel->setString(kGearTitles[idx]);
		gearDescLabel->setString(colon != string::npos ? desc.substr(colon + 3).c_str() : desc.c_str());
		gearTagLabel->setString(format("{}  -  {} GOLD", active ? "ACTIVE" : "PASSIVE", priceOf(type)).c_str());
		gearTagLabel->setColor(active ? nswos::kColorCyan : nswos::kColorSuccess);
	}
	else
	{
		gearTitleLabel->setString("All Sold Out");
		gearDescLabel->setString("You already own all gears in this battle.");
		gearTagLabel->setString("");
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
