#include "PauseLayer.h"
#include "UI/NswosTheme.hpp"
#include "UI/NswosOptions.hpp"
#include "GameLayer.h"
#include "HudLayer.h"
#include "ActionButton.h"
#include "GameMode/Impl/Training.hpp"
#include "GameMode/GameModeImpl.h"
#include <vector>

namespace
{
class OnlinePauseBlocker : public Layer
{
public:
	CREATE_FUNC(OnlinePauseBlocker);
	void onEnter() override
	{
		Layer::onEnter();
		Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -60, true);
	}
	void onExit() override
	{
		Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
		Layer::onExit();
	}
	bool ccTouchBegan(Touch *, Event *) override { return isVisible(); }
};
} // namespace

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
	nswos::overrideFrames(); // UI art for this screen's BlackSoul frames
	if (!Layer::init())
		return false;

	const bool isOnline = getGameLayer() && getGameLayer()->isOnlineGame();
	if (!isOnline)
	{
		SimpleAudioEngine::sharedEngine()->stopAllEffects();
		SimpleAudioEngine::sharedEngine()->pauseAllEffects();
		SimpleAudioEngine::sharedEngine()->pauseBackgroundMusic();
	}
	nswos::playUiSfx(nswos::UiSfx::PopupOpen);

	if (snapshoot && snapshoot->getSprite())
	{
		Texture2D *bgTexture = snapshoot->getSprite()->getTexture();
		Sprite *bg = Sprite::createWithTexture(bgTexture);
		bg->setAnchorPoint(Vec2(0, 0));
		bg->setFlipY(true);
		addChild(bg, 0);
	}

	blend = LayerColor::create(ccc4(0, 0, 0, isOnline ? 145 : 150), winSize.width, winSize.height);
	addChild(blend, 1);

	if (isOnline)
	{
		// Intercept HUD / camera touches under the menu (-60 sits above JoyStick/ActionButton at -50
		// and below PauseLayer CCMenu items at -128).
		if (auto *blocker = OnlinePauseBlocker::create())
			addChild(blocker, 0);
	}

	float cx = winSize.width * 0.5f;
	float cy = winSize.height * 0.5f;

	// Pause dialog: glossy dark notif_bg panel with centered serif menu rows
	const bool hasSelectRow = !isOnline;
	// Training COM AI ON/OFF lives on the HUD (same spot as AUTO ON/OFF in versus modes)
	const bool hasAiRow = false;

	constexpr const char *kPauseFont = nswos::kFont;
	const float itemScale = nswos::textScale(kPauseFont, nswos::type::Heading);
	auto makePauseItem = [&](const char *title, SEL_MenuHandler sel) -> CCMenuItemLabel * {
		auto lbl = CCLabelBMFont::create(title, kPauseFont);
		lbl->setColor(ccc3(245, 245, 245));
		auto item = CCMenuItemLabel::create(lbl, this, sel);
		item->setScale(itemScale);
		return item;
	};

	std::vector<MenuItem *> verticalItems;
	verticalItems.push_back(makePauseItem("Resume", menu_selector(PauseLayer::onResume)));
	if (hasSelectRow)
		verticalItems.push_back(makePauseItem("Return to Character Selection", menu_selector(PauseLayer::onBackToSelect)));
	verticalItems.push_back(makePauseItem("Return to Main Menu", menu_selector(PauseLayer::onBackToMenu)));
	verticalItems.push_back(makePauseItem("Options", menu_selector(PauseLayer::onOptions)));
	verticalItems.push_back(makePauseItem("Custom HUD", menu_selector(PauseLayer::onCustomHud)));

	musicLabel = CCLabelBMFont::create("Music : ON", kPauseFont);
	auto musicBtn = CCMenuItemLabel::create(musicLabel, this, menu_selector(PauseLayer::onToggleMusic));
	musicBtn->setScale(itemScale);

	voiceLabel = CCLabelBMFont::create("Voice : ON", kPauseFont);
	auto voiceBtn = CCMenuItemLabel::create(voiceLabel, this, menu_selector(PauseLayer::onToggleVoice));
	voiceBtn->setScale(itemScale);
	refreshAudioLabels();

	MenuItem *aiBtn = nullptr;
	if (hasAiRow)
	{
		auto training = dynamic_cast<ModeTraining *>(getGameModeHandler());
		bool isAI = training ? training->dummyAIEnabled : false;
		ai_label = CCLabelBMFont::create(isAI ? "COM AI : ON" : "COM AI : OFF", kPauseFont);
		ai_label->setColor(isAI ? ccc3(255, 160, 120) : ccc3(220, 220, 220));
		aiBtn = CCMenuItemLabel::create(ai_label, this, menu_selector(PauseLayer::onToggleAI));
		aiBtn->setScale(itemScale);
	}

	const size_t rowCount = verticalItems.size() + 1 + (hasAiRow ? 1 : 0);
	const float pitch = rowCount >= 7 ? 23.0f : (rowCount == 6 ? 24.5f : 26.0f);
	const float panelW = hasSelectRow ? 296.0f : 256.0f;
	const float panelH = static_cast<float>(rowCount) * pitch + 28.0f;
	menu_bar_b = nswos::panelSized(panelW, panelH);
	if (menu_bar_b)
	{
		menu_bar_b->setPosition(Vec2(cx, cy));
		addChild(menu_bar_b, 2);
	}
	menu_bar_t = nullptr;
	pauseTitle = nullptr;

	CCArray *menuArray = CCArray::create();
	const float halfSpan = (static_cast<float>(rowCount) - 1.0f) * 0.5f;
	for (size_t i = 0; i < verticalItems.size(); ++i)
	{
		verticalItems[i]->setPosition(Vec2(cx, cy + (halfSpan - static_cast<float>(i)) * pitch));
		menuArray->addObject(verticalItems[i]);
	}

	const float audioY = cy + (halfSpan - static_cast<float>(verticalItems.size())) * pitch;
	constexpr float kAudioColOffset = 58.0f;
	musicBtn->setPosition(Vec2(cx - kAudioColOffset, audioY));
	voiceBtn->setPosition(Vec2(cx + kAudioColOffset, audioY));
	menuArray->addObject(musicBtn);
	menuArray->addObject(voiceBtn);

	if (aiBtn)
	{
		const float aiY = cy + (halfSpan - static_cast<float>(verticalItems.size() + 1)) * pitch;
		aiBtn->setPosition(Vec2(cx, aiY));
		menuArray->addObject(aiBtn);
	}
	pauseMenu = Menu::createWithArray(menuArray);
	pauseMenu->setPosition(Vec2(0, 0));
	addChild(pauseMenu, 4);

	return true;
}

