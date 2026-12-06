#include "ActionButton.h"
#include "CharacterBase.h"
#include "HudLayer.h"
#include "UI/NswosTheme.hpp"
#include "Utils/Cocos2dxHelper.hpp"
#include "GameMode/IGameModeHandler.hpp"

ActionButton::ActionButton()
{
	_isDoubleSkill = false;
	_freezeAction = nullptr;
	markSprite = nullptr;
	ougismarkSprite = nullptr;
	_clickTime = 0;
	_clickNum = 0;
	_isMarkVisable = true;
	_isLock = false;
	_isColdChanged = false;
	_cost = nullptr;
	_gearType = GearType::None;
	cdLabel = nullptr;
	lockLabel1 = nullptr;
	lockLabel2 = nullptr;

	gearSign = nullptr;
	gearIcon = nullptr;
	_hdIconSprite = nullptr;
	_iconDesignSize = CCSizeZero;
}

bool ActionButton::init(const string &szImage)
{
	RETURN_FALSE_IF(!Sprite::init());
	setCascadeColorEnabled(true);
	setCascadeOpacityEnabled(true);

	if (szImage.find("n_attack") != string::npos)
	{
		_iconDesignSize = CCSize(55.0f, 55.0f);
	}
	else if (szImage.find("skill") != string::npos || szImage.find("item") != string::npos)
	{
		_iconDesignSize = CCSize(44.0f, 44.0f);
	}

	auto frame = getSpriteFrame(szImage);
	if (!frame)
	{
		frame = getSpriteFrame("n_attack.png");
	}
	if (frame)
	{
		applyIconFrame(frame);
	}
	setAnchorPoint(Vec2(0, 0));

	return true;
}

void ActionButton::draw()
{
	if (!_hdIconSprite && getTexture())
	{
		Sprite::draw();
	}
}

SpriteFrame *ActionButton::displayIconFrame()
{
	if (_hdIconSprite)
	{
		return _hdIconSprite->displayFrame();
	}
	return Sprite::displayFrame();
}

void ActionButton::setDisplayFrame(SpriteFrame *newFrame)
{
	applyIconFrame(newFrame);
}

void ActionButton::applyIconFrame(SpriteFrame *frame)
{
	if (!frame)
	{
		return;
	}
	const CCSize orig = frame->getOriginalSize();
	const CCSize rectSz = frame->getRect().size;
	const CCSize srcSize = (orig.width > 0.0f && orig.height > 0.0f) ? orig : rectSz;
	if (_iconDesignSize.width <= 0.0f || _iconDesignSize.height <= 0.0f)
	{
		_iconDesignSize = srcSize;
	}
	const CCSize target = _iconDesignSize;

	if (srcSize.width > target.width + 0.5f || srcSize.height > target.height + 0.5f)
	{
		setContentSize(target);
		if (!_hdIconSprite)
		{
			_hdIconSprite = Sprite::createWithSpriteFrame(frame);
			if (_hdIconSprite)
			{
				_hdIconSprite->setAnchorPoint(Vec2(0.5f, 0.5f));
				addChild(_hdIconSprite, 0);
			}
		}
		else
		{
			_hdIconSprite->setDisplayFrame(frame);
		}
		if (_hdIconSprite)
		{
			const CCSize childSz = _hdIconSprite->getContentSize();
			if (childSz.width > 0.0f && childSz.height > 0.0f)
			{
				_hdIconSprite->setScaleX(target.width / childSz.width);
				_hdIconSprite->setScaleY(target.height / childSz.height);
			}
			_hdIconSprite->setPosition(Vec2(target.width * 0.5f, target.height * 0.5f));
			_hdIconSprite->setColor(getColor());
			_hdIconSprite->setOpacity(getOpacity());
		}
	}
	else
	{
		if (_hdIconSprite)
		{
			_hdIconSprite->removeFromParentAndCleanup(true);
			_hdIconSprite = nullptr;
		}
		Sprite::setDisplayFrame(frame);
	}
}

void ActionButton::onEnter()
{
	Sprite::onEnter();
	Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -50, true);
}

