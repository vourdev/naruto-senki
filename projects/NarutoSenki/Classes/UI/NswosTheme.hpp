#pragma once
#include "Defines.h"
#include "UI/NswosAssets.h"
#include "UI/NswosFrames.h"
#include "UI/VoiceSetting.hpp"
#include "Utils/CCActionExtensions.hpp"
#include <unordered_map>

// Front-end theme (title, main menu, options, credits).
//
// The UI art is laid out on a 640x352 design; Kenshin uses 570x320 (fixed height), so every
// art coordinate is multiplied by K. Art lives in Resources/UI/NSWOS/<key>.png and is
// produced by tools/build_nswos_ui.py, which also writes the stored/raw ratio of each asset
// to UI/NswosAssets.h. Call sites only state the art's reference scale (scale("menu/menu_bg", 0.40)).
// Lua mirror: lua/ui/nswos.lua.
namespace nswos
{
static constexpr float K = NswosAssets::K;

// Colours & typography sampled from the UI art.
static const ccColor3B kChrome = {253, 253, 253};
static const ccColor3B kGold = {192, 139, 86};
static const ccColor3B kCrimson = {208, 80, 48};
static const ccColor4B kDim = {0, 0, 0, 150};

static const ccColor3B kColorText = {246, 242, 232};
static const ccColor3B kColorMuted = {185, 175, 155};
static const ccColor3B kColorSuccess = {115, 220, 145};
static const ccColor3B kColorCyan = {110, 205, 232};
static const ccColor3B kColorWarmGold = {242, 212, 120};
static const ccColor4B kColorGoldRim = {200, 164, 93, 230};

static constexpr const char *kFont = "Fonts/nswos_1.fnt";
static constexpr const char *kFontSerif = "Fonts/nswos_serif.fnt";
static constexpr const char *kFontReggae = "Fonts/nswos_reggae.fnt";

// Typography tokens: text heights in design units (320 px screen height). On a 1080p phone
// one unit is ~3.4 px, so Body (11) renders ~38 px tall. Use textScale() to apply them.
namespace type
{
static constexpr float Title = 16.0f;   // dialog titles
static constexpr float Heading = 13.5f; // menu rows, item names
static constexpr float Body = 11.0f;    // descriptions, values
static constexpr float Caption = 9.0f;  // hints, small labels
static constexpr float Button = 12.0f;  // button captions (capped by the button height)
} // namespace type

/** Scale that makes a BMFont line `heightUnits` tall (fonts differ in their line height). */
static inline float textScale(const char *font, float heightUnits)
{
	string f = font ? font : "";
	float lineHeight = 34.0f; // nswos_1 / 1.fnt
	if (f.find("serif") != string::npos)
		lineHeight = 50.0f;
	else if (f.find("reggae") != string::npos)
		lineHeight = 72.0f;
	else if (f.find("heroname") != string::npos)
		lineHeight = 75.0f;
	return heightUnits / lineHeight;
}

/** Art design units -> Kenshin design units. */
static inline float u(float nswosUnits) { return nswosUnits * K; }

static inline string path(const string &key) { return "UI/NSWOS/" + key + ".png"; }

static inline float ratio(const string &key)
{
	for (const auto &e : NswosAssets::kEntries)
		if (key == e.key)
			return e.ratio;
	CCLOG("[NSWOS] unknown asset key %s", key.c_str());
	return 1.0f;
}

/** Runtime scale that draws `key` at the size the reference layout draws it at `nswosScale`. */
static inline float scale(const string &key, float nswosScale) { return nswosScale * K / ratio(key); }

/** Dialog panel (notif_bg art) stretched to `width` x `height` design units. */
static inline Sprite *panelSized(float width, float height)
{
	auto s = Sprite::create(path("options/panel").c_str());
	if (s)
	{
		s->setScaleX(width / s->getContentSize().width);
		s->setScaleY(height / s->getContentSize().height);
	}
	return s;
}

static inline Sprite *sprite(const string &key, float nswosScale)
{
	auto s = Sprite::create(path(key).c_str());
	if (s)
		s->setScale(scale(key, nswosScale));
	return s;
}

/** Full-screen background, scaled to cover the screen without distortion. */
static inline Sprite *cover(const string &key)
{
	auto s = Sprite::create(path(key).c_str());
	if (!s)
		return nullptr;
	const auto size = s->getContentSize();
	s->setScale(MAX(winSize.width / size.width, winSize.height / size.height));
	s->setPosition(Vec2(winSize.width / 2, winSize.height / 2));
	return s;
}

/** Black and white fog bands drifting across the screen (main menu, 130 s each way). */
static inline void addFogs(Node *parent, int zBlack, int zWhite)
{
	const float cx = winSize.width / 2, cy = winSize.height / 2;

	auto black = sprite("menu/black_fog", 1.0f);
	black->setPosition(Vec2(cx - u(1667), cy - u(96)));
	parent->addChild(black, zBlack);
	auto blackMove = MoveBy::create(130, Vec2(u(3260), 0));
	black->runAction(RepeatForever::create(newSequence(blackMove, blackMove->reverse())));

	auto white = sprite("menu/white_fog", 1.0f);
	white->setPosition(Vec2(cx - u(1667), cy));
	white->setOpacity(200);
	parent->addChild(white, zWhite);
	auto whiteMove = MoveBy::create(130, Vec2(u(3260), 0));
	white->runAction(RepeatForever::create(newSequence(whiteMove, whiteMove->reverse())));
}

/**
 * Menu item from the UI art. The sprites keep their own size and the item carries the scale,
 * so the touch area matches what is drawn. A pressed image equal to the normal one is dimmed.
 */
static inline MenuItemSprite *imageItem(const string &key, const string &pressedKey, float nswosScale,
										Ref *target, SEL_MenuHandler selector)
{
	auto normal = Sprite::create(path(key).c_str());
	auto pressed = Sprite::create(path(pressedKey).c_str());
	if (pressedKey == key)
		pressed->setColor(ccc3(190, 190, 190));
	auto item = MenuItemSprite::create(normal, pressed, nullptr, target, selector);
	item->setScale(scale(key, nswosScale));
	return item;
}

/** Text button: smoke strip with a brush caption, `width` x `height` design units. */
static inline MenuItemSprite *textItem(const char *caption, float width, float height, Ref *target, SEL_MenuHandler selector)
{
	auto make = [&](bool pressed) {
		auto strip = Sprite::create(path("select/button_bg").c_str());
		const auto size = strip->getContentSize();
		strip->setScaleX(width / size.width);
		strip->setScaleY(height / size.height);
		auto node = Sprite::create();
		node->setContentSize(CCSize(width, height));
		strip->setAnchorPoint(Vec2(0, 0));
		node->addChild(strip);
		auto label = CCLabelBMFont::create(caption, kFont);
		label->setScale(MIN(0.42f * K, height * 0.62f / MAX(1.0f, label->getContentSize().height)));
		label->setPosition(Vec2(width / 2, height / 2 + 1));
		if (pressed)
			label->setColor(ccc3(190, 190, 190));
		node->addChild(label);
		return node;
	};
	return MenuItemSprite::create(make(false), make(true), nullptr, target, selector);
}

/** Gold leaf back button (credits/select), top-left. */
static inline Menu *backButton(Ref *target, SEL_MenuHandler selector)
{
	auto item = imageItem("menu/back_btn", "menu/back_btn", 0.12f, target, selector);
	auto menu = Menu::create(item, nullptr);
	menu->setPosition(Vec2(u(24), winSize.height - u(18)));
	return menu;
}
/** UI sound cues; each has an 80 ms cooldown and respects isVoice. */
enum class UiSfx
{
	Click,
	Hover,
	ModeSelect,
	SkillSelect,
	Confirm,
	Cancel,
	PopupOpen,
	PopupClose,
	FormSwap,
	Error
};

static inline const char *uiSfxPath(UiSfx cue)
{
	switch (cue)
	{
	case UiSfx::ModeSelect:  return "Audio/Menu/select2.ogg";
	case UiSfx::SkillSelect: return "Audio/Menu/select3.ogg";
	case UiSfx::Confirm:     return "Audio/Menu/confirm.ogg";
	case UiSfx::Cancel:
	case UiSfx::PopupClose:  return "Audio/Menu/cancel.ogg";
	case UiSfx::PopupOpen:   return "Audio/Menu/notif_music.ogg";
	case UiSfx::FormSwap:    return "Audio/Menu/chang_btn.ogg";
	case UiSfx::Error:       return "Audio/Menu/failed_btn.ogg";
	case UiSfx::Hover: // NSWOS: every arrow / page turn plays select.ogg, like the character select arrows
	case UiSfx::Click:
	default:                 return "Audio/Menu/select.ogg";
	}
}

static inline void playUiSfx(UiSfx cue)
{
	if (!nswos::options::isVoiceEnabled())
		return;
	struct cc_timeval now;
	CCTime::gettimeofdayCocos2d(&now, nullptr);
	const double nowMs = now.tv_sec * 1000.0 + now.tv_usec / 1000.0;
	static std::unordered_map<int, double> s_lastPlayMs;
	const int key = static_cast<int>(cue);
	auto it = s_lastPlayMs.find(key);
	if (it != s_lastPlayMs.end() && (nowMs - it->second) < 80.0)
		return;
	s_lastPlayMs[key] = nowMs;
	SimpleAudioEngine::sharedEngine()->playEffect(uiSfxPath(cue));
}

/** Button variants shared by all C++ dialogs and scenes. */
enum class ButtonVariant
{
	Primary,
	Secondary,
	Tertiary,
	Danger,
	Icon
};

static inline const char *buttonSpriteKey(ButtonVariant variant)
{
	switch (variant)
	{
	case ButtonVariant::Primary:   return "buttons/primary";
	case ButtonVariant::Danger:    return "buttons/danger";
	case ButtonVariant::Tertiary:  return "buttons/tertiary";
	case ButtonVariant::Icon:      return "buttons/icon";
	case ButtonVariant::Secondary:
	default:                       return "buttons/secondary";
	}
}

static inline Node *makeButtonFace(const char *caption, ButtonVariant variant, float width, float height, int state,
								   const char *fontPath = nullptr)
{
	ccColor3B textCol = kColorText;
	switch (variant)
	{
	case ButtonVariant::Primary:
	case ButtonVariant::Danger:
		textCol = ccc3(252, 246, 232);
		break;
	case ButtonVariant::Tertiary:
		textCol = ccc3(228, 224, 214);
		break;
	case ButtonVariant::Icon:
		textCol = kColorWarmGold;
		break;
	case ButtonVariant::Secondary:
	default:
		textCol = kColorText;
		break;
	}

	auto box = Sprite::create();
	box->setContentSize(CCSize(width, height));
	box->ignoreAnchorPointForPosition(false);
	box->setAnchorPoint(Vec2(0.5f, 0.5f));

	auto plate = Sprite::create(path(buttonSpriteKey(variant)).c_str());
	if (plate && plate->getContentSize().width > 0)
	{
		plate->setScaleX(width / plate->getContentSize().width);
		plate->setScaleY(height / plate->getContentSize().height);
		plate->setPosition(Vec2(width * 0.5f, height * 0.5f));
		if (state == 1)
			plate->setColor(ccc3(205, 190, 175));
		else if (state == 2)
		{
			plate->setColor(ccc3(120, 120, 120));
			plate->setOpacity(150);
			textCol = ccc3(145, 145, 145);
		}
		box->addChild(plate, 0);
	}
	else
	{
		ccColor4B fill = ccc4(28, 28, 36, 238);
		ccColor4B border = kColorGoldRim;
		if (state == 2) textCol = ccc3(140, 140, 140);
		auto fb = LayerColor::create(fill, width, height);
		fb->setPosition(Vec2(0, 0));
		box->addChild(fb, 0);
		auto t = LayerColor::create(border, width, 1.0f); t->setPosition(Vec2(0, height - 1.0f)); box->addChild(t, 1);
		auto b = LayerColor::create(border, width, 1.0f); b->setPosition(Vec2(0, 0)); box->addChild(b, 1);
	}

	const char *font = fontPath ? fontPath : kFont;
	auto lbl = CCLabelBMFont::create(caption, font);
	lbl->setColor(textCol);
	const float innerW = (variant == ButtonVariant::Icon) ? (width * 0.62f) : (width * 0.72f);
	const float targetScale = MIN(textScale(font, type::Button), MIN((height * 0.62f) / MAX(1.0f, lbl->getContentSize().height),
																	innerW / MAX(1.0f, lbl->getContentSize().width)));
	lbl->setScale(targetScale);
	lbl->setPosition(Vec2(width * 0.5f, height * 0.5f + 0.5f));
	box->addChild(lbl, 2);
	return box;
}

static inline MenuItemSprite *makeButton(const char *caption, ButtonVariant variant, float width, float height,
										 Ref *target, SEL_MenuHandler selector, const char *fontPath = nullptr)
{
	auto norm = makeButtonFace(caption, variant, width, height, 0, fontPath);
	auto sel = makeButtonFace(caption, variant, width, height, 1, fontPath);
	auto dis = makeButtonFace(caption, variant, width, height, 2, fontPath);
	return MenuItemSprite::create(norm, sel, dis, target, selector);
}

/** Shared confirmation modal (used identically by PauseLayer and GameOver). */
static inline Layer *createConfirmDialog(const char *line1Text, const char *line2Text,
										 Ref *target, SEL_MenuHandler onYes, SEL_MenuHandler onNo)
{
	playUiSfx(UiSfx::PopupOpen);
	auto layer = Layer::create();
	const float cx = winSize.width * 0.5f;
	const float cy = winSize.height * 0.5f;
	const float txtScale = 0.27f * K;

	auto dim = LayerColor::create(ccc4(0, 0, 0, 145), winSize.width, winSize.height);
	layer->addChild(dim, 0);

	auto bg = panelSized(300.0f, 128.0f);
	if (bg)
	{
		bg->setPosition(Vec2(cx, cy));
		layer->addChild(bg, 1);
	}

	auto l1 = CCLabelBMFont::create(line1Text, kFont);
	l1->setColor(kColorText);
	l1->setScale(textScale(kFont, type::Title));
	l1->setPosition(Vec2(cx, cy + 34.0f));
	layer->addChild(l1, 2);

	auto l2 = CCLabelBMFont::create(line2Text, kFont);
	l2->setColor(kColorWarmGold);
	l2->setScale(textScale(kFont, type::Body));
	l2->setPosition(Vec2(cx, cy + 12.0f));
	layer->addChild(l2, 2);

	auto yesBtn = makeButton("Yes", ButtonVariant::Primary, 100.0f, 26.0f, target, onYes);
	yesBtn->setPosition(Vec2(cx - 58.0f, cy - 26.0f));

	auto noBtn = makeButton("No", ButtonVariant::Tertiary, 100.0f, 26.0f, target, onNo);
	noBtn->setPosition(Vec2(cx + 58.0f, cy - 26.0f));

	auto blocker = MenuItem::create();
	blocker->setContentSize(winSize);
	blocker->setPosition(Vec2(cx, cy));

	auto confirmMenu = Menu::create(yesBtn, noBtn, blocker, nullptr);
	confirmMenu->setPosition(Vec2(0, 0));
	confirmMenu->setTouchPriority(kCCMenuHandlerPriority - 20);
	layer->addChild(confirmMenu, 2);
	return layer;
}

/**
 * Re-register Kenshin frames (pause, confirm dialogs, gear shop, result) with the new art,
 * same names and sizes (tools/nswos_overrides.py). addSpriteFrame replaces an existing entry,
 * so call this after the Kenshin atlases are loaded (it is cheap and idempotent).
 */
static inline void overrideFrames()
{
	auto cache = SpriteFrameCache::sharedSpriteFrameCache();
	for (auto name : NswosFrames::kNames)
	{
		auto tex = TextureCache::sharedTextureCache()->addImage(format("UI/NSWOS/frames/{}.png", name).c_str());
		if (!tex)
			continue;
		auto size = tex->getContentSize();
		cache->addSpriteFrame(SpriteFrame::createWithTexture(tex, CCRect(0, 0, size.width, size.height)),
							  format("{}.png", name).c_str());
	}
}
} // namespace nswos
