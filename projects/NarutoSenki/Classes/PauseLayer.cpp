#include "PauseLayer.h"
#include "GameLayer.h"
#include "HudLayer.h"
#include "GameMode/Impl/Training.hpp"
#include "GameMode/GameModeImpl.h"

// Custom HUD editor items: index order matches the targets[] list in onCustomHud()
static constexpr int kHudItemCount = 11;
static const char *const kHudItemKeys[kHudItemCount] = {
	"joy", "natk", "sk1", "sk2", "sk3", "sk4", "sk5", "it1", "it2", "it3", "it4"};
static const char *const kHudItemNames[kHudItemCount] = {
	"Joystick", "Attack", "Skill 1", "Skill 2", "Skill 3", "Skill 4", "Skill 5",
	"Item 1", "Item 2", "Item 3", "Item 4"};
static constexpr float kHudMinScale = 0.5f;
static constexpr float kHudMaxScale = 2.0f;
static constexpr float kHudScaleStep = 0.1f;

bool PauseLayer::init(RenderTexture *snapshoot)
{
	if (!Layer::init())
		return false;

	SimpleAudioEngine::sharedEngine()->stopAllEffects();
	SimpleAudioEngine::sharedEngine()->pauseAllEffects();
	SimpleAudioEngine::sharedEngine()->pauseBackgroundMusic();

	Texture2D *bgTexture = snapshoot->getSprite()->getTexture();
	Sprite *bg = Sprite::createWithTexture(bgTexture);
	bg->setAnchorPoint(Vec2(0, 0));
	bg->setFlipY(true);
	addChild(bg, 0);

	blend = LayerColor::create(ccc4(0, 0, 0, 150), winSize.width, winSize.height);
	addChild(blend, 1);

	// produce the menu_bar
	menu_bar_b = Sprite::create("menu_bar2.png");
	menu_bar_b->setAnchorPoint(Vec2(0, 0));
	FULL_SCREEN_SPRITE(menu_bar_b);
	addChild(menu_bar_b, 2);

	menu_bar_t = Sprite::create("menu_bar3.png");
	menu_bar_t->setAnchorPoint(Vec2(0, 0));
	menu_bar_t->setPosition(Vec2(0, winSize.height - menu_bar_t->getContentSize().height));
	FULL_SCREEN_SPRITE(menu_bar_t);
	addChild(menu_bar_t, 2);

	pauseTitle = CCLabelBMFont::create("PAUSE", Fonts::Default);
	pauseTitle->setAnchorPoint(Vec2(0.0f, 0.5f));
	pauseTitle->setScale(0.46f);
	pauseTitle->setPosition(Vec2(8, winSize.height - 12.0f));
	addChild(pauseTitle, 5);

	float cx = winSize.width * 0.5f;
	float cy = winSize.height;

	MenuItem *resume_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("resume.png"), nullptr, nullptr, this, menu_selector(PauseLayer::onResume));
	resume_btn->setPosition(Vec2(cx, cy * 0.72f));

	MenuItem *btm_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("btm.png"), nullptr, nullptr, this, menu_selector(PauseLayer::onBackToMenu));
	btm_btn->setPosition(Vec2(cx, cy * 0.57f));

	// Options/*.png are bold all-caps art drawn bigger than resume.png/btm.png: scale them to the
	// cap height of "Back to Menu" (~16px).
	auto optSpr = Sprite::create("Options/options_btn.png");
	MenuItem *opt_btn = MenuItemSprite::create(optSpr, nullptr, nullptr, this, menu_selector(PauseLayer::onOptions));
	opt_btn->setScale(0.75f);
	opt_btn->setPosition(Vec2(cx, cy * 0.44f));

	auto customHudSpr = Sprite::create("Options/custom_hud_btn.png");
	MenuItem *customHud_btn = MenuItemSprite::create(customHudSpr, nullptr, nullptr, this, menu_selector(PauseLayer::onCustomHud));
	customHud_btn->setScale(0.62f);
	customHud_btn->setPosition(Vec2(cx, cy * 0.32f));

	if (s_GameMode == GameMode::Training)
	{
		auto training = dynamic_cast<ModeTraining *>(getGameModeHandler());
		bool isAI = training ? training->dummyAIEnabled : false;
		ai_label = CCLabelBMFont::create(isAI ? "COM AI: ON" : "COM AI: OFF", Fonts::Default);
		ai_label->setColor(isAI ? ccc3(255, 120, 120) : ccc3(180, 180, 180));
		auto ai_btn = CCMenuItemLabel::create(ai_label, this, menu_selector(PauseLayer::onToggleAI));
		ai_btn->setScale(0.50f);
		ai_btn->setPosition(Vec2(cx, cy * 0.20f));

		pauseMenu = Menu::create(resume_btn, btm_btn, opt_btn, customHud_btn, ai_btn, nullptr);
	}
	else
	{
		pauseMenu = Menu::create(resume_btn, btm_btn, opt_btn, customHud_btn, nullptr);
	}
	pauseMenu->setPosition(Vec2(0, 0));
	addChild(pauseMenu, 4);

	return true;
}

