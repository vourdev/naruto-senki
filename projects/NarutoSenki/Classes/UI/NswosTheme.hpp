#pragma once
#include "Defines.h"
#include "UI/NswosAssets.h"
#include "UI/NswosFrames.h"
#include "Utils/CCActionExtensions.hpp"

// NSWOS front-end theme (title, main menu, options, credits).
//
// NSWOS lays its UI out on a 640x352 design; BlackSoul uses 570x320 (fixed height), so every
// NSWOS coordinate is multiplied by K. Art lives in Resources/UI/NSWOS/<key>.png and is
// produced by tools/build_nswos_ui.py, which also writes the stored/raw ratio of each asset
// to UI/NswosAssets.h. Call sites only state the scale NSWOS uses (scale("menu/menu_bg", 0.40)).
// Lua mirror: lua/ui/nswos.lua.
namespace nswos
{
static constexpr float K = NswosAssets::K;

// Colours sampled from the NSWOS art.
static const ccColor3B kChrome = {253, 253, 253};
static const ccColor3B kGold = {192, 139, 86};
static const ccColor3B kCrimson = {208, 80, 48};
static const ccColor4B kDim = {0, 0, 0, 150};

static constexpr const char *kFont = "Fonts/nswos_1.fnt";

/** NSWOS design units -> BlackSoul design units. */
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

/** Runtime scale that draws `key` at the size NSWOS draws its source art at `nswosScale`. */
static inline float scale(const string &key, float nswosScale) { return nswosScale * K / ratio(key); }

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

/** Black and white fog bands drifting across the screen (NSWOS main menu, 130 s each way). */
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
 * Menu item from NSWOS art. The sprites keep their own size and the item carries the scale,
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

/** NSWOS text button: smoke strip with a brush caption, `width` x `height` design units. */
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

/** Gold leaf back button (NSWOS credits/select), top-left. */
static inline Menu *backButton(Ref *target, SEL_MenuHandler selector)
{
	auto item = imageItem("menu/back_btn", "menu/back_btn", 0.12f, target, selector);
	auto menu = Menu::create(item, nullptr);
	menu->setPosition(Vec2(u(24), winSize.height - u(18)));
	return menu;
}
/**
 * Re-register BlackSoul frames (pause, confirm dialogs, gear shop, result) with their NSWOS art,
 * same names and sizes (tools/nswos_overrides.py). addSpriteFrame replaces an existing entry,
 * so call this after the BlackSoul atlases are loaded (it is cheap and idempotent).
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