void ActionButton::onExit()
{
	// a held basic attack loses its release when pause/gear pushes a scene (removeDelegate drops
	// the claimed touch): release it here so the hero does not keep attacking
	if (_abType == NAttack && _delegate)
		_delegate->attackButtonRelease();
	Sprite::onExit();
	Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
}

CCRect ActionButton::getRect()
{
	CCSize size = getContentSize();
	return CCRect(0, 0, size.width, size.height);
}

bool ActionButton::containsTouchLocation(Touch *touch)
{
	return getRect().containsPoint(convertTouchToNodeSpace(touch));
}

bool ActionButton::ccTouchBegan(Touch *touch, Event *event)
{
	if (!containsTouchLocation(touch) || !_delegate || _delegate->isManualInputBlocked())
	{
		return false;
	}
	click();

	return true;
}

void ActionButton::ccTouchEnded(Touch *touch, Event *event)
{
	if (_abType == NAttack && _delegate)
		_delegate->attackButtonRelease();
}

void ActionButton::click()
{
	// Touches are already rejected while manual input is blocked (ccTouchBegan). click() is also
	// called by the engine for a mind-controlled player (CharacterBase::attack) only to start the
	// cooldown display, so the cooldown animation must not depend on the input block.
	if (_delegate && isCanClick())
	{
		if (!_isDoubleSkill)
		{
			beganAnimation();
		}

		if (!_delegate->isManualInputBlocked())
		{
			if (_abType == GearItem)
			{
				_delegate->gearButtonClick(_gearType);
			}
			else
			{
				_delegate->attackButtonClick(_abType);
			}
		}
	}
}

bool ActionButton::isCanClick()
{
	// recorde current time sec format;

	// cc_timeval timeVal;
	// CCTime::gettimeofdayCocos2d(&timeVal, 0);
	// float currTime = timeVal.tv_sec + timeVal.tv_usec / 1000;

	if (_abType != NAttack)
	{
		if (_isDoubleSkill)
		{
			// double click solution
			if (_clickNum == 0 && _delegate->getSkillFinish() && getTimeCount() == 0 && !_isLock && !_delegate->ougisLayer)
			{
				return true;
			}
			else if (_clickNum == 1 && _delegate->getSkillFinish() && !_isLock && !_delegate->ougisLayer)
			{
				return true;
			}
		}
		else
		{
			// isSkillFinish consider the AttackAction is done or not to prevent the skill invalid release
			if (_abType == Item1)
			{
				if (!_delegate->ougisLayer && getTimeCount() == 0 && !_isLock && getGameLayer()->currentPlayer->getState() != State::DEAD)
				{
					if (_delegate->offCoin(_cost))
					{
						return true;
					}
				}
			}
			else if (_abType == GearBtn)
			{
				if (!_isLock)
				{
					getGameLayer()->onGear();
				}
				return false;
			}
			else if (_abType == GearItem)
			{
				if (!_delegate->ougisLayer && getTimeCount() == 0 && !_isLock)
				{
					if (_gearType == GearType::Gear06 && getGameLayer()->currentPlayer->getState() != State::DEAD)
					{
						return true;
					}
					else if (_gearType == GearType::Gear00 && _delegate->getSkillFinish())
					{
						return true;
					}
					else if (_gearType == GearType::Gear03)
					{
						return true;
					}
					else if (_gearType == GearType::Gear12 && _delegate->getSkillFinish())
					{
						return true;
					}
				}
			}
			// ougis click solution
			else if (_abType == OUGIS1)
			{
				if (_delegate->getSkillFinish() && _delegate->getOugisEnable(false) && !_isLock && !_delegate->ougisLayer)
				{
					_delegate->costCKR(15000, false);
					return true;
				}
			}
			else if (_abType == OUGIS2)
			{
				if (_delegate->getSkillFinish() && _delegate->getOugisEnable(true) && !_isLock && !_delegate->ougisLayer)
				{
					_delegate->costCKR(25000, true);
					return true;
				}
			}
			else
			{
				if (getTimeCount() == 0 && _delegate->getSkillFinish() && !_isLock && !_delegate->ougisLayer)
				{
					return true;
				}
			}
		}

		return false;
	}
	else
	{
		return true;
	}
}

