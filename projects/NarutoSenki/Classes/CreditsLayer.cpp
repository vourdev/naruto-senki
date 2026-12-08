#include "CreditsLayer.h"
#include "StartMenu.h"
#include "Constants/UiFlowKeys.hpp"
#include "UI/NswosTheme.hpp"

namespace
{
using nswos::u;

enum class CreditKind
{
	Banner,
	Section,
	Entry,
	Note,
	Spacer,
};

struct CreditLine
{
	CreditKind kind;
	const char *text;
};

static const CreditLine kCreditLines[] = {
	{CreditKind::Banner, "NARUTO SENKI : WAR OF SHINOBI"},
	{CreditKind::Note, "Non-Commercial Fan Project"},
	{CreditKind::Spacer, ""},

	{CreditKind::Section, "ORIGINAL NARUTO SENKI ENGINE"},
	{CreditKind::Entry, "Zakume"},
	{CreditKind::Entry, "BlackIsle (Cao Lisheng)"},
	{CreditKind::Entry, "HTTP://WWW.ZAKUME.NET/"},
	{CreditKind::Spacer, ""},

	{CreditKind::Section, "NSWOS & NINJA LEGENDS"},
	{CreditKind::Entry, "Donquixote Senki (NSWOS Mod)"},
	{CreditKind::Entry, "Rudi Gm"},
	{CreditKind::Note, "NSWOS UI & Sound Overhaul"},
	{CreditKind::Spacer, ""},

	{CreditKind::Section, "BLACKSOUL & KENSHIN EDITION"},
	{CreditKind::Entry, "ZoD3V"},
	{CreditKind::Entry, "Online Wifi P2P & Engine Rebuild"},
	{CreditKind::Entry, "AI Profiles, Balance & NSWOS Pipeline"},
	{CreditKind::Spacer, ""},

	{CreditKind::Section, "CHARACTER & SPRITE CREATORS"},
	{CreditKind::Entry, "Vaydra (Eida & Boruto)"},
	{CreditKind::Entry, "Alex (Daemon)"},
	{CreditKind::Entry, "Aqshal Desu (Hiruko & Packs)"},
	{CreditKind::Entry, "MWF & V5 - V12 Character Contributors"},
	{CreditKind::Spacer, ""},

	{CreditKind::Section, "ORIGINAL SPECIAL THANKS"},
	{CreditKind::Entry, "Neimad  |  Zoso  |  benhazard"},
	{CreditKind::Entry, "DeviantArt 2D Render Artists"},
	{CreditKind::Note, "Naruto assets & copyrights belong to"},
	{CreditKind::Note, "Bandai Namco, Masashi Kishimoto & respective creators"},
	{CreditKind::Spacer, ""},

	{CreditKind::Banner, "THANK YOU FOR PLAYING!"},
};
} // namespace