void PauseLayer::onBGM(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM") == true)
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isBGM", false);
		bgm_btn->selected();
	}
	else
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isBGM", true);
		bgm_btn->unselected();
	}
}

void PauseLayer::onVoice(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice") == true)
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isVoice", false);
		voice_btn->selected();
	}
	else
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isVoice", true);
		voice_btn->unselected();
	}
}

void PauseLayer::onPreload(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isPreload") == true)
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isPreload", false);
		pre_btn->selected();
	}
	else
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isPreload", true);
		pre_btn->unselected();
	}
}

void PauseLayer::onResume(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM"))
	{
		SimpleAudioEngine::sharedEngine()->resumeBackgroundMusic();
	}
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		SimpleAudioEngine::sharedEngine()->resumeAllEffects();
	}

	Director::sharedDirector()->popScene();
	getGameLayer()->_isPause = false;
}

void PauseLayer::onBackToMenu(Ref *sender)
{
	if (pauseMenu) pauseMenu->setVisible(false);
	if (surrender_text) surrender_text->setVisible(false);
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
	exitLayer = Layer::create();

	Sprite *exit_bg = Sprite::createWithSpriteFrameName("confirm_bg.png");
	exit_bg->setPosition(Vec2(winSize.width / 2, winSize.height / 2));

	Sprite *comfirm_title = Sprite::createWithSpriteFrameName("confirm_title.png");
	comfirm_title->setPosition(Vec2(winSize.width / 2, winSize.height / 2 + 38));

	Sprite *surrender_prompt = Sprite::createWithSpriteFrameName("surrender_text.png");
	surrender_prompt->setPosition(Vec2(winSize.width / 2, winSize.height / 2 + 8));

	MenuItem *yes_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("yes_btn1.png"), Sprite::createWithSpriteFrameName("yes_btn2.png"), this, menu_selector(PauseLayer::onLeft));
	MenuItem *no_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("no_btn1.png"), Sprite::createWithSpriteFrameName("no_btn2.png"), this, menu_selector(PauseLayer::onCancel));

	Menu *confirm_menu = Menu::create(yes_btn, no_btn, nullptr);
	confirm_menu->alignItemsHorizontallyWithPadding(24);
	confirm_menu->setPosition(Vec2(winSize.width / 2, winSize.height / 2 - 30));

	exitLayer->addChild(exit_bg, 1);
	exitLayer->addChild(confirm_menu, 2);
	exitLayer->addChild(comfirm_title, 2);
	exitLayer->addChild(surrender_prompt, 2);
	addChild(exitLayer, 500);
}

void PauseLayer::onLeft(Ref *sender)
{
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
	getGameLayer()->_isSurrender = true;
	Director::sharedDirector()->popScene();

	getGameLayer()->_isPause = false;
}

void PauseLayer::onCancel(Ref *sender)
{
	if (pauseMenu) pauseMenu->setVisible(true);
	if (surrender_text) surrender_text->setVisible(true);
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/cancel.ogg");
	if (exitLayer)
	{
		exitLayer->removeFromParent();
		exitLayer = nullptr;
	}
}