void ActionButton::beganAnimation(bool isLock)
{
	extern GameMode s_GameMode;
	if (s_GameMode == GameMode::Training &&
		(_abType == SKILL1 || _abType == SKILL2 || _abType == SKILL3 || _abType == Item1 || _abType == GearItem))
	{
		if (_isDoubleSkill)
			clearClick();
		setTimeCount(0);
		return;
	}

	// record the click time
	cc_timeval timeVal;
	CCTime::gettimeofdayCocos2d(&timeVal, 0);
	_clickTime = timeVal.tv_sec + timeVal.tv_usec / 1000;

	if (markSprite && _abType != OUGIS1 && _abType != OUGIS2)
	{
		if (!_freezeAction || _isColdChanged)
		{
			if (_isColdChanged)
			{
				_isColdChanged = false;
			}
			createFreezeAnimation();
		}

		setTimeCount(getCD());
		if (cdLabel)
		{
			cdLabel->removeFromParent();
			cdLabel = nullptr;
			unschedule(schedule_selector(ActionButton::updateCDLabel));
		}
		if (_abType != Item1)
		{
			cdLabel = CCLabelBMFont::create(to_cstr(getCD() / 1000), Fonts::Default);

#if (CC_TARGET_PLATFORM == CC_PLATFORM_LINUX || CC_TARGET_PLATFORM == CC_PLATFORM_WIN32 || CC_TARGET_PLATFORM == CC_PLATFORM_MAC)
			cdLabel->setScale(0.3f);
			cdLabel->setPosition(Vec2(getPositionX() + getContentSize().width * getScale() / 2,
									  getPositionY() + getContentSize().height * getScale() / 2));
#else
			cdLabel->setScale(0.4f);
			cdLabel->setPosition(Vec2(getPositionX() + getContentSize().width / 2,
									  getPositionY() + getContentSize().height / 2));
#endif

			_delegate->addChild(cdLabel, 200);
			fitNewOverlay(cdLabel);
		}
		schedule(schedule_selector(ActionButton::updateCDLabel), 1.0f);

		markSprite->stopAllActions();
		markSprite->runAction(_freezeAction);
	}
}

void ActionButton::setGearType(GearType type)
{
	clearGearType();
	Sprite *icon = nullptr;
	if (_abType == GearBtn)
	{
		// HUD gear slot: small gear UI art, drawn at full opacity inside the (invisible) button
		icon = Sprite::create(format("UI/NSWOS/hud/smallgear_{:02d}.png", (int)type).c_str());
		if (icon)
		{
			icon->setScale(getContentSize().height * 1.15f / icon->getContentSize().height);
			icon->setCascadeOpacityEnabled(false);
		}
	}
	if (!icon)
	{
		icon = Sprite::createWithSpriteFrameName(format("gear_{:02d}.png", (int)type).c_str());
		if (icon)
			icon->setScale(0.85f);
	}
	if (icon)
	{
		icon->setPosition(Vec2(getContentSize().width / 2, getContentSize().height / 2));
		addChild(icon);
		gearIcon = icon;
	}
	_gearType = type;

	if (gearSign)
	{
		gearSign->removeFromParent();
		gearSign = nullptr;
	}
}

void ActionButton::clearGearType()
{
	if (gearIcon)
	{
		gearIcon->removeFromParentAndCleanup(true);
		gearIcon = nullptr;
	}
	_gearType = GearType::None;
	if (gearSign)
	{
		gearSign->removeFromParentAndCleanup(true);
		gearSign = nullptr;
	}
}

