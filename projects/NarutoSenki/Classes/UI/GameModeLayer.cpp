#include "StartMenu.h"
#include "UI/GameModeLayer.h"
#include "UI/ModeMenuButton.hpp"
#include "Constants/UiFlowKeys.hpp"
#include "UI/NswosTheme.hpp"
#include <cmath>

extern const GameData kDefaultGameData;

namespace
{
using nswos::u;

struct ModeCard
{
	GameMode mode;
	const char *image;
};

// 2 rows x 4: versus modes on top, special modes below.
const ModeCard kCards[] = {
	{GameMode::OneVsOne, "mode/card_1v1"},
	{GameMode::Deathmatch, "mode/card_2v2"},
	{GameMode::Classic, "mode/card_3v3"},
	{GameMode::HardCore_4Vs4, "mode/card_4v4"},
	{GameMode::Training, "mode/card_training"},
	{GameMode::Boss, "mode/card_boss"},
	{GameMode::Clone, "mode/card_clone"},
	{GameMode::Musou, "mode/card_musou"},
};
constexpr int kColumns = 4;
constexpr float kRefCardHeight = 496.0f;
constexpr float kCardAspect = 328.0f / kRefCardHeight;
} // namespace

bool GameModeLayer::init()
{
	if (!Layer::init())
		return false;

	// Free Battle keeps the lobby music playing (no separate mode-select track)
	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM", true) &&
		!SimpleAudioEngine::sharedEngine()->isBackgroundMusicPlaying())
		SimpleAudioEngine::sharedEngine()->playBackgroundMusic(LOBBY_MUSIC, true);

	// Mode select (from the reference screenshots): 4 big cards per page, page arrows on both sides,
	// leaf back button top-left, no title / caption.
	const float w = winSize.width, h = winSize.height;

	addChild(nswos::cover("mode/bg"), -100);
	nswos::addFogs(this, -99, -98);

	initModeData();

	const float pitch = 143.6f, cardH0 = 194.0f;
	const float k = MIN(1.0f, (w - 80) / (3 * pitch + cardH0 * kCardAspect));
	const float cardH = cardH0 * k;
	_cardHeight = cardH;
	cardScale = cardH / kRefCardHeight;
	const float cy = h / 2 - 2;

	_pages = Node::create();
	addChild(_pages, 4);

	int index = 0;
	for (const auto &card : kCards)
	{
		auto btn = ModeMenuButton::create(nswos::path(card.image));
		btn->mode = card.mode;
		btn->setDelegate(this);
		btn->setScale(cardScaleFor(btn));
		const int page = index / 4, slot = index % 4;
		btn->setPosition(Vec2(page * w + w / 2 + (slot - 1.5f) * pitch * k, cy));
		btn->setOpacity(0);
		btn->runAction(newSequence(DelayTime::create(0.06f * slot), FadeIn::create(0.3f)));
		if (card.mode == GameMode::HardCore_4Vs4)
		{
			const auto sz = btn->getContentSize();
			auto badge = LayerColor::create(ccc4(18, 10, 12, 215), 210.0f, 34.0f);
			badge->ignoreAnchorPointForPosition(false);
			badge->setAnchorPoint(Vec2(0.5f, 0.5f));
			badge->setPosition(Vec2(sz.width * 0.5f, 114.0f));
			badge->setOpacity(0);
			badge->runAction(newSequence(DelayTime::create(0.06f * slot), FadeTo::create(0.3f, 215)));
			auto lbl = CCLabelBMFont::create("Disabled Gear", nswos::kFont);
			lbl->setScale(nswos::textScale(nswos::kFont, 26.0f));
			lbl->setColor(nswos::kColorWarmGold);
			lbl->setPosition(Vec2(105.0f, 17.0f));
			lbl->setOpacity(0);
			lbl->runAction(newSequence(DelayTime::create(0.06f * slot), FadeIn::create(0.3f)));
			badge->addChild(lbl, 1);
			btn->addChild(badge, 5);
		}
		menuButtons[card.mode] = btn;
		_pages->addChild(btn, 4);
		index++;
	}
	_pageCount = (index + 3) / 4;

	for (size_t i = 0; i < menuButtons.size(); i++)
	{
		if (menuButtons.at(i) && modes.at(i).isLocked)
		{
			menuButtons.at(i)->useMask2 = modes.at(i).useMask2;
			menuButtons.at(i)->lock();
		}
	}

	auto arrowL = nswos::imageItem("select/arrow_l", "select/arrow_l", 0.07f, this, menu_selector(GameModeLayer::onPrevPage));
	auto arrowR = nswos::imageItem("select/arrow_r", "select/arrow_r", 0.07f, this, menu_selector(GameModeLayer::onNextPage));
	const float arrowDx = 2 * pitch * k + 6;
	arrowL->setPosition(Vec2(w / 2 - arrowDx - 8, cy));
	arrowR->setPosition(Vec2(w / 2 + arrowDx + 8, cy));
	auto arrows = Menu::create(arrowL, arrowR, nullptr);
	arrows->setPosition(Vec2(0, 0));
	addChild(arrows, 15);
	auto bobL = MoveBy::create(1, Vec2(-6, 0));
	arrowL->runAction(RepeatForever::create(newSequence(bobL, bobL->reverse())));
	auto bobR = MoveBy::create(1, Vec2(6, 0));
	arrowR->runAction(RepeatForever::create(newSequence(bobR, bobR->reverse())));

	auto back = nswos::backButton(this, menu_selector(GameModeLayer::backToMenu));
	addChild(back, 15);

	// default highlight on 3 VS 3 (first tap still selects, second tap enters)
	showSelection(GameMode::Classic);

	return true;
}

