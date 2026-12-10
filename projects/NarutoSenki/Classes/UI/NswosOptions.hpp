#pragma once
#include "Defines.h"
#include "Data/AiDifficulty.hpp"
#include "UI/NswosTheme.hpp"
#include "UI/VoiceSetting.hpp"
#include <functional>
#include <vector>

namespace nswos::options
{
static constexpr const char *kMusicKey = "isBGM";
static constexpr const char *kAntiAliasKey = "isAntiAlias";
static constexpr const char *kEnemyGuardianKey = "isEnemyGuardian";
static constexpr const char *kTeamGuardianKey = "isTeamGuardian";
static constexpr const char *kFpsCapKey = "fpsCap";
static constexpr const char *kHasSaveKey = "isHavingSave";
static constexpr const char *kExtOptionsInitKey = "hasExtOptionsV1";

inline void ensureDefaults()
{
	auto ud = UserDefault::sharedUserDefault();
	bool dirty = false;

	if (!ud->getBoolForKey(kHasSaveKey, false))
	{
		ud->setBoolForKey(kHasSaveKey, true);
		ud->setBoolForKey(kMusicKey, true);
		ud->setBoolForKey(kVoiceKey, true);
		dirty = true;
	}
	if (!ud->getBoolForKey(kExtOptionsInitKey, false))
	{
		ud->setBoolForKey(kExtOptionsInitKey, true);
		ud->setBoolForKey(kAntiAliasKey, true);
		ud->setBoolForKey(kEnemyGuardianKey, true);
		ud->setBoolForKey(kTeamGuardianKey, false);
		ud->setIntegerForKey(kFpsCapKey, 60);
		dirty = true;
	}
	if (dirty)
		ud->flush();
}

inline bool isBgmEnabled() { return UserDefault::sharedUserDefault()->getBoolForKey(kMusicKey, true); }
inline bool isAntiAliasEnabled() { return UserDefault::sharedUserDefault()->getBoolForKey(kAntiAliasKey, true); }
inline bool isEnemyGuardianEnabled() { return UserDefault::sharedUserDefault()->getBoolForKey(kEnemyGuardianKey, true); }
inline bool isTeamGuardianEnabled() { return UserDefault::sharedUserDefault()->getBoolForKey(kTeamGuardianKey, false); }
inline int getFpsCap()
{
	return UserDefault::sharedUserDefault()->getIntegerForKey(kFpsCapKey, 60) <= 30 ? 30 : 60;
}

inline void applyAntiAliasSetting()
{
	Texture2D::setDefaultAntiAlias(isAntiAliasEnabled());
	Texture2D::applyDefaultTexParametersToAll();
}

inline void applyFpsSetting()
{
	Director::sharedDirector()->setAnimationInterval(1.0 / static_cast<double>(getFpsCap()));
}

inline void applyMatchBgm(bool enabled)
{
	auto *engine = SimpleAudioEngine::sharedEngine();
	if (enabled)
	{
		engine->resumeBackgroundMusic();
		if (!engine->isBackgroundMusicPlaying())
			engine->playBackgroundMusic(BATTLE_MUSIC, true);
	}
	else
	{
		engine->stopBackgroundMusic();
	}
}

inline void applyStartupSettings()
{
	ensureDefaults();
	applyAntiAliasSetting();
	applyFpsSetting();
}

struct OptionsConfig
{
	bool inMatch = false;
	bool showComAi = false;
	bool comAiEnabled = false;
	std::function<bool()> onToggleComAi;
	std::function<void()> onClose;
};

/**
 * Shared Options modal used identically by StartMenu and PauseLayer so all settings
 * stay aligned in layout, persistence (UserDefault::flush), and immediate side-effects.
 */
class OptionsOverlay : public LayerColor
{
public:
	static OptionsOverlay *create(const OptionsConfig &cfg)
	{
		auto layer = new OptionsOverlay();
		if (layer && layer->initWithConfig(cfg))
		{
			layer->autorelease();
			return layer;
		}
		delete layer;
		return nullptr;
	}

	void refreshComAi(bool enabled)
	{
		_comAiEnabled = enabled;
		if (_comAiPill)
			updatePill(_comAiPill, enabled ? "ON" : "OFF", enabled);
	}

	void onEnter() override
	{
		LayerColor::onEnter();
		setKeypadEnabled(true);
	}

	void onExit() override
	{
		setKeypadEnabled(false);
		LayerColor::onExit();
	}

	void keyBackClicked() override
	{
		onCloseClicked(nullptr);
	}