void ActionButton::syncActiveGearBadge(GearType type)
{
	constexpr int kActiveBadgeTag = 712;
	removeChildByTag(kActiveBadgeTag, true);

	if (type != GearType::Gear12)
		return;

	auto badge = Node::create();
	badge->setTag(kActiveBadgeTag);
	const CCSize btnSz = getContentSize();
	badge->setPosition(Vec2(btnSz.width * 0.5f, btnSz.height * 0.5f));

	// Match the reference art's dark circular center behind the double black ring on item2..4
	const float radius = MIN(btnSz.width, btnSz.height) * 0.36f;
	auto bg = CCDrawNode::create();
	bg->drawDot(Vec2(0.0f, 0.0f), radius, ccc4f(0.16f, 0.17f, 0.20f, 1.0f));
	badge->addChild(bg, 0);

	const string smallPath = format("UI/NSWOS/hud/smallgear_{:02d}.png", static_cast<int>(type));
	Sprite *icon = FileUtils::sharedFileUtils()->isFileExist(smallPath)
		? Sprite::create(smallPath.c_str())
		: Sprite::createWithSpriteFrameName(format("gear_{:02d}.png", static_cast<int>(type)).c_str());
	if (icon)
	{
		const CCSize iconSz = icon->getContentSize();
		if (iconSz.width > 0.0f && iconSz.height > 0.0f)
			icon->setScale(MIN((radius * 1.65f) / iconSz.width, (radius * 1.65f) / iconSz.height));
		badge->addChild(icon, 1);
	}
	addChild(badge, 5);
}

void ActionButton::reduceCooldown(int reduceMs)
{
	if (reduceMs <= 0 || getTimeCount() == 0)
		return;

	auto syncPlayerReady = [this](float remSec) {
		auto *gl = getGameLayer();
		auto *player = gl ? gl->currentPlayer : nullptr;
		if (!player)
			return;
		if (_abType == SKILL1)
		{
			player->unschedule(schedule_selector(CharacterBase::enableSkill1));
			if (remSec <= 0.0f)
				player->_isCanSkill1 = true;
			else
				player->scheduleOnce(schedule_selector(CharacterBase::enableSkill1), remSec);
		}
		else if (_abType == SKILL2)
		{
			player->unschedule(schedule_selector(CharacterBase::enableSkill2));
			if (remSec <= 0.0f)
				player->_isCanSkill2 = true;
			else
				player->scheduleOnce(schedule_selector(CharacterBase::enableSkill2), remSec);
		}
		else if (_abType == SKILL3)
		{
			player->unschedule(schedule_selector(CharacterBase::enableSkill3));
			if (remSec <= 0.0f)
				player->_isCanSkill3 = true;
			else
				player->scheduleOnce(schedule_selector(CharacterBase::enableSkill3), remSec);
		}
	};

	const int remMs = static_cast<int>(getTimeCount()) - reduceMs;
	if (remMs <= 1000)
	{
		reset();
		if (_isDoubleSkill)
			clearClick();
		syncPlayerReady(0.0f);
		return;
	}

	setTimeCount(remMs);
	if (cdLabel)
		cdLabel->setString(to_cstr(remMs / 1000));

	if (markSprite && getCD() > 0)
	{
		markSprite->stopAllActions();
		const float pct = clampf((static_cast<float>(remMs) / static_cast<float>(getCD())) * 100.0f, 0.0f, 99.999f);
		auto from = ProgressTo::create(0, pct);
		auto toZero = ProgressTo::create(remMs / 1000.0f, 0);
		if (_isDoubleSkill)
			markSprite->runAction(newSequence(from, toZero, CallFunc::create(std::bind(&ActionButton::clearClick, this))));
		else
			markSprite->runAction(newSequence(from, toZero));
	}
	syncPlayerReady(remMs / 1000.0f);
}

void ActionButton::updateCDLabel(float dt)
{
	if (!_delegate->ougisLayer)
	{
		if (getTimeCount() > 1000)
		{
			int tempCount = getTimeCount() - 1000;
			setTimeCount(tempCount);
			if (cdLabel)
			{
				cdLabel->setString(to_cstr(tempCount / 1000));
			}
		}
		else
		{
			unschedule(schedule_selector(ActionButton::updateCDLabel));
			setTimeCount(0);
			if (cdLabel)
			{
				cdLabel->removeFromParent();
				cdLabel = nullptr;
			}
		}
	}
}

void ActionButton::setMarkSprite(const char *mark)
{
	auto tmpSprite = Sprite::createWithSpriteFrameName(mark);
	markSprite = ProgressTimer::create(tmpSprite);
	markSprite->setType(kCCProgressTimerTypeRadial);

	markSprite->setReverseDirection(true);
	markSprite->setPosition(getPosition());
	markSprite->setAnchorPoint(Vec2(0, 0));
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID || CC_TARGET_PLATFORM == CC_PLATFORM_IOS)
#else
	markSprite->setScale(DESKTOP_UI_MASK_SCALE);
