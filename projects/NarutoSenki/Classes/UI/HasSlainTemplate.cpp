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

Node *HasSlainTemplate::createOutlinedText(const std::string &text, const char *font, int fontSize,
										   float scale, const ccColor3B &fillColor,
										   const ccColor3B &outlineColor, float outlinePx)
{
	static const float kOffsets[8][2] = {
		{-1.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, -1.0f}, {0.0f, 1.0f},
		{-0.7f, -0.7f}, {0.7f, -0.7f}, {-0.7f, 0.7f}, {0.7f, 0.7f},
	};

	auto mainLbl = CCLabelTTF::create(text.c_str(), font, fontSize);
	const CCSize raw = mainLbl->getContentSize();
	const float w = raw.width * scale;
	const float h = raw.height * scale;

	auto holder = Node::create();
	holder->setContentSize(CCSize(w, h));
	holder->setAnchorPoint(Vec2(0.0f, 0.5f));

	const float cx = w * 0.5f;
	const float cy = h * 0.5f;

	for (const auto &off : kOffsets)
	{
		auto stroke = CCLabelTTF::create(text.c_str(), font, fontSize);
		stroke->setColor(outlineColor);
		stroke->setScale(scale);
		stroke->setAnchorPoint(Vec2(0.5f, 0.5f));
		stroke->setPosition(Vec2(cx + off[0] * outlinePx, cy + off[1] * outlinePx));
		holder->addChild(stroke, 0);
	}

	mainLbl->setColor(fillColor);
	mainLbl->setScale(scale);
	mainLbl->setAnchorPoint(Vec2(0.5f, 0.5f));
	mainLbl->setPosition(Vec2(cx, cy));
	holder->addChild(mainLbl, 1);

	return holder;
}

Sprite *HasSlainTemplate::createPortraitSafe(const std::string &unitId, const std::string &fallbackUnit)
{
	SpriteFrame *frame = nullptr;
	if (!unitId.empty())
	{
		frame = getSpriteFrame(unitId + "_rp.png");
		if (!frame)
		{
			std::string base = CharacterDisplayMeta::resolveCanonicalBase(unitId);
			if (!base.empty() && base != unitId)
				frame = getSpriteFrame(base + "_rp.png");
		}
	}
	if (!frame && !fallbackUnit.empty())
		frame = getSpriteFrame(fallbackUnit + "_rp.png");
	if (!frame)
		frame = getSpriteFrame("Naruto_rp.png");

	return frame ? Sprite::createWithSpriteFrame(frame) : Sprite::create();
}

bool HasSlainTemplate::initWithEvent(const EventData &data)
{
	if (!Node::init())
		return false;

	const auto &style = getStyle();
	const bool isTower = data.isTowerDestroy || data.targetId == kRoleTower;

	const std::string killerName = CharacterDisplayMeta::getBaseDisplayName(data.killerId);
	const std::string targetName = CharacterDisplayMeta::getBaseDisplayName(data.targetId);
	const std::string verbText = isTower ? "HAS DESTROYED" : "HAS SLAIN";

	Sprite *killerPortrait = createPortraitSafe(data.killerId, "Naruto");
	Node *killerLabel = createOutlinedText(
		killerName, style.fontFamily, style.nameFontSize, style.baseScale,
		style.killerColor, style.outlineColor, style.outlinePx);
	Node *verbLabel = createOutlinedText(
		verbText, style.fontFamily, style.verbFontSize, style.baseScale,
		isTower ? style.destroyVerbColor : style.slainVerbColor,
		style.outlineColor, style.outlinePx);
	Node *targetLabel = createOutlinedText(
		targetName, style.fontFamily, style.nameFontSize, style.baseScale,
		style.targetColor, style.outlineColor, style.outlinePx);

	Sprite *targetPortrait = nullptr;
	if (!isTower)
	{
		targetPortrait = createPortraitSafe(data.targetId, "Dummy");
	}

	auto sizePortrait = [&style](Sprite *sp) -> float {
		if (!sp) return 0.0f;
		float maxDim = std::max(sp->getContentSize().width, sp->getContentSize().height);
		if (maxDim > 0.0f)
			sp->setScale(style.portraitSize / maxDim);
		return style.portraitSize;
	};

	const float kpW = sizePortrait(killerPortrait);
	const float klW = killerLabel->getContentSize().width;
	const float vlW = verbLabel->getContentSize().width;
	const float tlW = targetLabel->getContentSize().width;
	const float tpW = targetPortrait ? sizePortrait(targetPortrait) : 0.0f;

	float totalW = kpW + style.itemGap + klW + style.itemGap + vlW + style.itemGap + tlW;
	if (targetPortrait)
		totalW += style.itemGap + tpW;

	const float bannerH = std::max(style.portraitSize, killerLabel->getContentSize().height);
	setContentSize(CCSize(totalW, bannerH));
	setAnchorPoint(Vec2(0.5f, 0.5f));

	const float cy = bannerH * 0.5f;
	float cx = 0.0f;

	if (killerPortrait)
	{
		killerPortrait->setAnchorPoint(Vec2(0.5f, 0.5f));
		killerPortrait->setPosition(Vec2(cx + kpW * 0.5f, cy));
		addChild(killerPortrait, 1);
		cx += kpW + style.itemGap;
	}

	killerLabel->setPosition(Vec2(cx, cy));
	addChild(killerLabel, 2);
	cx += klW + style.itemGap;

	verbLabel->setPosition(Vec2(cx, cy));
	addChild(verbLabel, 2);
	cx += vlW + style.itemGap;

	targetLabel->setPosition(Vec2(cx, cy));
	addChild(targetLabel, 2);
	cx += tlW;

	if (targetPortrait)
	{
		cx += style.itemGap;
		targetPortrait->setAnchorPoint(Vec2(0.5f, 0.5f));
		targetPortrait->setPosition(Vec2(cx + tpW * 0.5f, cy));
		addChild(targetPortrait, 1);
	}

	// Keep wide dynamic names clear of the top-left player HUD and top-right minimap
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

	auto popIn = ScaleTo::create(style.popInDuration, restScale);
	auto hold = DelayTime::create(style.holdDuration);
	auto done = CallFunc::create(onComplete);
	runAction(newSequence(popIn, hold, done));
}