void GameModeLayer::onEnter()
{
	Layer::onEnter();
	Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, 5, false);
	setKeypadEnabled(true);
}

void GameModeLayer::onExit()
{
	setKeypadEnabled(false);
	Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
	Layer::onExit();
}

void GameModeLayer::keyBackClicked()
{
	if (_leaving)
		return;
	backToMenu(nullptr);
}

bool GameModeLayer::ccTouchBegan(Touch *touch, Event *event)
{
	if (_pageCount <= 1 || !isVisible() || !_pages)
		return false;
	for (const auto &m : modes)
		if (m.isLocked)
			return false;
	auto pt = convertTouchToNodeSpace(touch);
	_swipeStartX = pt.x;
	_swipeStartY = pt.y;
	_swipeBaseX = _pages->getPositionX();
	_swiping = false;
	_swipeConsumed = false;
	return true;
}

void GameModeLayer::ccTouchMoved(Touch *touch, Event *event)
{
	if (!_pages)
		return;
	auto pt = convertTouchToNodeSpace(touch);
	float dx = pt.x - _swipeStartX;
	float dy = pt.y - _swipeStartY;
	if (!_swiping)
	{
		if (fabsf(dx) <= 6.0f || fabsf(dx) < fabsf(dy))
			return;
		_swiping = true;
		_swipeConsumed = true;
		_pages->stopAllActions();
	}
	float minX = -(_pageCount - 1) * winSize.width;
	float x = _swipeBaseX + dx;
	if (x > 0.0f)
		x *= 0.35f;
	else if (x < minX)
		x = minX + (x - minX) * 0.35f;
	_pages->setPositionX(x);
}

void GameModeLayer::ccTouchEnded(Touch *touch, Event *event)
{
	if (!_swiping)
		return;
	_swiping = false;
	float dx = convertTouchToNodeSpace(touch).x - _swipeStartX;
	int target = _page;
	if (dx < -winSize.width * 0.12f && _page + 1 < _pageCount)
		target = _page + 1;
	else if (dx > winSize.width * 0.12f && _page - 1 >= 0)
		target = _page - 1;
	showPage(target);
}

void GameModeLayer::ccTouchCancelled(Touch *touch, Event *event)
{
	if (!_swiping)
		return;
	_swiping = false;
	showPage(_page);
}

void GameModeLayer::showPage(int page)
{
	_page = (page + _pageCount) % _pageCount;
	_pages->stopAllActions();
	_pages->runAction(CCEaseSineOut::create(MoveTo::create(0.3f, Vec2(-_page * winSize.width, 0))));
}

void GameModeLayer::onPrevPage(Ref *sender)
{
	nswos::playUiSfx(nswos::UiSfx::Hover);
	showPage(_page - 1);
}

void GameModeLayer::onNextPage(Ref *sender)
{
	nswos::playUiSfx(nswos::UiSfx::Hover);
	showPage(_page + 1);
}

float GameModeLayer::cardScaleFor(const Node *btn) const
{
	const float height = btn ? btn->getContentSize().height : 0.0f;
	return height > 0.0f ? (_cardHeight / height) : cardScale;
}