	void dismiss()
	{
		onCloseClicked(nullptr);
	}

private:
	struct RowSpec
	{
		const char *label;
		std::function<bool()> isActive;
		std::function<const char *()> caption;
		std::function<void()> toggle;
	};

	bool initWithConfig(const OptionsConfig &cfg)
	{
		const ccColor4B dimCol = cfg.inMatch ? ccc4(0, 0, 0, 175) : nswos::kDim;
		if (!LayerColor::initWithColor(dimCol, winSize.width, winSize.height))
			return false;

		ensureDefaults();
		_cfg = cfg;
		_comAiEnabled = cfg.comAiEnabled;

		const float cx = winSize.width * 0.5f;
		const float cy = winSize.height * 0.5f;

		std::vector<RowSpec> rows;
		rows.push_back({"Music",
						[]() { return isBgmEnabled(); },
						[]() { return isBgmEnabled() ? "ON" : "OFF"; },
						[this]() {
							auto ud = UserDefault::sharedUserDefault();
							const bool next = !isBgmEnabled();
							ud->setBoolForKey(kMusicKey, next);
							ud->flush();
							if (!_cfg.inMatch)
							{
								if (next)
									SimpleAudioEngine::sharedEngine()->playBackgroundMusic(LOBBY_MUSIC, true);
								else
									SimpleAudioEngine::sharedEngine()->stopBackgroundMusic();
							}
							else
							{
								applyMatchBgm(next);
							}
						}});
		rows.push_back({"Voice",
						[]() { return isVoiceEnabled(); },
						[]() { return isVoiceEnabled() ? "ON" : "OFF"; },
						[]() {
							auto ud = UserDefault::sharedUserDefault();
							const bool next = !isVoiceEnabled();
							ud->setBoolForKey(kVoiceKey, next);
							ud->flush();
							if (!next)
								SimpleAudioEngine::sharedEngine()->stopAllEffects();
						}});
		rows.push_back({"Anti-Aliasing",
						[]() { return isAntiAliasEnabled(); },
						[]() { return isAntiAliasEnabled() ? "ON" : "OFF"; },
						[]() {
							auto ud = UserDefault::sharedUserDefault();
							ud->setBoolForKey(kAntiAliasKey, !isAntiAliasEnabled());
							ud->flush();
							applyAntiAliasSetting();
						}});
		rows.push_back({"Enemy Guardian",
						[]() { return isEnemyGuardianEnabled(); },
						[]() { return isEnemyGuardianEnabled() ? "ON" : "OFF"; },
						[]() {
							auto ud = UserDefault::sharedUserDefault();
							ud->setBoolForKey(kEnemyGuardianKey, !isEnemyGuardianEnabled());
							ud->flush();
						}});
		rows.push_back({"Team Guardian",
						[]() { return isTeamGuardianEnabled(); },
						[]() { return isTeamGuardianEnabled() ? "ON" : "OFF"; },
						[]() {
							auto ud = UserDefault::sharedUserDefault();
							ud->setBoolForKey(kTeamGuardianKey, !isTeamGuardianEnabled());
							ud->flush();
						}});
		rows.push_back({"Frame Rate",
						[]() { return getFpsCap() >= 60; },
						[]() { return getFpsCap() >= 60 ? "60 FPS" : "30 FPS"; },
						[]() {
							auto ud = UserDefault::sharedUserDefault();
							ud->setIntegerForKey(kFpsCapKey, getFpsCap() >= 60 ? 30 : 60);
							ud->flush();
							applyFpsSetting();
						}});
		rows.push_back({"COM Skill",
						[]() { return ai::getLevel() == ai::Hard; },
						[]() { return ai::levelName(ai::getLevel()); },
						[]() { ai::setLevel((ai::getLevel() + 1) % 3); }});
		if (_cfg.showComAi)
		{
			rows.push_back({"COM AI",
							[this]() { return _comAiEnabled; },
							[this]() { return _comAiEnabled ? "ON" : "OFF"; },
							[this]() {
								if (_cfg.onToggleComAi)
									_comAiEnabled = _cfg.onToggleComAi();
							}});
		}

		const float pitch = 25.0f;
		const float panelW = 336.0f;
		const float panelH = _cfg.showComAi ? 272.0f : 254.0f;
		auto panel = nswos::panelSized(panelW, panelH);
		if (panel)
		{
			panel->setPosition(Vec2(cx, cy));
			addChild(panel, 1);
		}

		auto title = CCLabelBMFont::create("Options", nswos::kFont);
		title->setColor(nswos::kColorWarmGold);
		title->setScale(nswos::textScale(nswos::kFont, nswos::type::Title));
		title->setPosition(Vec2(cx, cy + panelH * 0.5f - 20.0f));
		addChild(title, 2);

		CCArray *menuItems = CCArray::create();
		const float firstRowY = cy + panelH * 0.5f - 46.0f;
		const float labelScale = nswos::textScale(nswos::kFont, nswos::type::Body);

		_rows = std::move(rows);
		for (size_t i = 0; i < _rows.size(); ++i)
		{
			const float rowY = firstRowY - static_cast<float>(i) * pitch;

			auto lbl = CCLabelBMFont::create(_rows[i].label, nswos::kFont);
			lbl->setAnchorPoint(Vec2(0.0f, 0.5f));
			lbl->setColor(nswos::kColorText);
			lbl->setScale(labelScale);
			lbl->setPosition(Vec2(cx - 134.0f, rowY));
			addChild(lbl, 2);

			const bool active = _rows[i].isActive();
			auto pill = nswos::makeButton(
				_rows[i].caption(),
				active ? nswos::ButtonVariant::Primary : nswos::ButtonVariant::Tertiary,
				84.0f, 20.0f, this, menu_selector(OptionsOverlay::onRowClicked));
			pill->setTag(static_cast<int>(i));
			pill->setPosition(Vec2(cx + 88.0f, rowY));
			menuItems->addObject(pill);
			_pills.push_back(pill);

			if (_cfg.showComAi && i == _rows.size() - 1)
				_comAiPill = pill;
		}

		auto closeBtn = nswos::makeButton("Return", nswos::ButtonVariant::Tertiary, 108.0f, 22.0f,
										  this, menu_selector(OptionsOverlay::onCloseClicked));
		closeBtn->setPosition(Vec2(cx, cy - panelH * 0.5f + 22.0f));
		menuItems->addObject(closeBtn);

		auto panelBlock = MenuItem::create();
		panelBlock->setContentSize(CCSize(panelW, panelH));
		panelBlock->setPosition(Vec2(cx, cy));
		menuItems->addObject(panelBlock);

		auto outside = _cfg.inMatch
						   ? MenuItem::create()
						   : MenuItem::create(this, menu_selector(OptionsOverlay::onCloseClicked));
		outside->setContentSize(winSize);
		outside->setPosition(Vec2(cx, cy));
		menuItems->addObject(outside);

		auto menu = Menu::createWithArray(menuItems);
		menu->setPosition(Vec2(0, 0));
		menu->setTouchPriority(kCCMenuHandlerPriority - 10);
		addChild(menu, 5);

		if (!_cfg.inMatch && panel)
		{
			setOpacity(0);
			runAction(FadeTo::create(0.15f, dimCol.a));
			const float targetSX = panel->getScaleX();
			const float targetSY = panel->getScaleY();
			panel->setScaleX(targetSX * 0.85f);
			panel->setScaleY(targetSY * 0.85f);
			panel->runAction(ScaleTo::create(0.15f, targetSX, targetSY));
		}

		return true;
	}