#endif
	_delegate->addChild(markSprite, 500);
	fitNewOverlay(markSprite);

	if (_abType == GearBtn)
	{
		if (getGameLayer()->_enableGear)
		{
			gearSign = Sprite::createWithSpriteFrameName("gearsign.png");
			gearSign->setPosition(Vec2(getPositionX() + 17, getPositionY() + 17));
			_delegate->addChild(gearSign, 500);
			fitNewOverlay(gearSign);
		}
	}
}

void ActionButton::setOugisMark()
{
	SpriteFrame *lockFrame = getSpriteFrame("ult_lockEX.png");
	ougismarkSprite = lockFrame
		? Sprite::createWithSpriteFrame(lockFrame)
		: Sprite::createWithSpriteFrameName("skill_freeze.png");
	ougismarkSprite->setPosition(getPosition());
	ougismarkSprite->setAnchorPoint(Vec2(0, 0));
	_delegate->addChild(ougismarkSprite, 500);

	const CCSize baseSize = getContentSize();
	const CCSize lockSz = ougismarkSprite->getContentSize();
	float lockScale = (lockSz.width > 0.0f && lockSz.height > 0.0f &&
					   (lockSz.width > baseSize.width * 1.1f || lockSz.height > baseSize.height * 1.1f))
						  ? MIN(baseSize.width / lockSz.width, baseSize.height / lockSz.height)
						  : 1.0f;
	if (_abType == OUGIS1)
	{
		lockLabel1 = CCLabelBMFont::create("LV2", nswos::kFont);
	}
	else
	{
		lockLabel1 = CCLabelBMFont::create("LV4", nswos::kFont);
	}

#if (CC_TARGET_PLATFORM == CC_PLATFORM_LINUX || CC_TARGET_PLATFORM == CC_PLATFORM_WIN32 || CC_TARGET_PLATFORM == CC_PLATFORM_MAC)
	ougismarkSprite->setScale(lockScale * DESKTOP_UI_SCALE);

	lockLabel1->setScale(0.38f);
	lockLabel1->setPosition(Vec2(getPositionX() + getContentSize().width * getScale() / 2,
								 getPositionY() + getContentSize().height * getScale() / 2));
#else
	if (lockScale != 1.0f)
	{
		ougismarkSprite->setScale(lockScale);
	}
	lockLabel1->setScale(0.5f);
	lockLabel1->setPosition(Vec2(getPositionX() + getContentSize().width / 2,
								 getPositionY() + getContentSize().height / 2));
#endif
	_delegate->addChild(lockLabel1, 501);
	fitNewOverlay(ougismarkSprite);
	fitNewOverlay(lockLabel1);
}

bool ActionButton::hasProgressMark() const
{
	return _ougiRing != nullptr;
}

void ActionButton::setProgressMark()
{
	// Ougi readiness overlays, built once (removeOugisMark and the unlock animation both call
	// this): a radial chakra ring over the button while chakra fills towards the next cast, and a
	// circular chakra aura behind it once the ougi can be cast (art: tools/make_ougi_fx.py).
	if (_ougiRing || !_delegate)
		return;

	if (auto ringSprite = Sprite::create("UI/ougi_ring.png"))
	{
		_ougiRing = ProgressTimer::create(ringSprite);
		_ougiRing->setType(kCCProgressTimerTypeRadial);
		_ougiRing->setAnchorPoint(Vec2(0.5f, 0.5f));
		_ougiRing->setPercentage(0);
		_delegate->addChild(_ougiRing, 505);
	}

	_ougiAura = Node::create();
	const ccBlendFunc additive = {GL_SRC_ALPHA, GL_ONE};
	for (int i = 0; i < 2; ++i)
	{
		auto flame = Sprite::create("UI/ougi_aura.png");
		if (!flame)
			continue;
		flame->setBlendFunc(additive);
		const bool second = (i == 1);
		if (second)
		{
			flame->setFlipX(true);
			flame->setRotation(137.0f);
		}
		// two copies turning opposite ways at different speeds read as living chakra flames
		flame->runAction(RepeatForever::create(RotateBy::create(second ? 4.6f : 7.0f, second ? -360.0f : 360.0f)));
		flame->runAction(RepeatForever::create(Sequence::create(
			Spawn::create(FadeTo::create(0.55f, second ? 150 : 200), ScaleTo::create(0.55f, 1.05f), nullptr),
			Spawn::create(FadeTo::create(0.55f, 255), ScaleTo::create(0.55f, 1.0f), nullptr), nullptr)));
		_ougiAura->addChild(flame);
	}
	// behind the button (buttons sit at z 10), above the battlefield
	_delegate->addChild(_ougiAura, 5);

	updateProgressMark();
}

