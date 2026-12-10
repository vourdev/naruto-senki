#include "GearLayer.h"
#include "UI/NswosTheme.hpp"
#include "GameLayer.h"
#include "HudLayer.h"
#include "Core/Hero.hpp"

namespace
{
// Online shop overlay: swallows touches that would reach the HUD controls under it.
class ShopTouchBlocker : public Layer
{
public:
	CREATE_FUNC(ShopTouchBlocker);
	void onEnter() override
	{
		Layer::onEnter();
		Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -60, true);
	}
	void onExit() override
	{
		Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
		Layer::onExit();
	}
	bool ccTouchBegan(Touch *, Event *) override { return isVisible(); }
};
} // namespace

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
	// online the shop is an overlay over the live HUD (see GameLayer::onGear): stay above the
	// overlay's touch blocker (-60) and the HUD controls (-50)
	const bool overlay = getGameLayer() && getGameLayer()->isOnlineGame();
	Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, overlay ? -72 : -1, false);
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

	// Round gear icon (price baked into the art), drawn at the size of the list cell
	const float d = (_btnType == GearButtonType::Buy) ? GearLayer::kIconD : GearLayer::kEquipD;
	setContentSize(CCSize(d, d));
	auto key = format("shop/gear_{:02d}", (int)_gearType);
	if (auto icon = Sprite::create(nswos::path(key).c_str()))
	{
		icon->setScale(d / icon->getContentSize().width);
		icon->setPosition(Vec2(d / 2, d / 2));
		addChild(icon, 1);
		_icon = icon;
	}

	if (isBuyed)
	{
		_isBuyed = true;
		// owned: dimmed icon with an OWNED tag (soIcon also blocks touches, see ccTouchBegan)
		if (_icon)
			_icon->setColor(ccc3(110, 110, 110));
		soIcon = Sprite::create();
		auto tag = CCLabelBMFont::create("OWNED", nswos::kFont);
		tag->setScale(nswos::textScale(nswos::kFont, nswos::type::Caption));
		tag->setColor(nswos::kColorSuccess);
		tag->setPosition(Vec2(d / 2, d / 2));
		soIcon->addChild(tag);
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
		auto *gl = getGameLayer();
		if (gl && gl->isOnlineGame() && !gl->isOnlineHost())
		{
			if (gl->tryOnlineGearSell(_gearType))
				nswos::playUiSfx(nswos::UiSfx::Confirm);
			return;
		}
		if (gl && gl->currentPlayer && gl->currentPlayer->removeGear(_gearType, true))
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
	if (_btnType == GearButtonType::Buy)
		_delegate->highlight(this);
}

bool GearButton::ccTouchBegan(Touch *touch, Event *event)
{
	// touch area (list cells only react inside the visible part of the scrolling list)
	if (!containsTouchLocation(touch) || soIcon ||
		(_btnType == GearButtonType::Buy && _delegate && !_delegate->isInList(touch->getLocation())))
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
	prePosY = 0;
	return true;
}

void ScrewLayer::onEnter()
{
	Layer::onEnter();
	const bool overlay = getGameLayer() && getGameLayer()->isOnlineGame();
	Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, overlay ? -71 : 0, false);
}

void ScrewLayer::onExit()
{
	Layer::onExit();
	Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
}

bool ScrewLayer::ccTouchBegan(Touch *touch, Event *event)
{
	if (!_delegate || !_delegate->isInList(touch->getLocation()))
		return false;
	prePosY = touch->getLocation().y;
	return true;
}

void ScrewLayer::ccTouchMoved(Touch *touch, Event *event)
{
	const float y = touch->getLocation().y;
	setPositionY(MAX(minY, MIN(maxY, getPositionY() + y - prePosY)));
	prePosY = y;
}

void ScrewLayer::ccTouchEnded(Touch *touch, Event *event)
{
	prePosY = 0;
}

GearLayer::GearLayer()
{
}

GearLayer::~GearLayer()
{
	// _screwLayer is owned by its ClippingNode parent (never manually retained).
	if (auto *gl = getGameLayer())
	{
		if (gl->_gearLayer == this)
			gl->_gearLayer = nullptr;
		gl->_isGear = false;
	}
}

int GearLayer::priceOf(GearType type)
{
	// active gears (first of each row of three) cost 500, passive ones 1000 (CharacterBase::setGear)
	return (static_cast<int>(type) % 3 == 0) ? 500 : 1000;
}