void PauseLayer::onOptions(Ref *sender)
{
	if (optionsLayer)
		return;

	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
	if (pauseMenu) pauseMenu->setVisible(false);
	if (surrender_text) surrender_text->setVisible(false);

	optionsLayer = LayerColor::create(ccc4(0, 0, 0, 175), winSize.width, winSize.height);
	addChild(optionsLayer, 550);

	auto optTitle = Sprite::create("Options/options_title.png");
	if (optTitle)
	{
		optTitle->setScale(0.55f);
		optTitle->setPosition(Vec2(winSize.width * 0.5f, winSize.height - 58));
		optionsLayer->addChild(optTitle, 2);
	}

	bgm_btn = MenuItemSprite::create(Sprite::create("Options/bgm_on.png"), Sprite::create("Options/bgm_off.png"), nullptr, this, menu_selector(PauseLayer::onBGM));
	voice_btn = MenuItemSprite::create(Sprite::create("Options/voice_on.png"), Sprite::create("Options/voice_off.png"), nullptr, this, menu_selector(PauseLayer::onVoice));
	pre_btn = MenuItemSprite::create(Sprite::create("Options/preload_on.png"), Sprite::create("Options/preload_off.png"), nullptr, this, menu_selector(PauseLayer::onPreload));

	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM") == false)
		bgm_btn->selected();
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice") == false)
		voice_btn->selected();
	if (UserDefault::sharedUserDefault()->getBoolForKey("isPreload") == false)
		pre_btn->selected();

	soundMenu = Menu::create(bgm_btn, voice_btn, nullptr);
	soundMenu->alignItemsHorizontallyWithPadding(28);
	soundMenu->setPosition(Vec2(winSize.width * 0.5f, winSize.height * 0.56f));
	optionsLayer->addChild(soundMenu, 5);

	auto backLbl = CCLabelBMFont::create("RETURN", Fonts::Default);
	backLbl->setColor(ccc3(255, 210, 90));
	auto closeBtn = CCMenuItemLabel::create(backLbl, this, menu_selector(PauseLayer::onOptionsClose));
	closeBtn->setScale(0.52f);
	closeBtn->setPosition(Vec2(winSize.width * 0.5f, 44));

	if (s_GameMode == GameMode::Training)
	{
		auto training = dynamic_cast<ModeTraining *>(getGameModeHandler());
		bool isAI = training ? training->dummyAIEnabled : false;
		ai_opt_label = CCLabelBMFont::create(isAI ? "COM AI: ON" : "COM AI: OFF", Fonts::Default);
		ai_opt_label->setColor(isAI ? ccc3(255, 120, 120) : ccc3(180, 180, 180));
		auto ai_opt_btn = CCMenuItemLabel::create(ai_opt_label, this, menu_selector(PauseLayer::onToggleAI));
		ai_opt_btn->setScale(0.52f);
		ai_opt_btn->setPosition(Vec2(winSize.width * 0.5f, winSize.height * 0.26f));

		preMenu = Menu::create(pre_btn, ai_opt_btn, closeBtn, nullptr);
	}
	else
	{
		preMenu = Menu::create(pre_btn, closeBtn, nullptr);
	}
	pre_btn->setPosition(Vec2(winSize.width * 0.5f, winSize.height * 0.38f));
	preMenu->setPosition(Vec2(0, 0));
	optionsLayer->addChild(preMenu, 5);
}

void PauseLayer::onToggleAI(Ref *sender)
{
	auto training = dynamic_cast<ModeTraining *>(getGameModeHandler());
	if (!training)
		return;

	training->dummyAIEnabled = !training->dummyAIEnabled;
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");

	const char *text = training->dummyAIEnabled ? "COM AI: ON" : "COM AI: OFF";
	ccColor3B col = training->dummyAIEnabled ? ccc3(255, 120, 120) : ccc3(180, 180, 180);

	if (ai_label)
	{
		ai_label->setString(text);
		ai_label->setColor(col);
	}
	if (ai_opt_label)
	{
		ai_opt_label->setString(text);
		ai_opt_label->setColor(col);
	}

	if (getGameLayer())
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (hero && hero->isCom())
			{
				if (training->dummyAIEnabled)
				{
					hero->doAI();
				}
				else
				{
					hero->unschedule(schedule_selector(CharacterBase::setAI));
					hero->idle();
				}
			}
		}
	}
}

void PauseLayer::onOptionsClose(Ref *sender)
{
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/cancel.ogg");
	if (optionsLayer)
	{
		optionsLayer->removeFromParent();
		optionsLayer = nullptr;
	}
	bgm_btn = nullptr;
	voice_btn = nullptr;
	pre_btn = nullptr;
	ai_opt_label = nullptr;
	soundMenu = nullptr;
	preMenu = nullptr;
	if (pauseMenu) pauseMenu->setVisible(true);
	if (surrender_text) surrender_text->setVisible(true);
}