void ActionButton::updateProgressMark()
{
	if (_hdIconSprite)
	{
		_hdIconSprite->setColor(getColor());
		_hdIconSprite->setOpacity(getOpacity());
	}
	syncOugisOverlays();
}

void ActionButton::reset()
{
	clearClick();

	if (!_isLock && markSprite)
	{
		markSprite->stopAllActions();
		markSprite->setPercentage(0);
	}

	if (!_delegate->ougisLayer)
	{
		unschedule(schedule_selector(ActionButton::updateCDLabel));
		setTimeCount(0);
		if (cdLabel)
		{
			cdLabel->removeFromParent();
			cdLabel = nullptr;
		}
	}
}

void ActionButton::setLock()
{
	_isLock = true;
	setColor(ccc3(110, 110, 110));
	if (markSprite && _abType != OUGIS1 && _abType != OUGIS2)
	{
		markSprite->stopAllActions();
		markSprite->setPercentage(100);
	}
	if (_hdIconSprite)
	{
		_hdIconSprite->setColor(getColor());
		_hdIconSprite->setOpacity(getOpacity());
	}
	syncOugisOverlays();
}

void ActionButton::unLock(bool suppressFlash)
{
	_isLock = false;
	setColor(ccWHITE);
	if (_hdIconSprite)
		_hdIconSprite->setColor(ccWHITE);
	if (markSprite)
	{
		markSprite->stopAllActions();
		markSprite->setPercentage(0);
	}

	if (suppressFlash)
	{
		resetOugiTransitionState();
		syncOugisOverlays();
	}
	else if (_abType == OUGIS1 || _abType == OUGIS2)
	{
		updateProgressMark();
	}
	else
	{
		syncOugisOverlays();
	}
}

void ActionButton::createFreezeAnimation()
{
	auto to = ProgressTo::create(0, 99.999f);

	int delay = getCD() / 1000;
	auto to1 = ProgressTo::create(delay, 0);

	Action *freezeAction;
	if (_isDoubleSkill)
	{
		auto callback = CallFunc::create(std::bind(&ActionButton::clearClick, this));
		freezeAction = newSequence(to, to1, callback);
	}
	else
	{
		freezeAction = newSequence(to, to1);
	}

	setFreezeAction(freezeAction);
}

void ActionButton::clearClick()
{
	_clickNum = 0;
}

void ActionButton::clearOugisMark()
{
	if (ougismarkSprite)
	{
		ougismarkSprite->setVisible(false);
		ougismarkSprite->removeAllChildrenWithCleanup(true);
		ougismarkSprite->removeFromParentAndCleanup(true);
		ougismarkSprite = nullptr;
	}
	_isMarkVisable = false;

	if (lockLabel1)
	{
		lockLabel1->removeFromParentAndCleanup(true);
		lockLabel1 = nullptr;
	}

	if (_ougiRing)
	{
		_ougiRing->removeFromParent();
		_ougiRing = nullptr;
	}
	if (_ougiAura)
	{
		_ougiAura->removeFromParent();
		_ougiAura = nullptr;
	}
}

void ActionButton::resetOugiTransitionState()
{
	if (_abType == OUGIS1 || _abType == OUGIS2)
	{
		auto gl = getGameLayer();
		const bool isOugi2 = (_abType == OUGIS2);
		const bool ready = !_isLock && _delegate && gl && gl->currentPlayer && _delegate->getOugisEnable(isOugi2);
		_ougiWasReady = ready && isVisible() && hasProgressMark();
	}
}

void ActionButton::syncOugisOverlays()
{
	if (_abType == OUGIS1 || _abType == OUGIS2)
		syncOugiReadiness();
}

