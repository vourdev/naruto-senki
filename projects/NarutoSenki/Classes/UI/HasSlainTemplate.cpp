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

static std::string resolveSummonOwnerId(const std::string &unitId)
{
	static const std::unordered_map<std::string, const char *> kSummonOwners = {
		{"Akamaru", "Kiba"},
		{"Centipede", "Deidara"},
		{"Karasu", "Kankuro"},
		{"Kurama", "Naruto"},
		{"OugaYatsumeDog", "OugaYatsume"},
		{"PainBadak", "PainChikusudo"},
		{"PainBanteng", "PainChikusudo"},
		{"PainChikusudoNaraka", "PainChikusudo"},
		{"PainDevaPath", "PainChikusudo"},
		{"PainKadal", "PainChikusudo"},
		{"PainKepiting", "PainChikusudo"},
		{"Parents", "Chiyo"},
		{"EidaDaemon", "Eida"},
		{"Sanshouuo", "Kankuro"},
		{"Saso", "Kankuro"},
		{"Slug", "Tsunade"},
		{"SmallSlug", "Tsunade"},
		{"SumireKakeiNue", "SumireKakei"},
		{"SumireKakeiNueSmallSlug", "SumireKakei"},
		{"ThirdKazekage", "Sasori"},
	};
	auto it = kSummonOwners.find(unitId);
	return (it != kSummonOwners.end()) ? it->second : unitId;
}

static Sprite *resolveCenteredSlainSprite(const std::string &unitId, const std::string &fallbackUnit)
{
	auto tryPath = [](const std::string &id) -> Sprite * {
		if (id.empty())
			return nullptr;
		const std::string rel = "UI/NSWOS/hero/slain/" + id + ".png";
		if (FileUtils::sharedFileUtils()->isFileExist(rel))
			return Sprite::create(rel.c_str());
		return nullptr;
	};
	for (const std::string &sourceId : {unitId, fallbackUnit})
	{
		if (sourceId.empty())
			continue;
		if (auto sp = tryPath(sourceId))
			return sp;
		const std::string base = CharacterDisplayMeta::resolveCanonicalBase(sourceId);
		if (!base.empty() && base != sourceId)
		{
			if (auto sp = tryPath(base))
				return sp;
		}
	}
	return tryPath("Naruto");
}

Node *HasSlainTemplate::createCircularPortrait(const std::string &unitId, const std::string &fallbackUnit, float targetSize)
{
	Sprite *slainSprite = resolveCenteredSlainSprite(unitId, fallbackUnit);
	SpriteFrame *ringFrame = getSpriteFrame("killbanner_rp_ring.png");
	SpriteFrame *maskFrame = getSpriteFrame("killbanner_rp_mask.png");

	auto container = Node::create();
	container->setContentSize(CCSize(targetSize, targetSize));
	container->setAnchorPoint(Vec2(0.5f, 0.5f));

	if (!ringFrame || !maskFrame)
	{
		if (slainSprite)
		{
			const CCSize sz = slainSprite->getContentSize();
			const float maxDim = std::max(sz.width, sz.height);
			if (maxDim > 0.0f)
				slainSprite->setScale(targetSize / maxDim);
			slainSprite->setPosition(Vec2(targetSize * 0.5f, targetSize * 0.5f));
			container->addChild(slainSprite, 1);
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

	// Solid charcoal circle matches the portrait disc interior so no corner can look transparent
	auto darkBacking = Sprite::createWithSpriteFrame(maskFrame);
	darkBacking->setColor(ccc3(49, 50, 50));
	darkBacking->setPosition(Vec2(kRingCanvas * 0.5f, kRingCanvas * 0.5f));
	inner->addChild(darkBacking, 0);

	auto stencil = Sprite::createWithSpriteFrame(maskFrame);
	stencil->setPosition(Vec2(kRingCanvas * 0.5f, kRingCanvas * 0.5f));

	auto clipper = ClippingNode::create(stencil);
	clipper->setAlphaThreshold(0.05f);
	clipper->setPosition(Vec2(0.0f, 0.0f));

	if (slainSprite)
	{
		const CCSize sz = slainSprite->getContentSize();
		const float coverDim = std::min(sz.width, sz.height);
		if (coverDim > 0.0f)
			slainSprite->setScale(132.0f / coverDim);
		slainSprite->setPosition(Vec2(kRingCanvas * 0.5f, kRingCanvas * 0.5f));
		clipper->addChild(slainSprite, 1);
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

	Node *killerBadge = createCircularPortrait(resolveSummonOwnerId(data.killerId), "Naruto", style.portraitSize);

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
			_victimSlash->setScale(style.slashScale * 1.3f);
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