void PauseLayer::onCustomHud(Ref *sender)
{
	if (hudEditorLayer)
		return;

	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
	if (blend) blend->setVisible(false);
	if (menu_bar_b) menu_bar_b->setVisible(false);
	if (menu_bar_t) menu_bar_t->setVisible(false);
	if (pauseTitle) pauseTitle->setVisible(false);
	if (pauseMenu) pauseMenu->setVisible(false);
	if (surrender_text) surrender_text->setVisible(false);

	hudEditorLayer = Layer::create();
	addChild(hudEditorLayer, 600);

	// 1. Dense alignment grid across the live battlefield: minor lines every 8pt,
	//    brighter major lines every 32pt and on the screen centre lines
	auto grid = CCDrawNode::create();
	ccColor4F minorCol = ccc4f(1.0f, 1.0f, 1.0f, 0.14f);
	ccColor4F majorCol = ccc4f(1.0f, 1.0f, 1.0f, 0.32f);
	ccColor4F centerCol = ccc4f(1.0f, 1.0f, 1.0f, 0.55f);
	const float step = 8.0f;
	int n = 0;
	for (float gx = 0.0f; gx <= winSize.width; gx += step, ++n)
		grid->drawSegment(Vec2(gx, 0.0f), Vec2(gx, winSize.height), n % 4 == 0 ? 0.5f : 0.25f, n % 4 == 0 ? majorCol : minorCol);
	n = 0;
	for (float gy = 0.0f; gy <= winSize.height; gy += step, ++n)
		grid->drawSegment(Vec2(0.0f, gy), Vec2(winSize.width, gy), n % 4 == 0 ? 0.5f : 0.25f, n % 4 == 0 ? majorCol : minorCol);
	grid->drawSegment(Vec2(winSize.width / 2, 0.0f), Vec2(winSize.width / 2, winSize.height), 0.6f, centerCol);
	grid->drawSegment(Vec2(0.0f, winSize.height / 2), Vec2(winSize.width, winSize.height / 2), 0.6f, centerCol);
	hudEditorLayer->addChild(grid, 1);

	auto hud = getGameLayer()->getHudLayer();

	// 2. Non-draggable reference HUD chrome (status bar & minimap) for context parity
	auto refStatusBg = Sprite::createWithSpriteFrameName("status_bar_bg.png");
	if (refStatusBg)
	{
		refStatusBg->setAnchorPoint(Vec2(0, 0));
		refStatusBg->setPosition(Vec2(0, winSize.height - refStatusBg->getContentSize().height));
		hudEditorLayer->addChild(refStatusBg, 3);
	}
	if (hud && hud->gearMenuSprite && hud->gearMenuSprite->getNormalImage())
	{
		auto imgNode = dynamic_cast<Sprite *>(hud->gearMenuSprite->getNormalImage());
		if (imgNode && imgNode->displayFrame())
		{
			auto refAvatar = Sprite::createWithSpriteFrame(imgNode->displayFrame());
			refAvatar->setAnchorPoint(Vec2(0, 0));
			refAvatar->setPosition(Vec2(0, winSize.height - refAvatar->getContentSize().height));
			hudEditorLayer->addChild(refAvatar, 4);
		}
	}
	auto refMinimap = Sprite::createWithSpriteFrameName("minimap_bg.png");
	if (refMinimap)
	{
		refMinimap->setAnchorPoint(Vec2(1, 1));
		refMinimap->setPosition(Vec2(winSize.width, winSize.height));
		hudEditorLayer->addChild(refMinimap, 3);
	}

	auto ud = UserDefault::sharedUserDefault();
	editScale = ud->getFloatForKey("hud_scale", 1.0f);
	if (editScale < kHudMinScale || editScale > kHudMaxScale)
		editScale = 1.0f;

	// 3. Toolbar: [ Simpan UI | Reset UI | Skala + | Skala - | Tutup ] + status line
	float barH = 24.0f;
	float barY = winSize.height - 30.0f - barH;
	auto barBg = LayerColor::create(ccc4(0, 0, 0, 120), winSize.width, barH + 20.0f);
	barBg->setPosition(Vec2(0, barY - 20.0f));
	hudEditorLayer->addChild(barBg, 25);

	auto makeTopBtn = [this](const char *txt, SEL_MenuHandler sel) {
		auto l = CCLabelBMFont::create(txt, Fonts::Default);
		auto it = CCMenuItemLabel::create(l, this, sel);
		it->setScale(0.42f);
		return it;
	};
	MenuItem *btns[5] = {
		makeTopBtn("Simpan UI", menu_selector(PauseLayer::onHudSave)),
		makeTopBtn("Reset UI", menu_selector(PauseLayer::onHudReset)),
		makeTopBtn("Skala +", menu_selector(PauseLayer::onHudScaleUp)),
		makeTopBtn("Skala -", menu_selector(PauseLayer::onHudScaleDown)),
		makeTopBtn("Tutup", menu_selector(PauseLayer::onHudCancel)),
	};
	auto menu = Menu::create();
	for (int i = 0; i < 5; ++i)
	{
		btns[i]->setPosition(Vec2(winSize.width * (i + 0.5f) / 5.0f, barY + barH * 0.5f));
		menu->addChild(btns[i]);
	}
	menu->setPosition(Vec2(0, 0));
	hudEditorLayer->addChild(menu, 30);

	hudStatusLabel = CCLabelBMFont::create("Dipilih: -", Fonts::Default);
	hudStatusLabel->setScale(0.36f);
	hudStatusLabel->setPosition(Vec2(winSize.width / 2, barY - 9.0f));
	hudEditorLayer->addChild(hudStatusLabel, 30);

	// 4. Actual HUD control sprites positioned cleanly for live dragging
	Node *targets[kHudItemCount] = {
		hud ? (Node *)hud->_joyStick : nullptr,
		hud ? (Node *)hud->nAttackButton : nullptr,
		hud ? (Node *)hud->skill1Button : nullptr,
		hud ? (Node *)hud->skill2Button : nullptr,
		hud ? (Node *)hud->skill3Button : nullptr,
		hud ? (Node *)hud->skill4Button : nullptr,
		hud ? (Node *)hud->skill5Button : nullptr,
		hud ? (Node *)hud->item1Button : nullptr,
		hud ? (Node *)hud->getItem2Button() : nullptr,
		hud ? (Node *)hud->getItem3Button() : nullptr,
		hud ? (Node *)hud->getItem4Button() : nullptr
	};

	const char *fallbackFrames[kHudItemCount] = {
		"JoyStickBg.png", "n_attack.png",
		"Naruto_skill1.png", "Naruto_skill2.png", "Naruto_skill3.png", "Naruto_skill4.png", "Naruto_skill5.png",
		"item1.png", "item2.png", "item3.png", "item4.png"
	};

	hudHandles.clear();
	hudHandlePos.clear();
	hudHandleScale.clear();
	hudSelectedIdx = -1;
	for (int i = 0; i < kHudItemCount; ++i)
	{
		Sprite *handleSpr = nullptr;
		if (i == 0)
		{
			handleSpr = Sprite::createWithSpriteFrameName("JoyStickBg.png");
			auto knob = Sprite::createWithSpriteFrameName("JoyStick.png");
			if (handleSpr && knob)
			{
				knob->setAnchorPoint(Vec2(0, 0));
				knob->setPosition(Vec2(handleSpr->getContentSize().width / 2 - knob->getContentSize().width / 2,
									   handleSpr->getContentSize().height / 2 - knob->getContentSize().height / 2));
				handleSpr->addChild(knob, 1);
			}
		}
		else if (targets[i])
		{
			auto ab = dynamic_cast<Sprite *>(targets[i]);
			if (ab && ab->displayFrame())
				handleSpr = Sprite::createWithSpriteFrame(ab->displayFrame());
		}
		if (!handleSpr)
			handleSpr = Sprite::createWithSpriteFrameName(fallbackFrames[i]);
		if (!handleSpr)
			handleSpr = Sprite::create();

		float sc = targets[i] ? targets[i]->getScale() : editScale;
		if (sc < kHudMinScale || sc > kHudMaxScale)
			sc = 1.0f;

		handleSpr->setAnchorPoint(Vec2(0, 0));
		handleSpr->setScale(sc);

		Vec2 pos = targets[i] ? targets[i]->getPosition() : Vec2(winSize.width * 0.5f, winSize.height * 0.5f);
		handleSpr->setPosition(pos);
		hudEditorLayer->addChild(handleSpr, 12);

		hudHandles.push_back(handleSpr);
		hudHandlePos.push_back(pos);
		hudHandleScale.push_back(sc);
	}

	hudSelBox = CCDrawNode::create();
	hudEditorLayer->addChild(hudSelBox, 13);
	refreshHudSelection();

	Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -100, true);
}

