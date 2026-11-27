#include "StartMenu.h"
#include "UI/NswosTheme.hpp"
#include "Constants/UiFlowKeys.hpp"

GameMode s_GameMode = GameMode::Classic;
std::array<std::unique_ptr<IGameModeHandler>, GameMode::__Internal_Max_Length> s_ModeHandlers = {
	std::make_unique<Mode1v1>(),
	std::make_unique<Mode3v3>(),
	std::make_unique<Mode4v4>(),
	std::make_unique<ModeHardCore>(),
	std::make_unique<ModeBoss>(),
	std::make_unique<ModeClone>(false),
	std::make_unique<ModeDeathmatch>(),
	std::make_unique<ModeRandomDeathmatch>(),
	std::make_unique<ModeTraining>(),
	std::make_unique<ModeMusou>(),
};
int Cheats = 0;
bool enableCustomSelect = false;

namespace
{
using nswos::u;

struct MenuEntry
{
	const char *image;
	const char *caption;
	const char *sound;
};

// Order and captions follow NSWOS MainMenu.lua.
const MenuEntry kEntries[] = {
	{"menu/menu01", "Enjoy free battles.", TRAINING_SOUND},
	{"menu/menu05", "Battle with friends nearby.", SELECT_SOUND}, // Online Battle (lua/online)
	{"menu/menu02", "Customize your settings.", SELECT_SOUND},
	{"menu/menu03", "Thanks for contributing.", CREDITS_SOUND},
	{"menu/menu04", "Exit this game.", EXIT_SOUND},
};

constexpr float kItemScale = 0.64f;
constexpr float kItemPulse = 0.655f;
constexpr float kItemPop = 0.32f;
constexpr float kArrowScale = 0.51f;
constexpr float kItemRotation = -4.0f;
constexpr int kOptionsZ = 100;

void playEffect(const char *file)
{
	SimpleAudioEngine::sharedEngine()->stopAllEffects();
	SimpleAudioEngine::sharedEngine()->playEffect(file);
}
} // namespace

bool StartMenu::init()
{
	RETURN_FALSE_IF(!Layer::init());

	// Frames still used by other front-end screens (credits text, result icons).
	addSprites("Menu.plist");
	addSprites("Result.plist");
	addSprites("NamePlate.plist");

	const float w = winSize.width;

	addChild(nswos::cover("menu/menu_bg"), 1);

	auto siluet1 = nswos::sprite("menu/siluet_1", 0.378f);
	siluet1->setAnchorPoint(Vec2(0, 0));
	siluet1->setOpacity(245);
	siluet1->setPosition(Vec2(w - u(538), 0));
	addChild(siluet1, 2);

	auto siluet2 = nswos::sprite("menu/siluet_2", 0.378f);
	siluet2->setAnchorPoint(Vec2(0, 0));
	siluet2->setOpacity(245);
	siluet2->setPosition(Vec2(w - u(538), -u(4)));
	addChild(siluet2, 1);
	auto bob = MoveBy::create(3, Vec2(0, u(18)));
	siluet2->runAction(RepeatForever::create(newSequence(bob, bob->reverse())));

	nswos::addFogs(this, 1, 2);

	auto title = nswos::sprite("menu/title_main", 0.375f);
	title->setAnchorPoint(Vec2(0, 0));
	title->setPosition(Vec2(u(2), u(248)));
	addChild(title, 3);

	auto flare = nswos::sprite("menu/red_flare", 0.60f);
	flare->setAnchorPoint(Vec2(0, 0));
	flare->setOpacity(0);
	flare->setPosition(Vec2(w - u(322), u(70)));
	flare->runAction(RepeatForever::create(newSequence(FadeIn::create(2.5f), FadeOut::create(2.5f))));
	addChild(flare, 4);

	auto itemsMenu = Menu::create();
	itemsMenu->setPosition(Vec2(0, 0));
	addChild(itemsMenu, 4);
	for (int i = 0; i < ItemCount; i++)
	{
		const auto &entry = kEntries[i];
		auto item = nswos::imageItem(entry.image, entry.image, kItemScale, this, menu_selector(StartMenu::onMenuItem));
		item->setTag(i);
		item->setRotation(kItemRotation);
		item->setPosition(Vec2(u(126), u(128)));
		item->setVisible(i == _current);
		auto pulse = newSequence(ScaleTo::create(1.0f, nswos::scale(entry.image, kItemPulse)),
								 ScaleTo::create(1.0f, nswos::scale(entry.image, kItemScale)));
		item->runAction(RepeatForever::create(pulse));
		itemsMenu->addChild(item);
		_items[i] = item;

		auto label = CCLabelBMFont::create(entry.caption, nswos::kFont);
		label->setScale(0.34f * nswos::K);
		label->setAnchorPoint(Vec2(1, 0.5f));
		label->setPosition(Vec2(w - u(14), u(10)));
		label->setVisible(i == _current);
		addChild(label, 4);
		_labels[i] = label;
	}

	auto makeArrow = [this](const char *key, const char *touchKey, float y, float bobY, SEL_MenuHandler selector) {
		auto arrow = nswos::imageItem(key, touchKey, kArrowScale, this, selector);
		arrow->setRotation(kItemRotation);
		auto menu = Menu::create(arrow, nullptr);
		menu->setPosition(Vec2(u(130), u(y)));
		auto move = MoveBy::create(1.8f, Vec2(0, u(bobY)));
		menu->runAction(RepeatForever::create(newSequence(move, move->reverse())));
		addChild(menu, 4);
	};
	makeArrow("menu/arrow_up", "menu/arrow_up_touch", 191, 12, menu_selector(StartMenu::onArrowUp));
	makeArrow("menu/arrow_down", "menu/arrow_down_touch", 62, -12, menu_selector(StartMenu::onArrowDown));

	return true;
}