bool CreditsLayer::init()
{
	RETURN_FALSE_IF(!Layer::init());

	const float w = winSize.width;
	const float h = winSize.height;
	const float cx = w * 0.5f;

	addChild(nswos::cover("menu/menu_bg"), -5);
	nswos::addFogs(this, -4, -3);

	auto backdrop = LayerColor::create(ccc4(10, 8, 12, 138), w, h);
	addChild(backdrop, -2);

	auto titleBrush = nswos::sprite("menu/brush", 0.36f);
	if (titleBrush)
	{
		titleBrush->setPosition(Vec2(cx, h - u(32)));
		addChild(titleBrush, 4);
	}
	auto titleLbl = CCLabelBMFont::create("CREDITS", nswos::kFontReggae);
	titleLbl->setColor(nswos::kColorWarmGold);
	titleLbl->setScale(nswos::textScale(nswos::kFontReggae, nswos::type::Title + 2.0f));
	titleLbl->setPosition(Vec2(cx, h - u(32)));
	addChild(titleLbl, 5);

	const float boxW = MIN(w - u(80), u(440));
	const float viewBot = u(24);
	const float viewTop = h - u(58);
	const float viewH = MAX(120.0f, viewTop - viewBot);
	const float viewLeft = cx - boxW * 0.5f;

	auto panelBg = LayerColor::create(ccc4(12, 10, 16, 120), boxW, viewH);
	panelBg->setPosition(Vec2(viewLeft, viewBot));
	addChild(panelBg, 1);

	auto topBorder = LayerColor::create(nswos::kColorGoldRim, boxW, 1.0f);
	topBorder->setPosition(Vec2(viewLeft, viewTop));
	addChild(topBorder, 2);

	auto botBorder = LayerColor::create(nswos::kColorGoldRim, boxW, 1.0f);
	botBorder->setPosition(Vec2(viewLeft, viewBot));
	addChild(botBorder, 2);

	auto stencil = LayerColor::create(ccc4(255, 255, 255, 255), boxW, viewH);
	stencil->setPosition(Vec2(viewLeft, viewBot));
	auto clipper = ClippingNode::create(stencil);
	addChild(clipper, 3);

	_scrollNode = Node::create();
	clipper->addChild(_scrollNode, 1);

	float curY = 0.0f;
	for (const auto &line : kCreditLines)
	{
		if (line.kind == CreditKind::Spacer)
		{
			curY -= 16.0f;
			continue;
		}
		const char *font = nswos::kFont;
		float fontHeight = nswos::type::Body;
		ccColor3B color = nswos::kColorText;
		float step = 18.0f;

		switch (line.kind)
		{
		case CreditKind::Banner:
			font = nswos::kFontReggae;
			fontHeight = nswos::type::Title;
			color = nswos::kColorWarmGold;
			step = 24.0f;
			break;
		case CreditKind::Section:
			font = nswos::kFontSerif;
			fontHeight = nswos::type::Heading;
			color = nswos::kGold;
			step = 21.0f;
			break;
		case CreditKind::Note:
			font = nswos::kFont;
			fontHeight = nswos::type::Caption;
			color = nswos::kColorMuted;
			step = 15.0f;
			break;
		case CreditKind::Entry:
		default:
			font = nswos::kFont;
			fontHeight = nswos::type::Body;
			color = nswos::kColorText;
			step = 18.0f;
			break;
		}

		auto lbl = CCLabelBMFont::create(line.text, font);
		lbl->setColor(color);
		const float baseScale = nswos::textScale(font, fontHeight);
		const float maxW = boxW - u(24);
		const float wScale = maxW / MAX(1.0f, lbl->getContentSize().width);
		lbl->setScale(MIN(baseScale, wScale));
		lbl->setPosition(Vec2(cx, curY));
		_scrollNode->addChild(lbl);
		curY -= step;
	}

	const float totalHeight = -curY;
	_scrollStartY = viewBot - 18.0f;
	_scrollEndY = viewTop + totalHeight + 24.0f;
	_scrollDuration = MAX(14.0f, (_scrollEndY - _scrollStartY) / 26.0f);

	auto topFade = CCLayerGradient::create(ccc4(10, 8, 12, 0), ccc4(10, 8, 12, 220), Vec2(0, 1));
	topFade->setContentSize(CCSize(boxW, 24.0f));
	topFade->setPosition(Vec2(viewLeft, viewTop - 24.0f));
	clipper->addChild(topFade, 2);

	auto botFade = CCLayerGradient::create(ccc4(10, 8, 12, 220), ccc4(10, 8, 12, 0), Vec2(0, 1));
	botFade->setContentSize(CCSize(boxW, 24.0f));
	botFade->setPosition(Vec2(viewLeft, viewBot));
	clipper->addChild(botFade, 2);

	addChild(nswos::backButton(this, menu_selector(CreditsLayer::onReturnBtn)), 15);

	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM"))
		SimpleAudioEngine::sharedEngine()->playBackgroundMusic(CREDITS_MUSIC, true);

	startScrolling();

	return true;
}

void CreditsLayer::startScrolling()
{
	if (!_scrollNode)
		return;
	_scrollNode->stopAllActions();
	_scrollNode->setPosition(Vec2(0, _scrollStartY));
	auto moveUp = MoveTo::create(_scrollDuration, Vec2(0, _scrollEndY));
	auto loop = CallFunc::create(std::bind(&CreditsLayer::restartCredits, this));
	_scrollNode->runAction(newSequence(moveUp, loop));
}

void CreditsLayer::restartCredits()
{
	startScrolling();
}

void CreditsLayer::onEnterTransitionDidFinish()
{
	Layer::onEnterTransitionDidFinish();
	setKeypadEnabled(true);
}

void CreditsLayer::keyBackClicked()
{
	setKeypadEnabled(false);
	if (_scrollNode)
		_scrollNode->stopAllActions();

	lua_call_func(UiFlowKeys::kCreditsBackToStartMenu);
}

void CreditsLayer::onReturnBtn(Ref *sender)
{
	(void)sender;
	keyBackClicked();
}
