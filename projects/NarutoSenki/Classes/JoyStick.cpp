#include "JoyStick.h"
#include "HudLayer.h"

bool JoyStick::init()
{
	RETURN_FALSE_IF(!Sprite::init());
	setCascadeColorEnabled(true);
	setCascadeOpacityEnabled(true);

	auto cache = SpriteFrameCache::sharedSpriteFrameCache();
	auto nswosBg = cache->spriteFrameByName("nswos_JoyStickBg.png");
	auto nswosKnob = cache->spriteFrameByName("nswos_JoyStick.png");
	const CCSize bgDesignSize(80.0f, 80.0f);
	const CCSize knobDesignSize(50.0f, 50.0f);

	if (nswosBg && (nswosBg->getOriginalSize().width > 82.0f || nswosBg->getOriginalSize().height > 82.0f))
	{
		setContentSize(bgDesignSize);
		_hdBgSprite = Sprite::createWithSpriteFrame(nswosBg);
		if (_hdBgSprite)
		{
			const CCSize bsz = _hdBgSprite->getContentSize();
			if (bsz.width > 0.0f && bsz.height > 0.0f)
			{
				_hdBgSprite->setScaleX(bgDesignSize.width / bsz.width);
				_hdBgSprite->setScaleY(bgDesignSize.height / bsz.height);
			}
			_hdBgSprite->setAnchorPoint(Vec2(0.5f, 0.5f));
			_hdBgSprite->setPosition(Vec2(bgDesignSize.width * 0.5f, bgDesignSize.height * 0.5f));
			addChild(_hdBgSprite, 0);
		}
	}
	else if (nswosBg)
	{
		initWithSpriteFrameName("nswos_JoyStickBg.png");
	}
	else
	{
		setContentSize(bgDesignSize);
		_hdBgSprite = Sprite::create("UI/NSWOS/hud/joy_bg.png");
		if (_hdBgSprite)
		{
			const CCSize bsz = _hdBgSprite->getContentSize();
			if (bsz.width > 0.0f && bsz.height > 0.0f)
			{
				_hdBgSprite->setScaleX(bgDesignSize.width / bsz.width);
				_hdBgSprite->setScaleY(bgDesignSize.height / bsz.height);
			}
			_hdBgSprite->setAnchorPoint(Vec2(0.5f, 0.5f));
			_hdBgSprite->setPosition(Vec2(bgDesignSize.width * 0.5f, bgDesignSize.height * 0.5f));
			addChild(_hdBgSprite, 0);
		}
	}
	setAnchorPoint(Vec2(0, 0));

	if (nswosKnob)
	{
		_joyStickControl = Sprite::createWithSpriteFrame(nswosKnob);
	}
	else
	{
		_joyStickControl = Sprite::create("UI/NSWOS/hud/joy.png");
	}
	_joyStickControl->setAnchorPoint(Vec2(0, 0));
	const CCSize ksz = _joyStickControl->getContentSize();
	if (ksz.width > knobDesignSize.width + 1.0f || ksz.height > knobDesignSize.height + 1.0f)
	{
		_joyStickControl->setScaleX(knobDesignSize.width / ksz.width);
		_joyStickControl->setScaleY(knobDesignSize.height / ksz.height);
	}

	const CCSize knobVisual = _joyStickControl->boundingBox().size;
	_defaultPotion = Vec2(getContentSize().width / 2 - knobVisual.width / 2,
						  getContentSize().height / 2 - knobVisual.height / 2);

	_joyStickControl->setPosition(_defaultPotion);
	addChild(_joyStickControl, 1);

	return true;
}

void JoyStick::draw()
{
	if (!_hdBgSprite && getTexture())
	{
		Sprite::draw();
	}
}

void JoyStick::onEnter()
{
	Sprite::onEnter();
	resetPosition();
	Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, 0, true);
}

// pushScene (pause, gear shop) runs onExit: removeDelegate drops the claimed touch, so its
// ccTouchEnded never arrives. Release the stick here, otherwise _hasActiveTouch stayed set and
// every later touch was rejected until AUTO was toggled (2026-11-29).
void JoyStick::onExit()
{
	releaseActiveTouch();
	Sprite::onExit();
	Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
}

void JoyStick::releaseActiveTouch()
{
	const bool wasActive = _hasActiveTouch || _direction.x != 0.0f || _direction.y != 0.0f;
	resetPosition();
	if (wasActive && _delegate)
		_delegate->JoyStickRelease();
}

// Centre of the stick in world space. The HUD editor can move and scale the stick,
// so it must not be hard-coded to the default (32, 32) placement.
Vec2 JoyStick::getStickCenter()
{
	auto parent = getParent();
	Vec2 local = getPosition() + Vec2(getContentSize().width, getContentSize().height) * (getScale() / 2);
	return parent ? parent->convertToWorldSpace(local) : local;
}