void StartMenu::onEnter()
{
	Layer::onEnter();
	SimpleAudioEngine::sharedEngine()->stopBackgroundMusic(true);

	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM"))
		SimpleAudioEngine::sharedEngine()->playBackgroundMusic(MENU_MUSIC, true);
}

void StartMenu::onExit()
{
	Layer::onExit();
	// Keep audio engine alive across scene transitions (e.g. Credits),
	// otherwise newly started BGM can be cut off when StartMenu exits.
}

void StartMenu::showItem(int index)
{
	_items[_current]->setVisible(false);
	_labels[_current]->setVisible(false);
	_current = (index + ItemCount) % ItemCount;

	auto item = _items[_current];
	item->setVisible(true);
	_labels[_current]->setVisible(true);
	item->setScale(nswos::scale(kEntries[_current].image, kItemPop));
	item->runAction(ScaleTo::create(0.2f, nswos::scale(kEntries[_current].image, kItemScale)));
}

void StartMenu::onArrowUp(Ref *sender)
{
	(void)sender;
	nswos::playUiSfx(nswos::UiSfx::Hover);
	showItem(_current - 1);
}

void StartMenu::onArrowDown(Ref *sender)
{
	(void)sender;
	nswos::playUiSfx(nswos::UiSfx::Hover);
	showItem(_current + 1);
}

void StartMenu::onMenuItem(Ref *sender)
{
	if (_leaving || _optionsLayer)
		return;

	const int index = static_cast<Node *>(sender)->getTag();
	if (index != Options)
		playEffect(kEntries[index].sound);

	switch (index)
	{
	case FreeBattle:
		_leaving = true;
		onTrainingCallBack();
		break;
	case OnlineBattle:
		// Online Battle lives in its own ecosystem (lua/online + Classes/Online)
		_leaving = true;
		lua_call_func(UiFlowKeys::kEnterOnlineMenu);
		break;
	case Options:
		openOptions();
		break;
	case Credits:
		_leaving = true;
		onCreditsCallBack();
		break;
	case Exit:
		_leaving = true;
		runAction(newSequence(DelayTime::create(0.5f), CallFunc::create([this] { onExitCallBack(); })));
		break;
	default:
		break;
	}
}

/*----------------------
Options panel (NSWOS has none: built from its pause-menu art)
----------------------*/

