#include "UI/HasSlainTemplate.h"
#include "Data/CharacterDisplayMeta.h"

const HasSlainTemplate::StyleConfig &HasSlainTemplate::getStyle()
{
	static const StyleConfig kStyle{};
	return kStyle;
}

HasSlainTemplate *HasSlainTemplate::create(const EventData &data)
{
	auto node = new HasSlainTemplate();
	if (node && node->initWithEvent(data))
	{
		node->autorelease();
		return node;
	}
	CC_SAFE_DELETE(node);
	return nullptr;
}

SpriteFrame *HasSlainTemplate::resolvePortraitFrame(const std::string &unitId, const std::string &fallbackUnit, bool &isAvatar)
{
	isAvatar = false;
	auto tryLookup = [](const std::string &id, const char *suffix) -> SpriteFrame * {
		if (id.empty())
			return nullptr;
		if (auto frame = getSpriteFrame(id + suffix))
			return frame;
		std::string base = CharacterDisplayMeta::resolveCanonicalBase(id);
		if (!base.empty() && base != id)
			return getSpriteFrame(base + suffix);
		return nullptr;
	};

	// Prefer 100x88 HUD avatars so all 111+ characters stay crisp inside the 138px NSWOS ring
	if (auto frame = tryLookup(unitId, "_avatar.png"))
	{
		isAvatar = true;
		return frame;
	}
	if (auto frame = tryLookup(unitId, "_rp.png"))
		return frame;

	if (auto frame = tryLookup(fallbackUnit, "_avatar.png"))
	{
		isAvatar = true;
		return frame;
	}
	if (auto frame = tryLookup(fallbackUnit, "_rp.png"))
		return frame;

	if (auto frame = getSpriteFrame("Naruto_avatar.png"))
	{
		isAvatar = true;
		return frame;
	}
	return getSpriteFrame("Naruto_rp.png");
}

Node *HasSlainTemplate::createCircularPortrait(const std::string &unitId, const std::string &fallbackUnit, float targetSize)
{
	bool isAvatar = false;
	SpriteFrame *portraitFrame = resolvePortraitFrame(unitId, fallbackUnit, isAvatar);
	SpriteFrame *ringFrame = getSpriteFrame("killbanner_rp_ring.png");
	SpriteFrame *maskFrame = getSpriteFrame("killbanner_rp_mask.png");

	auto container = Node::create();
	container->setContentSize(CCSize(targetSize, targetSize));
	container->setAnchorPoint(Vec2(0.5f, 0.5f));

	if (!ringFrame || !maskFrame)
	{
		if (portraitFrame)
		{
			auto fallbackSprite = Sprite::createWithSpriteFrame(portraitFrame);
			const CCSize sz = fallbackSprite->getContentSize();
			const float maxDim = std::max(sz.width, sz.height);
			if (maxDim > 0.0f)
				fallbackSprite->setScale(targetSize / maxDim);
			fallbackSprite->setPosition(Vec2(targetSize * 0.5f, targetSize * 0.5f));
			container->addChild(fallbackSprite, 1);
		}
		return container;
	}

	constexpr float kRingCanvas = 138.0f;
	const float innerScale = targetSize / kRingCanvas;

	auto inner = Node::create();
	inner->setContentSize(CCSize(kRingCanvas, kRingCanvas));
	inner->setAnchorPoint(Vec2(0.5f, 0.5f));
	inner->setPosition(Vec2(targetSize * 0.5f, targetSize * 0.5f));
	inner->setScale(innerScale);

	// Solid charcoal circle matches NSWOS _rp.png interior so no portrait corner can look transparent
	auto darkBacking = Sprite::createWithSpriteFrame(maskFrame);
	darkBacking->setColor(ccc3(49, 50, 50));
	darkBacking->setPosition(Vec2(kRingCanvas * 0.5f, kRingCanvas * 0.5f));
	inner->addChild(darkBacking, 0);

	auto stencil = Sprite::createWithSpriteFrame(maskFrame);
	stencil->setPosition(Vec2(kRingCanvas * 0.5f, kRingCanvas * 0.5f));

	auto clipper = ClippingNode::create(stencil);
	clipper->setAlphaThreshold(0.05f);
	clipper->setPosition(Vec2(0.0f, 0.0f));

	if (portraitFrame)
	{
		auto sp = Sprite::createWithSpriteFrame(portraitFrame);
		const CCSize sz = sp->getContentSize();
		if (isAvatar && sz.width >= 70.0f && sz.height >= 60.0f)
		{
			// 100x88 avatars have a bottom-left HUD arc cutout; zooming 1.82x centered at (60,63)
			// keeps the head/face centered inside the 120px inner disc and pushes the arc outside the ring.
			sp->setScale(1.82f);
			sp->setPosition(Vec2(60.0f, 63.0f));
		}
		else
		{
			const float maxDim = std::max(sz.width, sz.height);
			if (maxDim > 0.0f)
				sp->setScale(124.0f / maxDim);
			sp->setPosition(Vec2(kRingCanvas * 0.5f, kRingCanvas * 0.5f));
		}
		clipper->addChild(sp, 1);
	}
	inner->addChild(clipper, 1);

	auto ring = Sprite::createWithSpriteFrame(ringFrame);
	ring->setPosition(Vec2(kRingCanvas * 0.5f, kRingCanvas * 0.5f));
	inner->addChild(ring, 2);

	container->addChild(inner, 1);
	return container;
}