void PauseLayer::setMainPauseVisible(bool visible)
{
	if (menu_bar_b) menu_bar_b->setVisible(visible);
	if (pauseMenu) pauseMenu->setVisible(visible);
	if (surrender_text) surrender_text->setVisible(visible);
	if (pauseTitle) pauseTitle->setVisible(visible);
}

void PauseLayer::onResume(Ref *sender)
{
	if (auto *gl = getGameLayer())
	{
		if (gl->_pauseLayer)
		{
			gl->resumeFromPause();
			return;
		}
	}

	nswos::options::applyMatchBgm(nswos::options::isBgmEnabled());
	if (nswos::options::isVoiceEnabled())
	{
		SimpleAudioEngine::sharedEngine()->resumeAllEffects();
	}
	else
	{
		SimpleAudioEngine::sharedEngine()->stopAllEffects();
	}
	nswos::playUiSfx(nswos::UiSfx::PopupClose);

	Director::sharedDirector()->popScene();
	getGameLayer()->_isPause = false;
}

void PauseLayer::onBackToSelect(Ref *sender)
{
	if (exitLayer)
		return;
	setMainPauseVisible(false);
	exitLayer = nswos::createConfirmDialog(
		"Are you sure?", "Return to Character Selection?",
		this, menu_selector(PauseLayer::onLeftToSelect), menu_selector(PauseLayer::onCancel));
	addChild(exitLayer, 500);
}

void PauseLayer::onLeftToSelect(Ref *sender)
{
	nswos::playUiSfx(nswos::UiSfx::Confirm);
	getGameLayer()->_returnToSelect = true;
	Director::sharedDirector()->popScene();

	getGameLayer()->_isPause = false;
}