void StartMenu::openOptions()
{
	if (_optionsLayer)
		return;

	nswos::playUiSfx(nswos::UiSfx::PopupOpen);
	const float cx = winSize.width / 2, cy = winSize.height / 2;
	_optionsLayer = LayerColor::create(nswos::kDim);
	addChild(_optionsLayer, kOptionsZ);

	auto panel = nswos::sprite("options/panel", 0.55f);
	panel->setPosition(Vec2(cx, cy));
	_optionsLayer->addChild(panel);

	auto title = CCLabelBMFont::create("OPTIONS", nswos::kFont);
	title->setColor(nswos::kColorWarmGold);
	title->setScale(0.42f * nswos::K);
	title->setPosition(Vec2(cx, cy + 32));
	_optionsLayer->addChild(title);

	_musicToggle = nswos::imageItem("options/music_on", "options/music_on", 0.60f, this, menu_selector(StartMenu::onToggleMusic));
	_musicToggle->setPosition(Vec2(cx, cy + 8));
	_voiceToggle = nswos::imageItem("options/voice_on", "options/voice_on", 0.60f, this, menu_selector(StartMenu::onToggleVoice));
	_voiceToggle->setPosition(Vec2(cx, cy - 14));
	refreshOptionToggles();

	auto closeBtn = nswos::makeButton("Return", nswos::ButtonVariant::Tertiary, 84.0f, 20.0f,
									  this, menu_selector(StartMenu::onOptionsOutside));
	closeBtn->setPosition(Vec2(cx, cy - 38));

	// Taps on the panel do nothing; taps outside it close the panel.
	// itemForTouch returns the first match in child order: toggles/closeBtn, then the panel, then outside.
	auto panelBlock = MenuItem::create();
	panelBlock->setContentSize(panel->boundingBox().size);
	panelBlock->setPosition(Vec2(cx, cy));
	auto outside = MenuItem::create(this, menu_selector(StartMenu::onOptionsOutside));
	outside->setContentSize(winSize);
	outside->setPosition(Vec2(cx, cy));

	auto menu = Menu::create(_musicToggle, _voiceToggle, closeBtn, panelBlock, outside, nullptr);
	menu->setPosition(Vec2(0, 0));
	_optionsLayer->addChild(menu);

	_optionsLayer->setOpacity(0);
	_optionsLayer->runAction(FadeTo::create(0.15f, nswos::kDim.a));
	panel->setScale(nswos::scale("options/panel", 0.40f));
	panel->runAction(ScaleTo::create(0.15f, nswos::scale("options/panel", 0.55f)));
}

void StartMenu::onOptionsOutside(Ref *sender)
{
	(void)sender;
	nswos::playUiSfx(nswos::UiSfx::PopupClose);
	closeOptions();
}

void StartMenu::closeOptions()
{
	if (!_optionsLayer)
		return;
	_optionsLayer->removeFromParent();
	_optionsLayer = nullptr;
	_musicToggle = nullptr;
	_voiceToggle = nullptr;
}

void StartMenu::refreshOptionToggles()
{
	auto ud = UserDefault::sharedUserDefault();
	auto setImage = [](MenuItemSprite *item, const string &key) {
		item->setNormalImage(Sprite::create(nswos::path(key).c_str()));
		auto pressed = Sprite::create(nswos::path(key).c_str());
		pressed->setColor(ccc3(190, 190, 190));
		item->setSelectedImage(pressed);
	};
	setImage(_musicToggle, ud->getBoolForKey("isBGM") ? "options/music_on" : "options/music_off");
	setImage(_voiceToggle, ud->getBoolForKey("isVoice") ? "options/voice_on" : "options/voice_off");
}

void StartMenu::onToggleMusic(Ref *sender)
{
	(void)sender;
	auto ud = UserDefault::sharedUserDefault();
	const bool on = !ud->getBoolForKey("isBGM");
	ud->setBoolForKey("isBGM", on);
	ud->flush();
	if (on)
		SimpleAudioEngine::sharedEngine()->playBackgroundMusic(MENU_MUSIC, true);
	else
		SimpleAudioEngine::sharedEngine()->stopBackgroundMusic();
	nswos::playUiSfx(nswos::UiSfx::Click);
	refreshOptionToggles();
}

void StartMenu::onToggleVoice(Ref *sender)
{
	(void)sender;
	auto ud = UserDefault::sharedUserDefault();
	ud->setBoolForKey("isVoice", !ud->getBoolForKey("isVoice"));
	ud->flush();
	nswos::playUiSfx(nswos::UiSfx::Click);
	refreshOptionToggles();
}

/*----------------------
Navigation
----------------------*/

void StartMenu::onTrainingCallBack()
{
	// Enter game mode scene
	auto modeScene = Scene::create();
	auto gameModeLayer = GameModeLayer::create();
	modeScene->addChild(gameModeLayer);

	Director::sharedDirector()->replaceScene(TransitionFade::create(1.0f, modeScene));
}

void StartMenu::onCreditsCallBack()
{
	SimpleAudioEngine::sharedEngine()->stopBackgroundMusic();
	Scene *creditsScene = Scene::create();
	CreditsLayer *creditsLayer = CreditsLayer::create();
	creditsScene->addChild(creditsLayer);
	Director::sharedDirector()->replaceScene(TransitionFade::create(1.0f, creditsScene));
}

void StartMenu::keyBackClicked()
{
#if CC_TARGET_PLATFORM != CC_PLATFORM_ANDROID
	Director::sharedDirector()->end();
	exit(0);
#endif
}

void StartMenu::setCheats(int cheats)
{
	Cheats = cheats;
}

void StartMenu::onExitCallBack()
{
	// "Exit this game." works on every platform (the old Android path did nothing).
	Director::sharedDirector()->end();
	exit(0);
}