void PauseLayer::refreshHudSelection()
{
	if (hudSelBox)
		hudSelBox->clear();
	if (!hudStatusLabel)
		return;
	if (hudSelectedIdx < 0 || hudSelectedIdx >= (int)hudHandles.size())
	{
		hudStatusLabel->setString("Dipilih: - | Sentuh tombol untuk memilih");
		return;
	}
	auto h = hudHandles[hudSelectedIdx];
	CCRect r = h->boundingBox();
	if (hudSelBox)
	{
		Vec2 v[4] = {r.origin, Vec2(r.getMaxX(), r.getMinY()), Vec2(r.getMaxX(), r.getMaxY()), Vec2(r.getMinX(), r.getMaxY())};
		hudSelBox->drawPolygon(v, 4, ccc4f(1.0f, 0.85f, 0.2f, 0.12f), 1.0f, ccc4f(1.0f, 0.85f, 0.2f, 0.95f));
	}
	auto txt = format("Dipilih: {} | Skala {:.2f} | Pos X {} Y {}", kHudItemNames[hudSelectedIdx],
					  hudHandleScale[hudSelectedIdx], (int)hudHandlePos[hudSelectedIdx].x, (int)hudHandlePos[hudSelectedIdx].y);
	hudStatusLabel->setString(txt.c_str());
}