void PauseLayer::onBackToMenu(Ref *sender)
{
	if (exitLayer)
		return;
	setMainPauseVisible(false);
	exitLayer = nswos::createConfirmDialog(
		"Are you sure?", "Return to Main Menu?",
		this, menu_selector(PauseLayer::onLeft), menu_selector(PauseLayer::onCancel));
	addChild(exitLayer, 500);
}

void PauseLayer::onLeft(Ref *sender)
{
	nswos::playUiSfx(nswos::UiSfx::Confirm);
	auto *gl = getGameLayer();
	if (!gl)
		return;
	gl->_isSurrender = true;
	if (gl->_pauseLayer)
	{
		gl->_pauseLayer = nullptr;
		gl->_isPause = false;
		removeFromParentAndCleanup(true);
		gl->onGameOver(false);
		return;
	}
	Director::sharedDirector()->popScene();

	gl->_isPause = false;
}

void PauseLayer::onCancel(Ref *sender)
{
	setMainPauseVisible(true);
	nswos::playUiSfx(nswos::UiSfx::Cancel);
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

	nswos::playUiSfx(nswos::UiSfx::PopupOpen);
	setMainPauseVisible(false);

	const bool isTraining = (s_GameMode == GameMode::Training);
	auto training = isTraining ? dynamic_cast<ModeTraining *>(getGameModeHandler()) : nullptr;

	nswos::options::OptionsConfig cfg;
	cfg.inMatch = true;
	cfg.showComAi = false; // Training COM AI toggle is the HUD button now
	cfg.comAiEnabled = training ? training->dummyAIEnabled : false;
	cfg.onToggleComAi = [this]() -> bool {
		return toggleComAiState();
	};
	cfg.onClose = [this]() {
		onOptionsClose();
	};

	optionsLayer = nswos::options::OptionsOverlay::create(cfg);
	if (optionsLayer)
		addChild(optionsLayer, 550);
}