	static void updatePill(MenuItemSprite *pill, const char *text, bool active)
	{
		if (!pill)
			return;
		const auto variant = active ? nswos::ButtonVariant::Primary : nswos::ButtonVariant::Tertiary;
		pill->setNormalImage(nswos::makeButtonFace(text, variant, 84.0f, 20.0f, 0));
		pill->setSelectedImage(nswos::makeButtonFace(text, variant, 84.0f, 20.0f, 1));
		pill->setDisabledImage(nswos::makeButtonFace(text, variant, 84.0f, 20.0f, 2));
	}

	void onRowClicked(Ref *sender)
	{
		auto item = static_cast<MenuItemSprite *>(sender);
		const int idx = item ? item->getTag() : -1;
		if (idx < 0 || idx >= static_cast<int>(_rows.size()))
			return;

		_rows[idx].toggle();
		nswos::playUiSfx(nswos::UiSfx::Click);
		updatePill(_pills[idx], _rows[idx].caption(), _rows[idx].isActive());
	}

	void onCloseClicked(Ref *sender)
	{
		(void)sender;
		if (_closing)
			return;
		_closing = true;
		setKeypadEnabled(false);
		nswos::playUiSfx(nswos::UiSfx::PopupClose);
		if (_cfg.onClose)
			_cfg.onClose();
	}

	OptionsConfig _cfg;
	std::vector<RowSpec> _rows;
	std::vector<MenuItemSprite *> _pills;
	MenuItemSprite *_comAiPill = nullptr;
	bool _comAiEnabled = false;
	bool _closing = false;
};
} // namespace nswos::options