// gear_bg art coordinates (629 x 441, top-left origin) -> design units
Vec2 GearLayer::pt(float x, float y) const
{
	return _panelOrigin + Vec2(x * _k, (441 - y) * _k);
}

bool GearLayer::isInList(const Vec2 &p) const
{
	return _listRect.containsPoint(p);
}

bool GearLayer::init(RenderTexture *snapshoot)
{
	nswos::overrideFrames(); // new art for this screen's Kenshin frames
	RETURN_FALSE_IF(!Layer::init());

	// online (no snapshot): an overlay over the running match, which keeps playing
	const bool overlay = !snapshoot || !snapshoot->getSprite();
	if (!overlay)
		SimpleAudioEngine::sharedEngine()->stopAllEffects();
	nswos::playUiSfx(nswos::UiSfx::PopupOpen);

	if (!overlay)
	{
		Texture2D *bgTexture = snapshoot->getSprite()->getTexture();
		Sprite *bg = Sprite::createWithTexture(bgTexture);
		bg->setAnchorPoint(Vec2(0, 0));
		bg->setFlipY(true);
		addChild(bg, 0);
	}
	else if (auto *blocker = ShopTouchBlocker::create())
	{
		addChild(blocker, 0);
	}
	addChild(LayerColor::create(ccc4(0, 0, 0, overlay ? 140 : 110), winSize.width, winSize.height), 1);

	// Shop (gear_bg art): list on the left, detail column on the right,
	// 3 equipped slots and the gold box along the bottom, back leaf top-left
	gears_bg = nswos::sprite("shop/bg", kShopScale);
	_k = kShopScale * nswos::K;
	gears_bg->setPosition(Vec2(winSize.width / 2, winSize.height / 2));
	addChild(gears_bg, 2);
	_panelOrigin = gears_bg->getPosition() - Vec2(629 * _k / 2, 441 * _k / 2);

	auto header = CCLabelBMFont::create("GEAR SHOP", nswos::kFont);
	header->setAnchorPoint(Vec2(0.0f, 0.5f));
	header->setColor(nswos::kColorWarmGold);
	header->setScale(nswos::textScale(nswos::kFont, nswos::type::Heading));
	header->setPosition(pt(34, 26));
	addChild(header, 5);

	auto back = nswos::backButton(this, menu_selector(GearLayer::onResume));
	addChild(back, 20);

	// list area (dark rounded rect in the art), clipped and scrollable
	const Vec2 lo = pt(46, 335), hi = pt(373, 62);
	_listRect = CCRect(lo.x, lo.y, hi.x - lo.x, hi.y - lo.y);
	auto clipper = ClippingNode::create();
	auto stencil = LayerColor::create(ccc4(255, 255, 255, 255), _listRect.size.width, _listRect.size.height);
	stencil->setPosition(_listRect.origin);
	clipper->setStencil(stencil);
	addChild(clipper, 6);

	_screwLayer = ScrewLayer::create();
	_screwLayer->setDelegate(this);
	_screwLayer->gearNum = 15;
	_screwLayer->screwBar = nullptr;
	const int rows = (_screwLayer->gearNum + 2) / 3;
	const float contentH = rows * kRowPitch * _k + 8;
	_screwLayer->minY = 0;
	_screwLayer->maxY = MAX(0.0f, contentH - _listRect.size.height);
	clipper->addChild(_screwLayer);

	// detail column
	_detailCenterX = pt(515, 0).x;
	gearTitleLabel = CCLabelBMFont::create("", nswos::kFont);
	gearTitleLabel->setColor(nswos::kColorWarmGold);
	gearTitleLabel->setScale(nswos::textScale(nswos::kFont, nswos::type::Body));
	gearTitleLabel->setPosition(Vec2(_detailCenterX, pt(0, 76).y));
	addChild(gearTitleLabel, 5);

	const float detailW = (595 - 436) * _k - 8;
	gearDescLabel = CCLabelBMFont::create("", nswos::kFont, detailW, kCCTextAlignmentCenter);
	gearDescLabel->setColor(nswos::kColorText);
	gearDescLabel->setScale(nswos::textScale(nswos::kFont, 9.0f));
	gearDescLabel->setAnchorPoint(Vec2(0.5f, 1));
	gearDescLabel->setPosition(Vec2(_detailCenterX, pt(0, 110).y));
	addChild(gearDescLabel, 5);

	gearTagLabel = CCLabelBMFont::create("", nswos::kFont);
	gearTagLabel->setScale(nswos::textScale(nswos::kFont, nswos::type::Caption));
	gearTagLabel->setPosition(Vec2(_detailCenterX, pt(0, 292).y));
	addChild(gearTagLabel, 5);

	auto buyNormal = nswos::sprite("shop/buy", kShopScale * 0.88f);
	auto buyPressed = nswos::sprite("shop/buy", kShopScale * 0.88f);
	buyPressed->setColor(ccc3(205, 190, 175));
	auto buyBtn = MenuItemSprite::create(buyNormal, buyPressed, this, menu_selector(GearLayer::onGearBuy));
	buyNormal->setAnchorPoint(Vec2(0, 0));
	buyPressed->setAnchorPoint(Vec2(0, 0));
	buyBtn->setContentSize(buyNormal->boundingBox().size);
	buyBtn->setPosition(pt(515, 326));
	auto menu = Menu::create(buyBtn, nullptr);
	menu->setPosition(Vec2(0, 0));
	addChild(menu, 6);

	// gold box (coin icon is part of the art)
	coinLabel = CCLabelBMFont::create("0", nswos::kFont);
	coinLabel->setScale(nswos::textScale(nswos::kFont, nswos::type::Heading));
	coinLabel->setColor(nswos::kColorWarmGold);
	coinLabel->setPosition(pt(536, 395.5f));
	addChild(coinLabel, 5);
	_goldTag = nullptr;

	_selection = Sprite::create(nswos::path("shop/selected").c_str());
	if (_selection && _screwLayer)
	{
		_selection->setScale((kIconD * 1.18f) / _selection->getContentSize().width);
		_selection->setVisible(false);
		_screwLayer->addChild(_selection, 10);
	}
	gearDetail = nullptr;
	updatePlayerGear();
	return true;
}