bool PauseLayer::toggleComAiState()
{
	auto training = dynamic_cast<ModeTraining *>(getGameModeHandler());
	if (!training)
		return false;

	training->dummyAIEnabled = !training->dummyAIEnabled;

	const char *text = training->dummyAIEnabled ? "COM AI : ON" : "COM AI : OFF";
	ccColor3B col = training->dummyAIEnabled ? ccc3(255, 160, 120) : ccc3(220, 220, 220);
	if (ai_label)
	{
		ai_label->setString(text);
		ai_label->setColor(col);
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
	return training->dummyAIEnabled;
}

void PauseLayer::onToggleAI(Ref *sender)
{
	const bool enabled = toggleComAiState();
	nswos::playUiSfx(nswos::UiSfx::Click);
	if (auto overlay = dynamic_cast<nswos::options::OptionsOverlay *>(optionsLayer))
	{
		overlay->refreshComAi(enabled);
	}
}

void PauseLayer::refreshAudioLabels()
{
	if (musicLabel)
	{
		const bool on = nswos::options::isBgmEnabled();
		musicLabel->setString(on ? "Music : ON" : "Music : OFF");
		musicLabel->setColor(on ? ccc3(245, 245, 245) : ccc3(160, 160, 160));
	}
	if (voiceLabel)
	{
		const bool on = nswos::options::isVoiceEnabled();
		voiceLabel->setString(on ? "Voice : ON" : "Voice : OFF");
		voiceLabel->setColor(on ? ccc3(245, 245, 245) : ccc3(160, 160, 160));
	}
}

void PauseLayer::onToggleMusic(Ref *sender)
{
	auto ud = UserDefault::sharedUserDefault();
	const bool next = !nswos::options::isBgmEnabled();
	ud->setBoolForKey(nswos::options::kMusicKey, next);
	ud->flush();
	nswos::options::applyMatchBgm(next);
	nswos::playUiSfx(nswos::UiSfx::Click);
	refreshAudioLabels();
}

void PauseLayer::onToggleVoice(Ref *sender)
{
	auto ud = UserDefault::sharedUserDefault();
	const bool next = !nswos::options::isVoiceEnabled();
	ud->setBoolForKey(nswos::options::kVoiceKey, next);
	ud->flush();
	if (!next)
		SimpleAudioEngine::sharedEngine()->stopAllEffects();
	nswos::playUiSfx(nswos::UiSfx::Click);
	refreshAudioLabels();
}

void PauseLayer::onOptionsClose()
{
	if (optionsLayer)
	{
		optionsLayer->removeFromParent();
		optionsLayer = nullptr;
	}
	refreshAudioLabels();
	setMainPauseVisible(true);
}

void PauseLayer::onCustomHud(Ref *sender)
{
	if (hudEditorLayer)
		return;

	nswos::playUiSfx(nswos::UiSfx::PopupOpen);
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

	// 2. Non-draggable reference HUD chrome (NSWOS status panel, head portrait, HP/EXP bars & minimap)
	const float hudPanelScale = nswos::scale("hud/panel", HudLayer::kHudPanelScale);
	const float panelK = HudLayer::kHudPanelScale * nswos::K;
	if (auto refPanel = nswos::sprite("hud/panel", HudLayer::kHudPanelScale))
	{
		refPanel->setAnchorPoint(Vec2(0, 1));
		refPanel->setPosition(Vec2(0, winSize.height));
		hudEditorLayer->addChild(refPanel, 3);
	}
	if (hud && hud->gearMenuSprite && hud->gearMenuSprite->getNormalImage())
	{
		auto imgNode = dynamic_cast<Sprite *>(hud->gearMenuSprite->getNormalImage());
		if (imgNode && imgNode->displayFrame())
		{
			auto refAvatar = Sprite::createWithSpriteFrame(imgNode->displayFrame());
			refAvatar->setAnchorPoint(Vec2(0, 1));
			refAvatar->setScale(hudPanelScale);
			refAvatar->setPosition(Vec2(0, winSize.height));
			hudEditorLayer->addChild(refAvatar, 4);
		}
	}
	auto addRefBar = [&](const char *key, float x0, float x1, float yc, float h) {
		if (auto bar = nswos::sprite(key, 1.0f))
		{
			bar->setAnchorPoint(Vec2(0, 0.5f));
			bar->setPosition(Vec2(x0 * panelK, winSize.height - yc * panelK));
			bar->setScaleX((x1 - x0) * panelK / bar->getContentSize().width);
			bar->setScaleY(h * panelK / bar->getContentSize().height);
			hudEditorLayer->addChild(bar, 5);
		}
	};
	addRefBar("hud/hpbar", 288, 706, 88.5f, 13);
	addRefBar("hud/expbar", 252, 596, 122.5f, 13);

	if (auto refMinimap = nswos::sprite("hud/minimap", 0.42f))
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

	auto makeTopBtn = [this](const char *txt, nswos::ButtonVariant variant, SEL_MenuHandler sel) {
		return nswos::makeButton(txt, variant, 76.0f, 20.0f, this, sel);
	};
	MenuItem *btns[5] = {
		makeTopBtn("Simpan UI", nswos::ButtonVariant::Primary, menu_selector(PauseLayer::onHudSave)),
		makeTopBtn("Reset UI", nswos::ButtonVariant::Secondary, menu_selector(PauseLayer::onHudReset)),
		makeTopBtn("Skala +", nswos::ButtonVariant::Secondary, menu_selector(PauseLayer::onHudScaleUp)),
		makeTopBtn("Skala -", nswos::ButtonVariant::Secondary, menu_selector(PauseLayer::onHudScaleDown)),
		makeTopBtn("Tutup", nswos::ButtonVariant::Tertiary, menu_selector(PauseLayer::onHudCancel)),
	};
	auto menu = Menu::create();
	for (int i = 0; i < 5; ++i)
	{
		btns[i]->setPosition(Vec2(winSize.width * (i + 0.5f) / 5.0f, barY + barH * 0.5f));
		menu->addChild(btns[i]);
	}
	menu->setPosition(Vec2(0, 0));
	hudEditorLayer->addChild(menu, 30);

	hudStatusLabel = CCLabelBMFont::create("Dipilih: -", nswos::kFont);
	hudStatusLabel->setScale(0.23f * nswos::K);
	hudStatusLabel->setColor(nswos::kColorWarmGold);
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
		"nswos_JoyStickBg.png", "nswos_n_attack.png",
		"Naruto_skill1.png", "Naruto_skill2.png", "Naruto_skill3.png", "Naruto_skill4.png", "Naruto_skill5.png",
		"nswos_item1.png", "nswos_item2.png", "nswos_item3.png", "nswos_item4.png"
	};

	hudHandles.clear();
	hudHandlePos.clear();
	hudHandleScale.clear();
	hudSelectedIdx = -1;
	auto makeScaledHandle = [](const CCSize &designSize, Sprite *child) -> Node * {
		Node *holder = Node::create();
		holder->setContentSize(designSize);
		holder->setAnchorPoint(Vec2(0, 0));
		if (child)
		{
			const CCSize csz = child->getContentSize();
			if (csz.width > 0.0f && csz.height > 0.0f)
			{
				child->setScaleX(designSize.width / csz.width);
				child->setScaleY(designSize.height / csz.height);
			}
			child->setAnchorPoint(Vec2(0.5f, 0.5f));
			child->setPosition(Vec2(designSize.width * 0.5f, designSize.height * 0.5f));
			holder->addChild(child);
		}
		return holder;
	};

	for (int i = 0; i < kHudItemCount; ++i)
	{
		Node *handleSpr = nullptr;
		if (i == 0)
		{
			auto bgFrame = getSpriteFrame("nswos_JoyStickBg.png");
			if (!bgFrame) bgFrame = getSpriteFrame("JoyStickBg.png");
			auto knobFrame = getSpriteFrame("nswos_JoyStick.png");
			if (!knobFrame) knobFrame = getSpriteFrame("JoyStick.png");
			auto joyBg = bgFrame ? Sprite::createWithSpriteFrame(bgFrame) : nullptr;
			auto knob = knobFrame ? Sprite::createWithSpriteFrame(knobFrame) : nullptr;
			const CCSize joyBgDesign(80.0f, 80.0f);
			if (joyBg)
			{
				handleSpr = makeScaledHandle(joyBgDesign, joyBg);
				if (knob)
				{
					const CCSize ksz = knob->getContentSize();
					if (ksz.width > 52.0f || ksz.height > 52.0f)
					{
						knob->setScaleX(50.0f / ksz.width);
						knob->setScaleY(50.0f / ksz.height);
					}
					knob->setAnchorPoint(Vec2(0.5f, 0.5f));
					knob->setPosition(Vec2(joyBgDesign.width * 0.5f, joyBgDesign.height * 0.5f));
					handleSpr->addChild(knob, 1);
				}
			}
		}
		else if (auto ab = dynamic_cast<ActionButton *>(targets[i]))
		{
			if (auto frame = ab->displayIconFrame())
			{
				handleSpr = makeScaledHandle(ab->getContentSize(), Sprite::createWithSpriteFrame(frame));
			}
		}
		else if (targets[i])
		{
			auto sp = dynamic_cast<Sprite *>(targets[i]);
			if (sp && sp->displayFrame())
				handleSpr = Sprite::createWithSpriteFrame(sp->displayFrame());
		}
		if (!handleSpr)
		{
			if (auto fbFrame = getSpriteFrame(fallbackFrames[i]))
			{
				const CCSize fbSz = fbFrame->getOriginalSize();
				const CCSize defSz = (i == 1) ? CCSize(55.0f, 55.0f) : CCSize(44.0f, 44.0f);
				if (fbSz.width > defSz.width + 1.0f || fbSz.height > defSz.height + 1.0f)
					handleSpr = makeScaledHandle(defSz, Sprite::createWithSpriteFrame(fbFrame));
				else
					handleSpr = Sprite::createWithSpriteFrame(fbFrame);
			}
		}
		if (!handleSpr)
			handleSpr = Node::create();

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
	nswos::playUiSfx(nswos::UiSfx::Click);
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
	nswos::playUiSfx(nswos::UiSfx::Click);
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

	// right cluster (attack, skills, items 2-4) keeps the HudLayer thumb margin; joystick and item 1 stay left
	for (int i = 1; i < kHudItemCount; ++i)
		if (i != 7)
			pts[i] = pts[i] + Vec2(-kHudMarginRight, kHudMarginBottom);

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
	ud->setFloatForKey("hud_ref_w", winSize.width); // right-side buttons follow the right edge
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
	nswos::playUiSfx(nswos::UiSfx::Confirm);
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
