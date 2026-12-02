#include "UI/OugisCutInTemplate.h"
#include "Data/CharacterDisplayMeta.h"
#include <algorithm>
#include <unordered_map>

namespace
{
constexpr float kPanelWidth = 467.0f;
constexpr float kPanelHeight = 360.0f;
} // namespace

OugisCutInTemplate *OugisCutInTemplate::create(const std::string &heroName, Group casterGroup, bool isAllySide)
{
	auto node = new OugisCutInTemplate();
	if (node && node->initWithData(heroName, casterGroup, isAllySide))
	{
		node->autorelease();
		return node;
	}
	CC_SAFE_DELETE(node);
	return nullptr;
}

std::string OugisCutInTemplate::resolveNswosAlias(const std::string &heroName)
{
	static const std::unordered_map<std::string, const char *> kAliases = {
		{"YugitoEdo", "Yugito"},
		{"HanJinchuriki", "Han"},
		{"NarutoSage", "SageNaruto"},
		{"SageNaruto", "SageNaruto"},
		{"NarutoRikudo", "NarutoRikudou"},
		{"SasukeImmortal", "ImmortalSasuke"},
		{"JiraiyaSage", "SageJiraiya"},
		{"Sasuke", "ImmortalSasuke"},
		{"HinataWar", "Hinata"},
		{"Choji2", "Choji"},
		{"Jugo2", "Jugo"},
		{"Kimimaro2", "Kimimaro"},
		{"Anko3", "Anko"},
		{"ETMadara", "MadaraUchiha"},
		{"NarutoHarem", "Naruto"},
		{"AnimalPath", "Nagato"},
		{"AsuraPath", "Nagato"},
		{"DevaPath", "Nagato"},
		{"NarakaPath", "Nagato"},
	};
	auto it = kAliases.find(heroName);
	if (it != kAliases.end())
		return it->second;
	return heroName;
}

SpriteFrame *OugisCutInTemplate::resolveNswosCutInFrame(const std::string &heroName)
{
	const std::string resolved = resolveNswosAlias(heroName);
	const std::string frameKey = format("nswos_cutin_{}.png", resolved);
	if (auto frame = getSpriteFrame(frameKey))
		return frame;

	const std::string filePath = format("OugisNSWOS/{}_CutIn.png", resolved);
	if (FileUtils::sharedFileUtils()->isFileExist(filePath))
	{
		addSingleSprite(filePath, frameKey);
		return getSpriteFrame(frameKey);
	}
	return nullptr;
}

void OugisCutInTemplate::preloadForHero(const std::string &heroName)
{
	std::string cur = heroName;
	for (int hop = 0; hop < 3 && !cur.empty(); ++hop)
	{
		resolveNswosCutInFrame(cur);
		const char *nextForm = CharacterRegistry::getTransformTarget(cur);
		if (!nextForm || cur == nextForm)
			break;
		cur = nextForm;
	}
}

SpriteFrame *OugisCutInTemplate::resolveFallbackFrame(const std::string &heroName, bool &isHalfPortrait)
{
	isHalfPortrait = false;
	const std::string base = CharacterDisplayMeta::resolveCanonicalBase(heroName);
	const std::string candidates[] = {heroName, base};

	auto tryNswosHalf = [](const std::string &id) -> SpriteFrame * {
		if (id.empty())
			return nullptr;
		const std::string key = format("nswos_half_{}.png", id);
		if (auto frame = getSpriteFrame(key))
			return frame;
		const std::string path = format("UI/NSWOS/hero/half/{}.png", id);
		if (FileUtils::sharedFileUtils()->isFileExist(path))
		{
			addSingleSprite(path, key);
			return getSpriteFrame(key);
		}
		return nullptr;
	};

	auto tryHalf = [](const std::string &id) -> SpriteFrame * {
		if (id.empty())
			return nullptr;
		const std::string key = format("{}_half.png", id);
		if (auto frame = getSpriteFrame(key))
			return frame;
		const std::string path = format("Select/{}_half.png", id);
		if (FileUtils::sharedFileUtils()->isFileExist(path))
		{
			addSingleSprite(path, key);
			return getSpriteFrame(key);
		}
		return nullptr;
	};

	auto tryCutIn = [](const std::string &id) -> SpriteFrame * {
		if (id.empty())
			return nullptr;
		const std::string key = format("{}_CutIn.png", id);
		if (auto frame = getSpriteFrame(key))
			return frame;
		const std::string path = format("Ougis/{}_CutIn.png", id);
		if (FileUtils::sharedFileUtils()->isFileExist(path))
		{
			addSingleSprite(path, key);
			return getSpriteFrame(key);
		}
		return nullptr;
	};

	for (const auto &cand : candidates)
	{
		if (auto frame = tryNswosHalf(cand))
		{
			isHalfPortrait = true;
			return frame;
		}
	}
	for (const auto &cand : candidates)
	{
		if (auto frame = tryCutIn(cand))
			return frame;
	}
	for (const auto &cand : candidates)
	{
		if (auto frame = tryHalf(cand))
		{
			isHalfPortrait = true;
			return frame;
		}
	}
	if (auto frame = tryHalf("Naruto"))
	{
		isHalfPortrait = true;
		return frame;
	}
	return tryCutIn("Naruto");
}