void GearLayer::onEnter()
{
	Layer::onEnter();
	setKeypadEnabled(true);
}

void GearLayer::onExit()
{
	setKeypadEnabled(false);
	Layer::onExit();
}

void GearLayer::keyBackClicked()
{
	onResume(nullptr);
}

void GearLayer::highlight(GearButton *btn)
{
	auto &gearBtns = _screwLayer->getGearBtnArray();
	for (auto b : gearBtns)
	{
		b->stopAllActions();
		b->setScale(1.0f);
	}
	if (btn && !btn->_isBuyed)
	{
		btn->setScale(1.08f);
		btn->runAction(RepeatForever::create(newSequence(ScaleTo::create(0.5f, 1.0f), ScaleTo::create(0.5f, 1.08f))));
		if (_selection)
		{
			_selection->setPosition(btn->getPosition());
			_selection->setVisible(true);
		}
	}
	else if (_selection)
	{
		_selection->setVisible(false);
	}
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
	auto *gl = getGameLayer();
	gl->getHudLayer()->updateGears();
	gl->closeGear(); // may release this layer: nothing after this
}

void GearLayer::onGearBuy(Ref *sender)
{
	auto *gl = getGameLayer();
	if (gl && gl->isOnlineGame() && !gl->isOnlineHost())
	{
		auto *p = gl->currentPlayer;
		if (currentGear != GearType::None && gl->tryOnlineGearBuy(currentGear))
		{
			nswos::playUiSfx(nswos::UiSfx::Confirm);
		}
		else
		{
			nswos::playUiSfx(nswos::UiSfx::Error);
			gearTagLabel->setString(p && p->getGearArray().size() >= 3 ? "GEAR SLOTS FULL" : "NOT ENOUGH GOLD");
			gearTagLabel->setColor(ccc3(255, 110, 100));
		}
		return;
	}
	if (gl->currentPlayer->setGear(currentGear))
	{
		nswos::playUiSfx(nswos::UiSfx::Confirm);
		updatePlayerGear();
		getGameLayer()->getHudLayer()->updateGears();
	}
	else
	{
		nswos::playUiSfx(nswos::UiSfx::Error);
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

	// equipped gears in the 3 bottom slots of the art (tap to sell)
	static const float kSlotX[3] = {119.5f, 219.5f, 319.5f};
	currentGear_layer = Layer::create();
	int i = 0;
	for (auto gear : getGameLayer()->currentPlayer->getGearArray())
	{
		GearButton *btn = GearButton::create("");
		btn->setDelegate(this);
		btn->setBtnType(gear, GearButtonType::Sell, false);
		btn->setAnchorPoint(Vec2(0.5f, 0.5f));
		btn->ignoreAnchorPointForPosition(false);
		btn->setPosition(pt(kSlotX[i], 395.5f));
		currentGear_layer->addChild(btn);
		if (++i >= 3)
			break;
	}
	addChild(currentGear_layer, 7);

	coinLabel->setString(to_cstr(getGameLayer()->currentPlayer->getCoin()));
	updateGearList();
}

void GearLayer::updateGearList()
{
	auto &gearBtns = _screwLayer->getGearBtnArray();
	for (auto btn : gearBtns)
		btn->removeFromParent();
	gearBtns.clear();

	// list cells: 3 columns, icon centres from the reference screenshot (x 107/200/293, row pitch 120)
	static const float kColX[3] = {113.0f, 209.5f, 306.0f};
	currentGear = GearType::None;
	GearButton *first = nullptr;
	for (uint8_t i = 0; i < _screwLayer->gearNum; i++)
	{
		const int row = i / 3, column = i % 3;

		bool isBuyed = false;
		for (auto gear : getGameLayer()->currentPlayer->getGearArray())
		{
			if (static_cast<uint32_t>(gear) == i)
				isBuyed = true;
		}

		GearButton *btn = GearButton::create("");
		btn->setDelegate(this);
		btn->setBtnType(GearType(i), GearButtonType::Buy, isBuyed);
		btn->setAnchorPoint(Vec2(0.5f, 0.5f));
		btn->ignoreAnchorPointForPosition(false);
		const Vec2 p = pt(kColX[column], 128.0f + row * kRowPitch);
		btn->setPosition(p);
		_screwLayer->addChild(btn);
		gearBtns.push_back(btn);

		if (!first && !isBuyed)
		{
			first = btn;
			currentGear = GearType(i);
		}
	}

	updateGearDetail(currentGear);
	highlight(first);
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
		"Sage Scroll",
		"Flying Raijin Seal",
		"Venom Gourd",
		"Youth Bodysuit"
	};
	static const char *kGearDescs[] = {
		"Active (500): Turns invisible for 3s & boosts move speed for 6s.",
		"Passive (1000): Grants +25% bonus Chakra gain from all sources.",
		"Passive (1000): Hits on enemies or guardians grant +15% Chakra.",
		"Active (500): Places a hidden trap that knocks down & damages foes.",
		"Passive (1000): Normal attacks pierce DEF and deal +160 DMG.",
		"Passive (1000): Reduces skill CD by 5s & boosts crit rate/DMG.",
		"Active (500): Instantly escapes hitstun & stealths for 1.5s.",
		"Passive (1000): Increases Ramen heal by +3000 HP & cuts CD to 3s.",
		"Passive (1000): Grants +6000 Max HP & reduces damage taken by 25%.",
		"Passive (500): Grants +4000 Max HP & +1500 Ramen heal bonus.",
		"Passive (1000): Grants +40 Move Speed & +120 Normal Attack DMG.",
		"Passive (1000): Grants +200 Skill 1-3 DMG & +15% Chakra gain.",
		"Active (500): Flickers forward invincible & cuts fastest skill CD by 5s.",
		"Passive (1000): Enemies you hit or hit by lose 33% damage Chakra gain.",
		"Passive (1000): Increases normal attack speed by 30% & +40 Move Speed."
	};

	int idx = static_cast<int>(type);
	if (idx >= 0 && idx < 15)
	{
		string desc = kGearDescs[idx];
		const auto colon = desc.find("): ");
		const bool active = desc.rfind("Active", 0) == 0;
		gearTitleLabel->setString(kGearTitles[idx]);
		const float maxTitleW = (1210 - 850) * 0.5f * _k - 10.0f;
		const float rawW = gearTitleLabel->getContentSize().width;
		const float baseScale = nswos::textScale(nswos::kFont, nswos::type::Body);
		gearTitleLabel->setScale(rawW > 0.0f ? MIN(baseScale, maxTitleW / rawW) : baseScale);
		gearDescLabel->setString(colon != string::npos ? desc.substr(colon + 3).c_str() : desc.c_str());
		gearTagLabel->setString(active ? "ACTIVE" : "PASSIVE");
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