void JoyStick::resetPosition()
{
	_direction = Vec2(0.0f, 0.0f);
	_hasActiveTouch = false;
	_activeTouchId = -1;
	if (_joyStickControl)
		_joyStickControl->setPosition(_defaultPotion);
}

bool JoyStick::isHoldingDirection() const
{
	return _hasActiveTouch && (_direction.x != 0.0f || _direction.y != 0.0f);
}

bool JoyStick::ccTouchBegan(Touch *touch, Event *event)
{
	if (!touch || !_delegate || _delegate->isManualInputBlocked())
	{
		return false;
	}
	Vec2 curPoint = touch->getLocation();
	Vec2 center = getStickCenter();
	// default: the bottom-left quarter of the screen. A moved stick also accepts touches
	// near its own centre, in whichever quarter it was placed.
	bool inDefaultZone = curPoint.x <= winSize.width / 2 && curPoint.y <= winSize.height / 2 &&
						 center.x <= winSize.width / 2 && center.y <= winSize.height / 2;
	float reach = MAX(getContentSize().width * getScale() * 1.25f, 72.0f);
	if (!inDefaultZone && (curPoint - center).getLength() > reach)
	{
		return false;
	}

	// a new touch in the stick zone takes over: a lost end/cancel can never lock the stick
	_hasActiveTouch = true;
	_activeTouchId = touch->getID();
	if ((curPoint - center).getLength() >= 6.0f)
	{
		updateDirectionForTouchLocation(touch);
	}
	return true;
}

void JoyStick::ccTouchMoved(Touch *touch, Event *event)
{
	if (!_hasActiveTouch || !touch || touch->getID() != _activeTouchId)
	{
		return;
	}
	if (_delegate && !_delegate->isManualInputBlocked())
	{
		if ((touch->getLocation() - getStickCenter()).getLength() < 4.0f)
		{
			_direction = Vec2(0.0f, 0.0f);
			if (_joyStickControl)
				_joyStickControl->setPosition(_defaultPotion);
			_delegate->JoyStickRelease();
			return;
		}
		updateDirectionForTouchLocation(touch);
	}
}

void JoyStick::ccTouchEnded(Touch *touch, Event *event)
{
	if (!_hasActiveTouch || !touch || touch->getID() != _activeTouchId)
	{
		return;
	}
	_hasActiveTouch = false;
	_activeTouchId = -1;
	_direction = Vec2(0.0f, 0.0f);
	if (_joyStickControl)
		_joyStickControl->setPosition(_defaultPotion);
	if (_delegate && !_delegate->isManualInputBlocked())
	{
		_delegate->JoyStickRelease();
	}
}

void JoyStick::ccTouchCancelled(Touch *touch, Event *event)
{
	ccTouchEnded(touch, event);
}

void JoyStick::updateDirectionForTouchLocation(Touch *touch)
{
	Vec2 startPoint = getStickCenter();
	Vec2 curPoint = touch->getLocation();
	Vec2 sp = curPoint - startPoint;
	float distance = sp.getLength();
	float radians = sp.getAngle();
	float degrees = -1 * CC_RADIANS_TO_DEGREES(radians);

	if (degrees <= 22.5 && degrees >= -22.5)
	{
		// right
		_direction = Vec2(1.0, 0.0);
	}
	else if (degrees > 22.5 && degrees < 67.5)
	{
		// bottom right
		_direction = Vec2(1.0, -1.0);
	}
	else if (degrees >= 67.5 && degrees <= 112.5)
	{
		// bottom
		_direction = Vec2(0.0, -1.0);
	}
	else if (degrees > 112.5 && degrees < 157.5)
	{
		// bottom left
		_direction = Vec2(-1.0, -1.0);
	}
	else if (degrees >= 157.5 || degrees <= -157.5)
	{
		// left
		_direction = Vec2(-1.0, 0.0);
	}
	else if (degrees < -22.5 && degrees > -67.5)
	{
		// top right
		_direction = Vec2(1.0, 1.0);
	}
	else if (degrees <= -67.5 && degrees >= -112.5)
	{
		// top
		_direction = Vec2(0.0, 1.0);
	}
	else if (degrees < -112.5 && degrees > -157.5)
	{
		// top left
		_direction = Vec2(-1.0, 1.0);
	};

	updateJoyStick(distance, _direction);
	_delegate->JoyStickUpdate(_direction);
}

void JoyStick::updateJoyStick(float distance, Vec2 direction)
{
	if (distance < 27.5)
	{
		_joyStickControl->setPosition(_defaultPotion + (direction * distance));
	} /*else if (distance > 96) {
		_joyStickControl->setPosition(_defaultPotion + (direction * 53));
	} */
	else
	{
		_joyStickControl->setPosition(_defaultPotion + (direction * 26.5f));
	}
}