void PauseLayer::clampHudHandle(int idx)
{
	if (idx < 0 || idx >= (int)hudHandles.size())
		return;
	Node *h = hudHandles[idx];
	CCSize sz = h->getContentSize() * h->getScale();
	Vec2 pt = hudHandlePos[idx];
	pt.x = MAX(0.0f, MIN(winSize.width - sz.width, pt.x));
	pt.y = MAX(0.0f, MIN(winSize.height - sz.height, pt.y));
	hudHandlePos[idx] = pt;
	h->setPosition(pt);
}

void PauseLayer::changeHudScale(float delta)
{
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
	// no selection: scale every button together
	int from = hudSelectedIdx >= 0 ? hudSelectedIdx : 0;
	int to = hudSelectedIdx >= 0 ? hudSelectedIdx : (int)hudHandles.size() - 1;
	for (int i = from; i <= to && i < (int)hudHandles.size(); ++i)
	{
		Node *h = hudHandles[i];
		// keep the button centre still while it grows / shrinks
		Vec2 centre = hudHandlePos[i] + Vec2(h->getContentSize().width, h->getContentSize().height) * (hudHandleScale[i] / 2);
		float sc = roundf((hudHandleScale[i] + delta) * 100.0f) / 100.0f;
		sc = MAX(kHudMinScale, MIN(kHudMaxScale, sc));
		hudHandleScale[i] = sc;
		h->setScale(sc);
		hudHandlePos[i] = centre - Vec2(h->getContentSize().width, h->getContentSize().height) * (sc / 2);
		clampHudHandle(i);
	}
	refreshHudSelection();
}

void PauseLayer::onHudScaleUp(Ref *sender) { changeHudScale(kHudScaleStep); }
void PauseLayer::onHudScaleDown(Ref *sender) { changeHudScale(-kHudScaleStep); }

void PauseLayer::onHudReset(Ref *sender)
{
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
	float w = winSize.width;
	float h = winSize.height;
	float mScaleX = w / 480.0f;
	float mScaleY = h / 320.0f;
	float joyPosY = mScaleY * 16.0f;

	float natkH = hudHandles.size() > 1 ? hudHandles[1]->getContentSize().height : 52.0f;
	float skW = hudHandles.size() > 2 ? hudHandles[2]->getContentSize().width : 40.0f;
	float sk3H = hudHandles.size() > 4 ? hudHandles[4]->getContentSize().height : 40.0f;

	Vec2 sk1Pos(w - skW - 64.0f, 2.0f);
	Vec2 sk2Pos(w - 95.0f, 50.0f);
	Vec2 sk3Pos(w - 44.0f, 8.0f + natkH + 8.0f);
	Vec2 sk4Pos(sk1Pos.x - skW - 8.0f, 2.0f);
	Vec2 sk5Pos(sk4Pos.x - skW - 8.0f, 2.0f);

	Vec2 pts[kHudItemCount] = {
		Vec2(mScaleX * 28.0f, joyPosY),
		Vec2(w - 60.0f, 8.0f),
		sk1Pos,
		sk2Pos,
		sk3Pos,
		sk4Pos,
		sk5Pos,
		Vec2(8.0f, sk3Pos.y + sk3H),
		Vec2(w - 44.0f, sk3Pos.y + sk3H + 8.0f),
		Vec2(sk5Pos.x - skW - 8.0f, 2.0f),
		Vec2(sk2Pos.x - skW - 8.0f, sk2Pos.y)
	};

	editScale = 1.0f;
	for (int i = 0; i < kHudItemCount && i < (int)hudHandles.size(); ++i)
	{
		hudHandlePos[i] = pts[i];
		hudHandleScale[i] = 1.0f;
		hudHandles[i]->setScale(1.0f);
		hudHandles[i]->setPosition(pts[i]);
	}
	refreshHudSelection();
}

