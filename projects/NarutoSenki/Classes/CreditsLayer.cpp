#include "CreditsLayer.h"
#include "StartMenu.h"
#include "Constants/UiFlowKeys.hpp"
#include "UI/NswosTheme.hpp"

bool CreditsLayer::init()
{
	RETURN_FALSE_IF(!Layer::init());

	// Credits (layout from the reference lua/ui/CreditsMenu.lua): menu background, fog,
	// gold leaf back button. The reference bakes its own credits into credits_bg, so the BlackSoul
	// credit text (Menu.plist) is kept on top of the plain menu background.
	addChild(nswos::cover("menu/menu_bg"), -5);
	nswos::addFogs(this, -4, -3);

	auto credit01 = Sprite::createWithSpriteFrameName("credits01.png");
	credit01->setPosition(Vec2(winSize.width / 2 - 20, winSize.height / 2 + 80));
	addChild(credit01);

	auto credit02 = Sprite::createWithSpriteFrameName("credits02.png");
	credit02->setPosition(Vec2(winSize.width / 2 + 15, winSize.height / 2 - 60));
	addChild(credit02);

	addChild(nswos::backButton(this, menu_selector(CreditsLayer::onReturnBtn)), 15);

	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM"))
		SimpleAudioEngine::sharedEngine()->playBackgroundMusic(CREDITS_MUSIC, true);

	return true;
}

void CreditsLayer::onEnterTransitionDidFinish()
{
	Layer::onEnterTransitionDidFinish();
	setKeypadEnabled(true);
}

void CreditsLayer::keyBackClicked()
{
	setKeypadEnabled(false);

	lua_call_func(UiFlowKeys::kCreditsBackToStartMenu);
}

void CreditsLayer::onReturnBtn(Ref *sender)
{
	(void)sender;
	keyBackClicked();
}