void ActionButton::syncOugiReadiness()
{
	auto gl = getGameLayer();
	if (!_delegate || !gl || !gl->currentPlayer)
		return;
	const bool isOugi2 = _abType == OUGIS2;
	const bool ready = !_isLock && _delegate->getOugisEnable(isOugi2);
	const bool shown = isVisible() && hasProgressMark();

	// both overlays are centred on the round icon; 1 texel of the art = 1 px of the 176 px icon
	const CCSize sz = getContentSize();
	const Vec2 centre = getPosition() + Vec2(sz.width, sz.height) * (getScale() * 0.5f);
	const float k = getScale() * sz.width / 176.0f;

	// dim the icon distinctly while charging so ready vs charging reads at a glance
	if (!_isLock)
		setColor(ready || !hasProgressMark() ? ccWHITE : ccc3(115, 115, 115));
	if (_hdIconSprite)
		_hdIconSprite->setColor(getColor());

	if (_ougiAura)
	{
		_ougiAura->setPosition(centre);
		_ougiAura->setScale(k);
		_ougiAura->setVisible(shown && ready);
	}

	if (_ougiRing)
	{
		// chakra still needed for the next cast
		const float per = isOugi2 ? 25000.0f : 15000.0f;
		const float ckr = isOugi2 ? static_cast<float>(gl->currentPlayer->getCKR2())
								  : static_cast<float>(gl->currentPlayer->getCKR());
		_ougiRing->setPosition(centre);
		_ougiRing->setScale(k);
		_ougiRing->setPercentage(clampf(ckr / per * 100.0f, 0.0f, 100.0f));
		_ougiRing->setVisible(shown && !ready && !_isLock);
	}

	// one ring flash when it becomes ready
	if (shown && ready && !_ougiWasReady && getParent())
	{
		if (auto flash = Sprite::create("UI/ougi_ring.png"))
		{
			flash->setBlendFunc({GL_SRC_ALPHA, GL_ONE});
			flash->setPosition(centre);
			flash->setScale(k);
			_delegate->addChild(flash, 506);
			flash->runAction(Sequence::create(
				Spawn::create(ScaleTo::create(0.35f, k * 1.35f), FadeOut::create(0.35f), nullptr),
				CCRemoveSelf::create(), nullptr));
		}
	}
	_ougiWasReady = ready && shown;
}

void ActionButton::fitNewOverlay(Node *node)
{
	if (_ovlBaseScale <= 0.0f)
	{
		_ovlBaseScale = getScale();
		_ovlPos = getPosition();
		_ovlScale = getScale();
	}
	if (!node || _ovlBaseScale <= 0.0f)
		return;
	const float k = getScale() / _ovlBaseScale;
	if (k == 1.0f)
		return;
	node->setPosition(getPosition() + (node->getPosition() - getPosition()) * k);
	node->setScale(node->getScale() * k);
}

void ActionButton::captureOverlayBase()
{
	if (_ovlBaseScale > 0.0f)
		return;
	_ovlBaseScale = getScale();
	_ovlPos = getPosition();
	_ovlScale = getScale();
}

void ActionButton::syncOverlays()
{
	if (_ovlScale <= 0.0f)
	{
		captureOverlayBase();
		syncOugisOverlays();
		return;
	}
	const float r = getScale() / _ovlScale;
	Node *nodes[] = {markSprite, gearSign, ougismarkSprite, lockLabel1, cdLabel};
	for (Node *n : nodes)
	{
		if (!n || !n->getParent())
			continue;
		n->setPosition(getPosition() + (n->getPosition() - _ovlPos) * r);
		n->setScale(n->getScale() * r);
	}
	_ovlPos = getPosition();
	_ovlScale = getScale();
	if (_hdIconSprite)
	{
		_hdIconSprite->setColor(getColor());
		_hdIconSprite->setOpacity(getOpacity());
	}
	syncOugisOverlays();
}

ActionButton *ActionButton::create(const string &szImage)
{
	ActionButton *ab = new ActionButton();
	if (ab && ab->init(szImage))
	{
		ab->autorelease();
		return ab;
	}
	else
	{
		delete ab;
		return nullptr;
	}
}