bool HasSlainTemplate::initWithEvent(const EventData &data)
{
	if (!Node::init())
		return false;

	const auto &style = getStyle();
	const bool isTower = data.isTowerDestroy || data.targetId == kRoleTower;

	Node *killerBadge = createCircularPortrait(data.killerId, "Naruto", style.portraitSize);

	SpriteFrame *verbFrame = getSpriteFrame(isTower ? "killbanner_destroy.png" : "killbanner_defeat.png");
	Sprite *verbSprite = verbFrame ? Sprite::createWithSpriteFrame(verbFrame) : Sprite::create();
	verbSprite->setScale(isTower ? style.destroyScale : style.defeatScale);
	const float verbW = verbSprite->getContentSize().width * verbSprite->getScaleX();
	const float verbH = verbSprite->getContentSize().height * verbSprite->getScaleY();

	Node *victimBadge = nullptr;
	if (!isTower)
	{
		victimBadge = createCircularPortrait(data.targetId, "Dummy", style.portraitSize);
	}

	float totalW = style.portraitSize + style.itemGap + verbW;
	if (victimBadge)
		totalW += style.itemGap + style.portraitSize;

	const float bannerH = std::max(style.portraitSize, verbH);
	setContentSize(CCSize(totalW, bannerH));
	setAnchorPoint(Vec2(0.5f, 0.5f));

	const float cy = bannerH * 0.5f;

	if (SpriteFrame *bgFrame = getSpriteFrame(isTower ? "killbanner_destroy_bg.png" : "killbanner_defeat_bg.png"))
	{
		auto bg = Sprite::createWithSpriteFrame(bgFrame);
		bg->setPosition(Vec2(totalW * 0.5f, cy));
		bg->setScaleX(isTower ? style.destroyBgScaleX : style.bgScaleX);
		bg->setScaleY(style.bgScaleY);
		addChild(bg, 0);
	}

	float cx = 0.0f;
	killerBadge->setPosition(Vec2(cx + style.portraitSize * 0.5f, cy));
	addChild(killerBadge, 1);
	cx += style.portraitSize + style.itemGap;

	verbSprite->setPosition(Vec2(cx + verbW * 0.5f, cy));
	addChild(verbSprite, 2);
	cx += verbW;

	if (victimBadge)
	{
		cx += style.itemGap;
		const float victimX = cx + style.portraitSize * 0.5f;
		victimBadge->setPosition(Vec2(victimX, cy));
		addChild(victimBadge, 1);

		if (SpriteFrame *slashFrame = getSpriteFrame("killbanner_defeat2.png"))
		{
			_victimSlash = Sprite::createWithSpriteFrame(slashFrame);
			_victimSlash->setPosition(Vec2(victimX, cy));
			_victimSlash->setScale(style.slashScale * 1.55f);
			_victimSlash->setOpacity(0);
			addChild(_victimSlash, 3);
		}
	}

	if (totalW > style.maxTotalWidth && totalW > 0.0f)
	{
		setScale(style.maxTotalWidth / totalW);
	}

	setPosition(Vec2(winSize.width * 0.5f, winSize.height - style.posYOffsetFromTop));
	return true;
}

void HasSlainTemplate::playNotification(const std::function<void()> &onComplete)
{
	const auto &style = getStyle();
	const float restScale = getScale();
	setScale(restScale * style.popStartScale);

	if (_victimSlash)
	{
		auto delaySlash = DelayTime::create(style.slashDelay);
		auto fadeSlash = FadeIn::create(style.slashDuration);
		auto strikeScale = ScaleTo::create(style.slashDuration, style.slashScale);
		auto strike = Spawn::createWithTwoActions(fadeSlash, strikeScale);
		_victimSlash->runAction(newSequence(delaySlash, strike));
	}

	auto popIn = ScaleTo::create(style.popInDuration, restScale);
	auto hold = DelayTime::create(style.holdDuration);
	auto done = CallFunc::create(onComplete);
	runAction(newSequence(popIn, hold, done));
}