void PauseLayer::onHudSave(Ref *sender)
{
	auto ud = UserDefault::sharedUserDefault();
	ud->setBoolForKey("hud_custom_enabled", true);
	ud->setFloatForKey("hud_scale", 1.0f); // legacy global scale; per-button keys win
	for (int i = 0; i < kHudItemCount && i < (int)hudHandlePos.size(); ++i)
	{
		ud->setFloatForKey(format("hud_{}_x", kHudItemKeys[i]).c_str(), hudHandlePos[i].x);
		ud->setFloatForKey(format("hud_{}_y", kHudItemKeys[i]).c_str(), hudHandlePos[i].y);
		ud->setFloatForKey(format("hud_{}_s", kHudItemKeys[i]).c_str(), hudHandleScale[i]);
	}
	ud->flush();

	if (getGameLayer() && getGameLayer()->getHudLayer())
	{
		getGameLayer()->getHudLayer()->applyCustomHudLayout();
	}
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
	onHudCancel(nullptr);
}

void PauseLayer::onHudCancel(Ref *sender)
{
	Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
	if (hudEditorLayer)
	{
		hudEditorLayer->removeFromParent();
		hudEditorLayer = nullptr;
	}
	hudHandles.clear();
	hudHandlePos.clear();
	hudHandleScale.clear();
	hudStatusLabel = nullptr;
	hudSelBox = nullptr;
	selectedHandleIdx = -1;
	hudSelectedIdx = -1;
	if (blend) blend->setVisible(true);
	if (menu_bar_b) menu_bar_b->setVisible(true);
	if (menu_bar_t) menu_bar_t->setVisible(true);
	if (pauseTitle) pauseTitle->setVisible(true);
	if (pauseMenu) pauseMenu->setVisible(true);
	if (surrender_text) surrender_text->setVisible(true);
}

bool PauseLayer::ccTouchBegan(Touch *touch, Event *event)
{
	if (!hudEditorLayer)
		return false;
	Vec2 pt = touch->getLocation();
	selectedHandleIdx = -1;
	for (int i = (int)hudHandles.size() - 1; i >= 0; --i)
	{
		CCRect r = hudHandles[i]->boundingBox();
		CCRect padded(r.origin.x - 4, r.origin.y - 4, r.size.width + 8, r.size.height + 8);
		if (padded.containsPoint(pt))
		{
			selectedHandleIdx = i;
			hudSelectedIdx = i;
			dragOffset = hudHandles[i]->getPosition() - pt;
			refreshHudSelection();
			return true;
		}
	}
	// tap on empty grid clears the selection (Skala +/- then scales every button)
	hudSelectedIdx = -1;
	refreshHudSelection();
	return true;
}

void PauseLayer::ccTouchMoved(Touch *touch, Event *event)
{
	if (selectedHandleIdx >= 0 && selectedHandleIdx < (int)hudHandles.size())
	{
		hudHandlePos[selectedHandleIdx] = touch->getLocation() + dragOffset;
		clampHudHandle(selectedHandleIdx);
		refreshHudSelection();
	}
}

void PauseLayer::ccTouchEnded(Touch *touch, Event *event)
{
	selectedHandleIdx = -1;
}

PauseLayer *PauseLayer::create(RenderTexture *snapshoot)
{
	PauseLayer *pl = new PauseLayer();
	if (pl && pl->init(snapshoot))
	{
		pl->autorelease();
		return pl;
	}
	else
	{
		delete pl;
		return nullptr;
	}
}