bool OugisCutInTemplate::initWithData(const std::string &heroName, Group casterGroup, bool isAllySide)
{
	RETURN_FALSE_IF(!Node::init());

	const bool isLeftSide = (casterGroup == Group::Konoha);
	const bool flipX = !isLeftSide;

	auto panel = Node::create();
	panel->setContentSize(CCSize(kPanelWidth, kPanelHeight));
	panel->setAnchorPoint(isLeftSide ? Vec2(0.0f, 0.0f) : Vec2(1.0f, 0.0f));

	// Full-height NSWOS diagonal banner spanning the entire vertical screen
	const float panelScale = winSize.height / kPanelHeight;
	panel->setScale(panelScale);

	auto fitPanelLayer = [](Sprite *sp) {
		if (!sp)
			return;
		const CCSize sz = sp->getContentSize();
		if (sz.width > 0.0f && sz.height > 0.0f &&
			(std::abs(sz.width - kPanelWidth) > 0.5f || std::abs(sz.height - kPanelHeight) > 0.5f))
		{
			sp->setScaleX(kPanelWidth / sz.width);
			sp->setScaleY(kPanelHeight / sz.height);
		}
	};

	// 1. Diagonal energy backdrop (blue for ally, red for enemy)
	const char *bgFrameName = isAllySide ? "nswos_ult_CutBg.png" : "nswos_ult_CutBg2.png";
	if (auto bgFrame = getSpriteFrame(bgFrameName))
	{
		auto cutBg = Sprite::createWithSpriteFrame(bgFrame);
		cutBg->setAnchorPoint(Vec2(0.0f, 0.0f));
		cutBg->setPosition(Vec2(0.0f, 0.0f));
		cutBg->setFlipX(flipX);
		fitPanelLayer(cutBg);
		panel->addChild(cutBg, 0);
	}

	// 2. 20-frame diagonal speedlines
	Vector<SpriteFrame *> lineFrames;
	for (int i = 1; i <= 20; ++i)
	{
		if (auto frame = getSpriteFrame("nswos_ult_CutLine_{:02d}.png", i))
			lineFrames.pushBack(frame);
	}
	if (!lineFrames.empty())
	{
		auto cutLine = Sprite::createWithSpriteFrame(lineFrames.at(0));
		cutLine->setAnchorPoint(Vec2(0.0f, 0.0f));
		cutLine->setPosition(Vec2(0.0f, 0.0f));
		cutLine->setFlipX(flipX);
		fitPanelLayer(cutLine);
		auto anim = Animation::createWithSpriteFrames(lineFrames, 0.045f);
		cutLine->runAction(RepeatForever::create(Animate::create(anim)));
		panel->addChild(cutLine, 1);
	}

	// 3. Diagonal cyber frames (colored accent + black lightning edge) behind the portrait so the character pops out
	const char *accentFrameName = isAllySide ? "nswos_ult_frame_1.png" : "nswos_ult_frame_2.png";
	if (auto accentFrame = getSpriteFrame(accentFrameName))
	{
		auto frameAccent = Sprite::createWithSpriteFrame(accentFrame);
		frameAccent->setAnchorPoint(Vec2(0.0f, 0.0f));
		frameAccent->setPosition(Vec2(0.0f, 0.0f));
		frameAccent->setFlipX(flipX);
		fitPanelLayer(frameAccent);
		panel->addChild(frameAccent, 2);
	}
	if (auto edgeFrame = getSpriteFrame("nswos_ult_frame_3.png"))
	{
		auto frameEdge = Sprite::createWithSpriteFrame(edgeFrame);
		frameEdge->setAnchorPoint(Vec2(0.0f, 0.0f));
		frameEdge->setPosition(Vec2(0.0f, 0.0f));
		frameEdge->setFlipX(flipX);
		fitPanelLayer(frameEdge);
		panel->addChild(frameEdge, 3);
	}

	// 4. Portrait: official NSWOS CutIn or diagonal-clipped fallback on top of the frame edges
	if (auto nswosFrame = resolveNswosCutInFrame(heroName))
	{
		auto cutIn = Sprite::createWithSpriteFrame(nswosFrame);
		cutIn->setAnchorPoint(Vec2(0.0f, 0.0f));
		cutIn->setPosition(Vec2(0.0f, 0.0f));
		cutIn->setFlipX(flipX);
		fitPanelLayer(cutIn);
		panel->addChild(cutIn, 4);
	}
	else
	{
		bool isHalf = false;
		if (auto fallbackFrame = resolveFallbackFrame(heroName, isHalf))
		{
			auto portrait = Sprite::createWithSpriteFrame(fallbackFrame);
			const CCSize sz = portrait->getContentSize();
			const float targetH = isHalf ? 320.0f : 285.0f;
			if (sz.height > 0.0f)
				portrait->setScale(targetH / sz.height);
			portrait->setAnchorPoint(Vec2(0.5f, 0.0f));
			portrait->setPosition(Vec2(isLeftSide ? 235.0f : (kPanelWidth - 235.0f), 0.0f));
			portrait->setFlipX(flipX);

			if (auto maskFrame = getSpriteFrame("ult_cut_mask.png"))
			{
				auto stencil = Sprite::createWithSpriteFrame(maskFrame);
				stencil->setAnchorPoint(Vec2(0.0f, 0.0f));
				stencil->setPosition(Vec2(0.0f, 0.0f));
				stencil->setFlipX(flipX);

				auto clipper = ClippingNode::create(stencil);
				clipper->setAlphaThreshold(0.05f);
				clipper->setPosition(Vec2(0.0f, 0.0f));
				clipper->addChild(portrait);
				panel->addChild(clipper, 4);
			}
			else
			{
				panel->addChild(portrait, 4);
			}
		}
	}

	const float scaledWidth = kPanelWidth * panelScale;
	const float offscreenX = isLeftSide ? -scaledWidth : (winSize.width + scaledWidth);
	const float targetX = isLeftSide ? 0.0f : winSize.width;
	panel->setPosition(Vec2(offscreenX, 0.0f));
	panel->runAction(EaseOut::create(MoveTo::create(0.24f, Vec2(targetX, 0.0f)), 2.5f));

	addChild(panel);
	return true;
}