void GameModeLayer::showSelection(GameMode mode)
{
	auto btn = menuButtons[(size_t)mode];
	if (!btn)
		return;

	if (!selectionFrame)
	{
		selectionFrame = Sprite::create(nswos::path("mode/frame").c_str());
		_pages->addChild(selectionFrame, 10);
	}
	// the selected card grows a little; frame and cards share a target height across 1x/2x card art
	constexpr float kSelectedGrow = 1.06f;
	for (auto other : menuButtons)
		if (other && other != btn)
		{
			other->runAction(ScaleTo::create(0.12f, cardScaleFor(other)));
			_pages->reorderChild(other, 4);
		}
	_pages->reorderChild(btn, 5);
	btn->runAction(ScaleTo::create(0.12f, cardScaleFor(btn) * kSelectedGrow));
	selectionFrame->setScale(cardScale * kSelectedGrow);
	selectionFrame->setPosition(btn->getPosition());
	selectionFrame->stopAllActions();
	selectionFrame->setOpacity(255);
	selectionFrame->runAction(RepeatForever::create(newSequence(FadeTo::create(0.45f, 90), FadeTo::create(0.45f, 255))));
}

void GameModeLayer::backToMenu(Ref *sender)
{
	(void)sender;
	if (_leaving)
		return;
	_leaving = true;
	setKeypadEnabled(false);
	for (size_t i = 0; i < modes.size(); i++)
		modes.at(i).isLocked = true;
	nswos::playUiSfx(nswos::UiSfx::Cancel);
	// StartMenu::onEnter starts the lobby music

	auto menuScene = Scene::create();
	auto menuLayer = StartMenu::create();
	menuScene->addChild(menuLayer);
	Director::sharedDirector()->replaceScene(TransitionFade::create(1.0f, menuScene));
}

void GameModeLayer::initModeData()
{
	modes[GameMode::OneVsOne] = {"1 VS 1", ""};
	modes[GameMode::Classic] = {"3 VS 3", ""};
	modes[GameMode::FourVsFour] = {"4 VS 4", ""};
	modes[GameMode::HardCore_4Vs4] = {"4 VS 4", "HardCore"};
	modes[GameMode::Boss] = {"Boss", ""};
	modes[GameMode::Clone] = {"VS Clone", ""};
	modes[GameMode::Deathmatch] = {"2 VS 2", "Deathmatch"};
	modes[GameMode::RandomDeathmatch] = {"Random 3v3", ""};
	modes[GameMode::Training] = {"Training", ""};
	modes[GameMode::Musou] = {"Musou", "Wave Survival"};

	for (size_t i = 0; i < GameMode::__Internal_Max_Length; i++)
	{
		modes[i].isLocked = false;
	}
}

bool GameModeLayer::pushMode(const GameModeData &data)
{
	return true;
}

void GameModeLayer::removeMode(const GameModeData &data)
{
}

void GameModeLayer::selectMode(GameMode mode)
{
	if (modes.at(mode).isLocked)
		return;

	// Second click on the currently selected mode: enter the mode!
	if (modes.at(mode).hasSelected)
	{
		enterMode(mode);
		return;
	}

	// First click: select and highlight this mode
	setSelect(mode);
	showSelection(mode);

	nswos::playUiSfx(nswos::UiSfx::ModeSelect);
}

void GameModeLayer::enterMode(GameMode mode)
{
	if (_leaving || modes.at(mode).isLocked)
		return;

	_leaving = true;
	setKeypadEnabled(false);
	nswos::playUiSfx(nswos::UiSfx::Confirm);

	for (size_t i = 0; i < modes.size(); i++)
		modes.at(i).isLocked = true;

	auto data = modes[(size_t)mode];
	CCLOG("Selected %s mode", data.title.c_str());

	s_GameMode = mode;
	bool enableCustomSelect = isCustomSelectMode(mode);

	// call lua global function StartMenu.enterSelectLayer
	auto pStack = get_luastack;
	auto state = pStack->getLuaState();
	lua_getglobal(state, UiFlowKeys::kEnterSelectLayer);
	pStack->pushInt(mode);
	pStack->pushBoolean(enableCustomSelect);
	pStack->executeFunction(2);

	auto handler = getGameModeHandler();
	handler->setOldCheats(Cheats);
	handler->init();
}

bool GameModeLayer::setSelect(GameMode mode)
{
	auto &data = modes.at(mode);
	if (!data.isLocked && data.hasSelected)
		return true;

	for (size_t i = 0; i < modes.size(); i++)
		modes.at(i).hasSelected = false;
	data.hasSelected = true;
	return false;
}
