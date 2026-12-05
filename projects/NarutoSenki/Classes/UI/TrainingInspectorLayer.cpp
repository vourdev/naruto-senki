#include "TrainingInspectorLayer.h"
#include "UI/NswosTheme.hpp"
#include "GameLayer.h"
#include "HudLayer.h"
#include "Core/Hero.hpp"
#include "Data/CharacterRegistry.h"
#include "Data/UnitDefines.h"
#include "SimpleAudioEngine.h"
#include <algorithm>
#include "Data/CharacterDisplayMeta.h"

namespace
{
	string upperCopy(string text)
	{
		for (auto &ch : text)
			ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
		return text;
	}

	// "UZUMAKI NARUTO" -> "NARUTO": the grid only has room for the given name
	string shortDisplayName(const string &hero)
	{
		string full = CharacterDisplayMeta::getBaseDisplayName(hero);
		if (full.empty())
			full = upperCopy(hero);
		const auto pos = full.find_last_of(' ');
		return (pos == string::npos || pos + 1 >= full.size()) ? full : full.substr(pos + 1);
	}

	string fullDisplayName(const string &hero)
	{
		string full = CharacterDisplayMeta::getBaseDisplayName(hero);
		return full.empty() ? upperCopy(hero) : full;
	}

	void fitLabel(CCLabelBMFont *label, float size, float maxWidth)
	{
		const float w = label->getContentSize().width;
		const float base = nswos::textScale(nswos::kFont, size);
		label->setScale(w > 0.0f ? std::min(base, maxWidth / w) : base);
	}

	// Layout of the picker inside the 454 x 282 dialog (design units)
	constexpr float kPreviewL = 14.0f, kPreviewW = 166.0f;
	constexpr float kGridL = 216.0f, kGridR = 412.0f; // centred in the right pane (divider x 178, border x 450)
	// 3 rows spread evenly between the header rule (y 249 of the 282 dialog) and the page row (y 20):
	// first diamond top clears the rule, last name label clears the "< n / m >" row
	constexpr float kGridTop = 208.0f, kGridStepY = 67.0f;
	constexpr float kPageRowY = 20.0f;
	constexpr float kCellIcon = 50.0f;
} // namespace

using namespace CocosDenshion;

struct GearInfo
{
	const char *title;
	bool isActive;
	uint32_t cost;
	const char *desc;
};

static const GearInfo kGearsInfo[15] = {
	{ "SWIFT NINJA SHOES", true, 500, "Raises movement speed for 8 seconds and shakes off slows." },
	{ "CHAKRA WRISTGUARD", false, 1000, "Increases the character's bonus Chakra gain by 25%." },
	{ "CHAKRA SHURIKEN", false, 1000, "Each enemy hit grants 18% Chakra bonus [Effective against Guardian Ninja]." },
	{ "BLADE TRAP", true, 500, "Deploys a kunai trap. When triggered, it knocks down enemies and deals damage." },
	{ "SECRET SOLDIER PILL", false, 1000, "Normal attacks pierce enemy DEF and deal 160 bonus damage." },
	{ "NINJUTSU COMPENDIUM", false, 1000, "Reduces normal skill cooldown and increases crit rate and crit damage for all attacks." },
	{ "SUBSTITUTION LOG", true, 500, "Instantly recovers from hitstun and enters stealth for 1.5 seconds." },
	{ "SPECIAL RICE BALL", false, 1000, "Increases HP restored when using ramen by 3000." },
	{ "CHAINED NINJA ARMOR", false, 1000, "Increases max HP by 6000 and reduces damage taken by 25%." },
	{ "AKATSUKI CLOAK", false, 500, "Increases max HP by 4000 and increases ramen HP recovery." },
	{ "FLYING RAIJIN KUNAI", false, 1000, "Grants +40 movement speed and +120 normal attack damage." },
	{ "SAGE SCROLL", false, 1000, "Grants +200 damage to skills 1-3 and +15% Chakra gain." },
	{ "FLYING RAIJIN SEAL", true, 500, "Flickers forward a medium distance, invincible on the way, and cuts 5s off the skill closest to ready." },
	{ "VENOM GOURD", false, 1000, "Enemies you hit, and enemies hitting you, gain Chakra worth 33% less of the damage." },
	{ "YOUTH BODYSUIT", false, 1000, "Increases normal attack speed by 30% and grants +40 movement speed." }
};

TrainingInspectorLayer::TrainingInspectorLayer()
{
}

TrainingInspectorLayer::~TrainingInspectorLayer()
{
	if (getGameLayer())
	{
		getGameLayer()->_isGear = false;
	}
}

TrainingInspectorLayer *TrainingInspectorLayer::create(RenderTexture *snapshoot)
{
	TrainingInspectorLayer *layer = new TrainingInspectorLayer();
	if (layer && layer->init(snapshoot))
	{
		layer->autorelease();
		return layer;
	}
	CC_SAFE_DELETE(layer);
	return nullptr;
}

CharacterBase *TrainingInspectorLayer::getTarget()
{
	auto gameLayer = getGameLayer();
	if (!gameLayer)
		return nullptr;

	// Training tools act on the user's own character only (never on the COM dummy):
	// level, HP, gears, kill/respawn and gold all belong to the player instance.
	return gameLayer->currentPlayer;
}

bool TrainingInspectorLayer::init(RenderTexture *snapshoot)
{
	if (!Layer::init())
		return false;

	SimpleAudioEngine::sharedEngine()->stopAllEffects();
	nswos::playUiSfx(nswos::UiSfx::PopupOpen);

	// Preload all 15 gear frames into sprite frame cache if needed (prefer NSWOS smallgear art)
	for (int g = 0; g < kTotalGears; ++g)
	{
		if (!getSpriteFrame("gear_{:02d}.png", g))
		{
			const string nswosPath = format("UI/NSWOS/hud/smallgear_{:02d}.png", g);
			if (FileUtils::sharedFileUtils()->isFileExist(nswosPath))
				addSingleSprite(nswosPath, format("gear_{:02d}.png", g));
			else if (FileUtils::sharedFileUtils()->isFileExist(format("Gears/gear_{:02d}.png", g)))
				addSingleSprite(format("Gears/gear_{:02d}.png", g), format("gear_{:02d}.png", g));
		}
	}

	// Snapshot background
	if (snapshoot && snapshoot->getSprite())
	{
		Texture2D *bgTexture = snapshoot->getSprite()->getTexture();
		Sprite *bg = Sprite::createWithTexture(bgTexture);
		bg->setAnchorPoint(Vec2(0, 0));
		bg->setFlipY(true);
		addChild(bg, 0);
	}

	// Dark semi-transparent dim over full screen
	LayerColor *blend = LayerColor::create(ccc4(0, 0, 0, 185), winSize.width, winSize.height);
	addChild(blend, 1);

	setupUI();

	scheduleUpdate();
	setKeypadEnabled(true);

	return true;
}

void TrainingInspectorLayer::setupUI()
{
	_dialogW = 454.0f;
	_dialogH = 282.0f;
	_dialogX = (winSize.width - _dialogW) * 0.5f;
	_dialogY = (winSize.height - _dialogH) * 0.5f;

	_dialogNode = Node::create();
	_dialogNode->setPosition(Vec2(_dialogX, _dialogY));
	addChild(_dialogNode, 10);

	constexpr const char *kUiFont = nswos::kFont;

	// ChatGPT 1-theme NSWOS dark charcoal/crimson/antique-gold panel
	Sprite *panelBg = Sprite::create(nswos::path("training/panel_bg").c_str());
	if (panelBg && panelBg->getContentSize().width > 0)
	{
		panelBg->setAnchorPoint(Vec2(0, 0));
		panelBg->setPosition(Vec2(0, 0));
		panelBg->setScaleX(_dialogW / panelBg->getContentSize().width);
		panelBg->setScaleY(_dialogH / panelBg->getContentSize().height);
		_dialogNode->addChild(panelBg, 0);
	}
	else
	{
		LayerColor *fallback = LayerColor::create(ccc4(20, 20, 26, 248), _dialogW, _dialogH);
		_dialogNode->addChild(fallback, 0);
	}

	auto header = CCLabelBMFont::create("TRAINING", nswos::kFont);
	header->setScale(nswos::textScale(nswos::kFont, nswos::type::Heading));
	header->setColor(ccc3(244, 236, 218));
	header->setAnchorPoint(Vec2(0, 0.5f));
	header->setPosition(Vec2(14.0f, _dialogH - 17.0f));
	_dialogNode->addChild(header, 5);

	_switchComItem = nswos::makeButton("SWITCH COM", nswos::ButtonVariant::Secondary, 86.0f, 19.0f,
									   this, menu_selector(TrainingInspectorLayer::onSwitchComClicked));
	if (_switchComItem)
		_switchComItem->setPosition(Vec2(138.0f, _dialogH - 17.0f));

	_comNameLabel = CCLabelBMFont::create("COM: NARUTO", kUiFont);
	_comNameLabel->setScale(nswos::textScale(kUiFont, 8.5f));
	_comNameLabel->setColor(ccc3(240, 212, 130));
	_comNameLabel->setAnchorPoint(Vec2(0, 0.5f));
	_comNameLabel->setPosition(Vec2(188.0f, _dialogH - 17.0f));
	_dialogNode->addChild(_comNameLabel, 50);

	// Crisp NSWOS 'X' icon close button top-right inside header bar
	auto closeItem = nswos::makeButton("X", nswos::ButtonVariant::Icon, 20.0f, 18.0f,
									   this, menu_selector(TrainingInspectorLayer::onCloseClicked));
	if (closeItem)
		closeItem->setPosition(Vec2(_dialogW - 18.0f, _dialogH - 17.0f));

	CCArray *topItems = CCArray::create();
	if (_switchComItem)
		topItems->addObject(_switchComItem);
	if (closeItem)
		topItems->addObject(closeItem);
	_topMenu = Menu::createWithArray(topItems);
	_topMenu->setPosition(Vec2(0, 0));
	_dialogNode->addChild(_topMenu, 50);

	// ==================== LEFT PANEL: TARGET (DUMMY) INSPECTOR ====================
	auto target = getTarget();
	string targetName = target ? target->getName() : "Naruto";

	// Avatar sprite resolution (NSWOS UI first, legacy fallbacks if present)
	const string nswosSlain = format("UI/NSWOS/hero/slain/{}.png", targetName);
	if (FileUtils::sharedFileUtils()->isFileExist(nswosSlain))
		_targetAvatar = Sprite::create(nswosSlain.c_str());
	if (!_targetAvatar)
	{
		const string nswosSmall = format("UI/NSWOS/result/small/{}.png", targetName);
		if (FileUtils::sharedFileUtils()->isFileExist(nswosSmall))
			_targetAvatar = Sprite::create(nswosSmall.c_str());
	}
	if (!_targetAvatar)
		_targetAvatar = Sprite::createWithSpriteFrameName(format("{}_avatar.png", targetName).c_str());
	if (!_targetAvatar)
		_targetAvatar = Sprite::createWithSpriteFrameName(format("{}_avator.png", targetName).c_str());
	if (!_targetAvatar)
		_targetAvatar = Sprite::createWithSpriteFrameName(format("{}_rp.png", targetName).c_str());
	if (!_targetAvatar)
		_targetAvatar = Sprite::create(format("Report/{}_rp.png", targetName).c_str());
	if (!_targetAvatar)
		_targetAvatar = Sprite::create(format("UI/{}_avatar.png", targetName).c_str());
	if (!_targetAvatar)
		_targetAvatar = Sprite::create(format("UI/{}_avator.png", targetName).c_str());
	if (!_targetAvatar)
		_targetAvatar = Sprite::createWithSpriteFrameName("Naruto_avatar.png");
	if (!_targetAvatar)
		_targetAvatar = Sprite::create("UI/NSWOS/hero/slain/Naruto.png");

	if (_targetAvatar)
	{
		float maxDim = std::max(_targetAvatar->getContentSize().width, _targetAvatar->getContentSize().height);
		if (maxDim > 0.0f)
			_targetAvatar->setScale(52.0f / maxDim);
		_targetAvatar->setPosition(Vec2(37.0f, 204.0f));
		_dialogNode->addChild(_targetAvatar, 5);
	}

	// Target Name (clean NSWOS serif, clamped cleanly inside left column [10..172])
	string displayName = targetName;
	for (auto &c : displayName) c = toupper(c);
	_targetNameLabel = CCLabelBMFont::create(displayName.c_str(), kUiFont);
	float nameMaxW = 94.0f;
	float nameW = _targetNameLabel->getContentSize().width;
	_targetNameLabel->setScale(nameW > 0.0f ? std::min(nswos::textScale(kUiFont, 10.0f), nameMaxW / nameW) : nswos::textScale(kUiFont, 10.0f));
	_targetNameLabel->setColor(ccc3(244, 240, 230));
	_targetNameLabel->setAnchorPoint(Vec2(0, 0.5f));
	_targetNameLabel->setPosition(Vec2(70.0f, 222.0f));
	_dialogNode->addChild(_targetNameLabel, 5);

	// Target Status: "PLAYER ALIVE" / "RESPAWN IN XS"
	_targetStatusLabel = CCLabelBMFont::create("PLAYER ALIVE", kUiFont);
	_targetStatusLabel->setScale(nswos::textScale(nswos::kFont, 8.5f));
	_targetStatusLabel->setColor(ccc3(115, 220, 145));
	_targetStatusLabel->setAnchorPoint(Vec2(0, 0.5f));
	_targetStatusLabel->setPosition(Vec2(70.0f, 204.0f));
	_dialogNode->addChild(_targetStatusLabel, 5);

	// Target Level: "LV 6"
	_targetLvLabel = CCLabelBMFont::create("LV 6", kUiFont);
	_targetLvLabel->setScale(nswos::textScale(nswos::kFont, 9.5f));
	_targetLvLabel->setColor(ccc3(240, 212, 130));
	_targetLvLabel->setAnchorPoint(Vec2(0, 0.5f));
	_targetLvLabel->setPosition(Vec2(70.0f, 185.0f));
	_dialogNode->addChild(_targetLvLabel, 5);

	// 6 small antique-gold pips next to LV
	_targetLvStarsNode = Node::create();
	_targetLvStarsNode->setPosition(Vec2(102.0f, 181.5f));
	_dialogNode->addChild(_targetLvStarsNode, 5);

	// Realtime HP Bar (Width 154px, Height 18px, crisp gold border)
	float hpBarW = 154.0f;
	float hpBarH = 18.0f;
	float hpBarX = 11.0f;
	float hpBarY = 142.0f;

	_hpBarBg = LayerColor::create(ccc4(14, 15, 20, 255), hpBarW, hpBarH);
	_hpBarBg->setPosition(Vec2(hpBarX, hpBarY));
	_dialogNode->addChild(_hpBarBg, 4);

	_hpBarFill = LayerColor::create(ccc4(65, 185, 95, 255), hpBarW, hpBarH);
	_hpBarFill->setPosition(Vec2(hpBarX, hpBarY));
	_dialogNode->addChild(_hpBarFill, 5);

	ccColor4B hpBorderCol = ccc4(185, 152, 88, 200);
	LayerColor *hpBorderTop = LayerColor::create(hpBorderCol, hpBarW, 1.0f);
	hpBorderTop->setPosition(Vec2(hpBarX, hpBarY + hpBarH - 1.0f));
	_dialogNode->addChild(hpBorderTop, 6);
	LayerColor *hpBorderBot = LayerColor::create(hpBorderCol, hpBarW, 1.0f);
	hpBorderBot->setPosition(Vec2(hpBarX, hpBarY));
	_dialogNode->addChild(hpBorderBot, 6);
	LayerColor *hpBorderL = LayerColor::create(hpBorderCol, 1.0f, hpBarH);
	hpBorderL->setPosition(Vec2(hpBarX, hpBarY));
	_dialogNode->addChild(hpBorderL, 6);
	LayerColor *hpBorderR = LayerColor::create(hpBorderCol, 1.0f, hpBarH);
	hpBorderR->setPosition(Vec2(hpBarX + hpBarW - 1.0f, hpBarY));
	_dialogNode->addChild(hpBorderR, 6);

	// Centered HP text
	_hpBarText = CCLabelBMFont::create("HP 15500 / 15500", kUiFont);
	_hpBarText->setScale(nswos::textScale(nswos::kFont, 9.0f));
	_hpBarText->setColor(ccc3(250, 248, 242));
	_hpBarText->setAnchorPoint(Vec2(0.5f, 0.5f));
	_hpBarText->setPosition(Vec2(hpBarX + hpBarW * 0.5f, hpBarY + hpBarH * 0.5f));
	_dialogNode->addChild(_hpBarText, 7);

	// Target Gears Header
	_gearCountLabel = CCLabelBMFont::create("GEAR 0/3", kUiFont);
	_gearCountLabel->setScale(nswos::textScale(nswos::kFont, 8.5f));
	_gearCountLabel->setColor(ccc3(235, 230, 215));
	_gearCountLabel->setAnchorPoint(Vec2(0, 0.5f));
	_gearCountLabel->setPosition(Vec2(11.0f, 126.0f));
	_dialogNode->addChild(_gearCountLabel, 5);

	_tapToRemoveLabel = CCLabelBMFont::create("DOUBLE TAP TO REMOVE", kUiFont);
	_tapToRemoveLabel->setScale(nswos::textScale(nswos::kFont, 7.0f));
	_tapToRemoveLabel->setColor(ccc3(185, 175, 155));
	_tapToRemoveLabel->setAnchorPoint(Vec2(1, 0.5f));
	_tapToRemoveLabel->setPosition(Vec2(165.0f, 126.0f));
	_dialogNode->addChild(_tapToRemoveLabel, 5);

	// Target 3 Gear Slots (Width 44px, Height 42px each)
	float slotY = 74.0f;
	for (int i = 0; i < 3; ++i)
	{
		float slotX = 13.0f + i * 52.0f;
		_gearSlots[i] = Sprite::create("UI/Training/gearbg.png");
		if (!_gearSlots[i])
			_gearSlots[i] = Sprite::create("UI/gearbg.png");

		if (_gearSlots[i])
		{
			_gearSlots[i]->setScaleX(44.0f / _gearSlots[i]->getContentSize().width);
			_gearSlots[i]->setScaleY(42.0f / _gearSlots[i]->getContentSize().height);
			_gearSlots[i]->setAnchorPoint(Vec2(0, 0));
			_gearSlots[i]->setPosition(Vec2(slotX, slotY));
			_dialogNode->addChild(_gearSlots[i], 5);
		}

		_gearIcons[i] = Sprite::create();
		_gearIcons[i]->setPosition(Vec2(slotX + 22.0f, slotY + 21.0f));
		_gearIcons[i]->setVisible(false);
		_dialogNode->addChild(_gearIcons[i], 6);

		// Glowing antique-gold border on equipped slot
		_gearBorders[i] = Sprite::create("UI/Training/gear_border_orange.png");
		if (_gearBorders[i])
		{
			_gearBorders[i]->setScaleX(44.0f / _gearBorders[i]->getContentSize().width);
			_gearBorders[i]->setScaleY(42.0f / _gearBorders[i]->getContentSize().height);
			_gearBorders[i]->setPosition(Vec2(slotX + 22.0f, slotY + 21.0f));
			_gearBorders[i]->setVisible(false);
			_dialogNode->addChild(_gearBorders[i], 7);
		}

		_slotRects[i] = Rect(_dialogX + slotX, _dialogY + slotY, 44.0f, 42.0f);
	}

	// Standardized NSWOS action buttons
	_maxLvItem = nswos::makeButton("MAX LV", nswos::ButtonVariant::Secondary, 74.0f, 22.0f,
								   this, menu_selector(TrainingInspectorLayer::onMaxLvClicked));
	_maxLvItem->setPosition(Vec2(48.0f, 52.0f));

	_fullHpItem = nswos::makeButton("FULL HP", nswos::ButtonVariant::Secondary, 74.0f, 22.0f,
									this, menu_selector(TrainingInspectorLayer::onFullHpClicked));
	_fullHpItem->setPosition(Vec2(128.0f, 52.0f));

	bool isAlive = (target && target->getState() != State::DEAD);
	_wasTargetAlive = isAlive;
	const nswos::ButtonVariant krVariant = isAlive ? nswos::ButtonVariant::Danger : nswos::ButtonVariant::Primary;
	const char *krTitle = isAlive ? "KILL" : "RESPAWN";
	_killItem = nswos::makeButton(krTitle, krVariant, 154.0f, 24.0f,
								  this, menu_selector(TrainingInspectorLayer::onKillOrRespawnClicked));
	layoutKillButton();

	_actionMenu = Menu::create(_maxLvItem, _fullHpItem, _killItem, nullptr);
	_actionMenu->setPosition(Vec2(0, 0));
	_dialogNode->addChild(_actionMenu, 20);

	// ==================== RIGHT PANEL: 15 GEAR GRID (right of divider at x=178.2) ====================
	float gridStartX = 191.0f;
	float gridStartY = 195.0f;
	float stepX = 50.0f;
	float stepY = 47.0f;

	for (int i = 0; i < kTotalGears; ++i)
	{
		int row = i / 5;
		int col = i % 5;
		float cx = gridStartX + col * stepX;
		float cy = gridStartY - row * stepY;

		_gridBgs[i] = Sprite::create("UI/Training/gearbg.png");
		if (!_gridBgs[i])
			_gridBgs[i] = Sprite::create("UI/gearbg.png");

		if (_gridBgs[i])
		{
			_gridBgs[i]->setScaleX(44.0f / _gridBgs[i]->getContentSize().width);
			_gridBgs[i]->setScaleY(42.0f / _gridBgs[i]->getContentSize().height);
			_gridBgs[i]->setAnchorPoint(Vec2(0, 0));
			_gridBgs[i]->setPosition(Vec2(cx, cy));
			_dialogNode->addChild(_gridBgs[i], 5);
		}

		_gridIcons[i] = Sprite::createWithSpriteFrameName(format("gear_{:02d}.png", i).c_str());
		if (_gridIcons[i])
		{
			const CCSize sz = _gridIcons[i]->getContentSize();
			const float fit = (sz.width > 0.0f && sz.height > 0.0f) ? MIN(36.0f / sz.width, 34.0f / sz.height) : 0.85f;
			_gridIcons[i]->setScale(fit);
			_gridIcons[i]->setPosition(Vec2(cx + 22.0f, cy + 21.0f));
			_dialogNode->addChild(_gridIcons[i], 6);
		}

		// Glowing antique-gold frame on equipped gear
		_gridEquippedBorders[i] = Sprite::create("UI/Training/gear_border_orange.png");
		if (_gridEquippedBorders[i])
		{
			_gridEquippedBorders[i]->setScaleX(44.0f / _gridEquippedBorders[i]->getContentSize().width);
			_gridEquippedBorders[i]->setScaleY(42.0f / _gridEquippedBorders[i]->getContentSize().height);
			_gridEquippedBorders[i]->setPosition(Vec2(cx + 22.0f, cy + 21.0f));
			_gridEquippedBorders[i]->setVisible(false);
			_dialogNode->addChild(_gridEquippedBorders[i], 7);
		}

		_gridRects[i] = Rect(_dialogX + cx, _dialogY + cy, 44.0f, 42.0f);
	}

	// Selection Box (Glowing crimson-and-gold reticle)
	_selectionBox = Sprite::create("UI/Training/gear_border_selected.png");
	if (!_selectionBox)
		_selectionBox = Sprite::create("UI/Training/gear_border_orange.png");
	if (_selectionBox)
	{
		_selectionBox->setScaleX(46.0f / _selectionBox->getContentSize().width);
		_selectionBox->setScaleY(44.0f / _selectionBox->getContentSize().height);
		_dialogNode->addChild(_selectionBox, 9);
	}

	// ==================== DETAIL PANEL (BOTTOM RIGHT) ====================
	_gearTitleLabel = CCLabelBMFont::create("SMOKE BOMB", kUiFont);
	_gearTitleLabel->setScale(nswos::textScale(nswos::kFont, 11.0f));
	_gearTitleLabel->setColor(ccc3(242, 212, 120));
	_gearTitleLabel->setAnchorPoint(Vec2(0, 0.5f));
	_gearTitleLabel->setPosition(Vec2(191.0f, 75.0f));
	_dialogNode->addChild(_gearTitleLabel, 10);

	_gearTagLabel = CCLabelBMFont::create("ACTIVE", kUiFont);
	_gearTagLabel->setScale(nswos::textScale(nswos::kFont, 9.0f));
	_gearTagLabel->setColor(ccc3(110, 205, 232));
	_gearTagLabel->setAnchorPoint(Vec2(1, 0.5f));
	_gearTagLabel->setPosition(Vec2(435.0f, 75.0f));
	_dialogNode->addChild(_gearTagLabel, 10);

	// Crisp NSWOS serif description text wrapped cleanly to right panel width
	const float descScale = nswos::textScale(nswos::kFontSerif, 10.5f);
	_gearDescLabel = CCLabelBMFont::create("", nswos::kFontSerif, 244.0f, kCCTextAlignmentLeft);
	_gearDescLabel->setScale(descScale);
	_gearDescLabel->setColor(ccc3(226, 224, 218));
	_gearDescLabel->setAnchorPoint(Vec2(0, 1.0f));
	_gearDescLabel->setPosition(Vec2(191.0f, 63.0f));
	_dialogNode->addChild(_gearDescLabel, 10);

	// Player gold (top-right inside header bar) and transient purchase feedback
	_goldLabel = CCLabelBMFont::create("GOLD: 0", kUiFont);
	_goldLabel->setScale(nswos::textScale(nswos::kFont, 10.5f));
	_goldLabel->setColor(ccc3(240, 205, 110));
	_goldLabel->setAnchorPoint(Vec2(1, 0.5f));
	_goldLabel->setPosition(Vec2(_dialogW - 36.0f, _dialogH - 17.0f));
	_dialogNode->addChild(_goldLabel, 60);

	_feedbackLabel = CCLabelBMFont::create("", kUiFont);
	_feedbackLabel->setScale(nswos::textScale(nswos::kFont, 9.0f));
	_feedbackLabel->setAnchorPoint(Vec2(1, 0.5f));
	_feedbackLabel->setPosition(Vec2(435.0f, 92.0f));
	_feedbackLabel->setOpacity(0);
	_dialogNode->addChild(_feedbackLabel, 60);

	// Initial render
	updateComStatusLabel();
	updateTargetUI();
	updateGearGridUI();
	updateSelectedGearDetail();
}

void TrainingInspectorLayer::onEnter()
{
	Layer::onEnter();
	Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -500, false);
}

void TrainingInspectorLayer::onExit()
{
	Layer::onExit();
	Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
}

void TrainingInspectorLayer::update(float dt)
{
	updateTargetUI();
}

void TrainingInspectorLayer::updateTargetUI()
{
	auto target = getTarget();
	if (!target)
		return;

	bool isAlive = (target->getState() != State::DEAD);

	if (_goldLabel)
		_goldLabel->setString(format("GOLD: {}", target->getCoin()).c_str());

	if (isAlive)
	{
		_targetStatusLabel->setString("PLAYER ALIVE");
		_targetStatusLabel->setColor(ccc3(118, 224, 40));
	}
	else
	{
		int timer = target->getRebornTime();
		_targetStatusLabel->setString(format("RESPAWN IN {}S", timer > 0 ? timer : 2).c_str());
		_targetStatusLabel->setColor(ccc3(230, 60, 60));
	}

	if (_killItem && _wasTargetAlive != isAlive)
	{
		_wasTargetAlive = isAlive;
		const nswos::ButtonVariant krVariant = isAlive ? nswos::ButtonVariant::Danger : nswos::ButtonVariant::Primary;
		const char *krTitle = isAlive ? "KILL" : "RESPAWN";
		_killItem->setNormalImage(nswos::makeButtonFace(krTitle, krVariant, 154.0f, 24.0f, 0));
		_killItem->setSelectedImage(nswos::makeButtonFace(krTitle, krVariant, 154.0f, 24.0f, 1));
		layoutKillButton();
	}

	uint32_t lv = target->getLV();
	_targetLvLabel->setString(format("LV {}", lv).c_str());

	// Update level star/square pips
	if (_targetLvStarsNode)
	{
		_targetLvStarsNode->removeAllChildren();
		for (uint32_t i = 0; i < lv && i < 6; ++i)
		{
			LayerColor *pip = LayerColor::create(ccc4(245, 140, 20, 255), 7.0f, 7.0f);
			pip->setPosition(Vec2(i * 8.5f, 0));
			_targetLvStarsNode->addChild(pip);
		}
	}

	// Update HP bar
	uint32_t currHP = target->getHP();
	uint32_t maxHP = target->getMaxHP();
	if (maxHP == 0) maxHP = 15500;
	float pct = clampf((float)currHP / (float)maxHP, 0.0f, 1.0f);
	_hpBarFill->setContentSize(CCSize(154.0f * pct, 18.0f));
	_hpBarText->setString(format("HP {} / {}", currHP, maxHP).c_str());

	// Update Target Gear Slots
	auto &gears = target->getGearArray();
	_gearCountLabel->setString(format("GEAR {}/3", gears.size()).c_str());

	for (int i = 0; i < 3; ++i)
	{
		if (i < (int)gears.size())
		{
			int gType = (int)gears[i];
			auto frame = getSpriteFrame("gear_{:02d}.png", gType);
			if (frame)
			{
				_gearIcons[i]->setDisplayFrame(frame);
				const CCSize sz = frame->getOriginalSizeInPixels();
				const float fit = (sz.width > 0.0f && sz.height > 0.0f) ? MIN(36.0f / sz.width, 34.0f / sz.height) : 0.85f;
				_gearIcons[i]->setScale(fit);
				_gearIcons[i]->setVisible(true);
			}
			if (_gearBorders[i])
			{
				_gearBorders[i]->setVisible(true);
			}
		}
		else
		{
			_gearIcons[i]->setVisible(false);
			if (_gearBorders[i])
			{
				_gearBorders[i]->setVisible(false);
			}
		}
	}
}

void TrainingInspectorLayer::updateGearGridUI()
{
	auto target = getTarget();
	static const std::vector<GearType> s_emptyGears;
	const auto &targetGears = target ? target->getGearArray() : s_emptyGears;

	for (int i = 0; i < kTotalGears; ++i)
	{
		bool owned = false;
		for (auto g : targetGears)
		{
			if ((int)g == i)
			{
				owned = true;
				break;
			}
		}
		if (_gridEquippedBorders[i])
		{
			_gridEquippedBorders[i]->setVisible(owned);
		}
	}

	// Position selection box over the selected gear
	int col = _selectedGearIndex % 5;
	int row = _selectedGearIndex / 5;
	float gridStartX = 191.0f;
	float gridStartY = 195.0f;
	float stepX = 50.0f;
	float stepY = 47.0f;

	if (_selectionBox)
	{
		_selectionBox->setPosition(Vec2(gridStartX + col * stepX + 22.0f, gridStartY - row * stepY + 21.0f));
	}
}

void TrainingInspectorLayer::updateSelectedGearDetail()
{
	if (_selectedGearIndex < 0 || _selectedGearIndex >= kTotalGears)
		return;

	const auto &info = kGearsInfo[_selectedGearIndex];
	bool isSupportedGear = _selectedGearIndex < static_cast<int>(GearType::None);

	_gearTitleLabel->setString(info.title);

	if (!isSupportedGear)
	{
		_gearTagLabel->setString("LOCKED");
		_gearTagLabel->setColor(ccc3(150, 150, 150));
	}
	else if (info.isActive)
	{
		_gearTagLabel->setString("ACTIVE");
		_gearTagLabel->setColor(ccc3(56, 192, 232)); // Bright cyan
	}
	else
	{
		_gearTagLabel->setString("PASSIVE");
		_gearTagLabel->setColor(ccc3(88, 216, 88)); // Light green
	}

	_gearDescLabel->setString(isSupportedGear ? info.desc : "This gear is not available in this build.");
}

void TrainingInspectorLayer::onMaxLvClicked(Ref *sender)
{
	nswos::playUiSfx(nswos::UiSfx::Confirm);

	auto target = getTarget();
	if (target)
	{
		target->setLV(6);
		target->setEXP(2500);
		target->setHPValue(target->getMaxHP());
		if (target->_hpBar)
		{
			auto frame = getSpriteFrame("hp_bottom6.png");
			if (frame)
				target->_hpBar->setBottomFrame(frame);
		}
		updateTargetUI();
	}
}

void TrainingInspectorLayer::onFullHpClicked(Ref *sender)
{
	nswos::playUiSfx(nswos::UiSfx::Confirm);

	auto target = getTarget();
	if (target)
	{
		target->setHPValue(target->getMaxHP());
		updateTargetUI();
	}
}

void TrainingInspectorLayer::onKillOrRespawnClicked(Ref *sender)
{
	auto target = getTarget();
	if (!target)
		return;

	if (target->getState() != State::DEAD)
	{
		nswos::playUiSfx(nswos::UiSfx::Confirm);
		target->dead();
		updateTargetUI();
	}
	else
	{
		nswos::playUiSfx(nswos::UiSfx::Confirm);
		target->unschedule(schedule_selector(Hero::reborn));
		target->reborn(0.0f);
		target->setHPValue(target->getMaxHP());
		target->idle();
		updateTargetUI();
	}
}

void TrainingInspectorLayer::onCloseClicked(Ref *sender)
{
	nswos::playUiSfx(nswos::UiSfx::PopupClose);

	if (getGameLayer() && getGameLayer()->getHudLayer())
	{
		getGameLayer()->getHudLayer()->updateGears();
	}

	Director::sharedDirector()->popScene();

	if (getGameLayer())
	{
		getGameLayer()->_isGear = false;
	}
}

void TrainingInspectorLayer::keyBackClicked()
{
	if (_comPickerOverlay)
	{
		onComPickerClose(nullptr);
		return;
	}
	onCloseClicked(nullptr);
}

void TrainingInspectorLayer::updateComStatusLabel()
{
	if (!_comNameLabel)
		return;
	auto *gl = getGameLayer();
	Hero *com = gl ? gl->getTrainingComHero() : nullptr;
	const string comName = com ? CharacterRegistry::getBaseCharacter(com->getName()) : HeroEnum::Naruto;
	string text = format("COM: {}", fullDisplayName(comName));
	_comNameLabel->setString(text.c_str());
	const float w = _comNameLabel->getContentSize().width;
	const float baseScale = nswos::textScale(nswos::kFont, 8.5f);
	_comNameLabel->setScale(w > 0.0f ? std::min(baseScale, 126.0f / w) : baseScale);
}

void TrainingInspectorLayer::onSwitchComClicked(Ref *sender)
{
	nswos::playUiSfx(nswos::UiSfx::PopupOpen);
	openComPicker();
}

void TrainingInspectorLayer::onComPickerClose(Ref *sender)
{
	nswos::playUiSfx(nswos::UiSfx::Cancel);
	closeComPicker();
}

void TrainingInspectorLayer::onComPickerPrev(Ref *sender)
{
	nswos::playUiSfx(nswos::UiSfx::Hover);
	_pickerPage = (_pickerPage - 1 + _pickerPageCount) % _pickerPageCount;
	populateComPickerPage();
}

void TrainingInspectorLayer::onComPickerNext(Ref *sender)
{
	nswos::playUiSfx(nswos::UiSfx::Hover);
	_pickerPage = (_pickerPage + 1) % _pickerPageCount;
	populateComPickerPage();
}


void TrainingInspectorLayer::openComPicker()
{
	if (_comPickerOverlay || !_dialogNode)
		return;

	if (_actionMenu)
		_actionMenu->setEnabled(false);
	if (_topMenu)
		_topMenu->setEnabled(false);

	_pickerPageCount = std::max(1, static_cast<int>((kHeroNum + kPickerPerPage - 1) / kPickerPerPage));

	auto *gl = getGameLayer();
	Hero *com = gl ? gl->getTrainingComHero() : nullptr;
	const string activeBase = com ? CharacterRegistry::getBaseCharacter(com->getName()) : HeroEnum::Naruto;
	_pickerPage = 0;
	for (size_t i = 0; i < kHeroNum; ++i)
	{
		if (activeBase == kHeroList[i])
		{
			_pickerPage = static_cast<int>(i / kPickerPerPage);
			break;
		}
	}

	_comPickerOverlay = Node::create();
	_dialogNode->addChild(_comPickerOverlay, 100);

	LayerColor *scrim = LayerColor::create(ccc4(8, 10, 14, 235), _dialogW, _dialogH);
	_comPickerOverlay->addChild(scrim, 0);

	// same charcoal / crimson / gold plate as the Training dialog itself (no stretched notif art)
	Sprite *panel = Sprite::create(nswos::path("training/panel_bg").c_str());
	if (panel && panel->getContentSize().width > 0)
	{
		panel->setAnchorPoint(Vec2(0, 0));
		panel->setScaleX(_dialogW / panel->getContentSize().width);
		panel->setScaleY(_dialogH / panel->getContentSize().height);
		_comPickerOverlay->addChild(panel, 1);
	}

	auto *title = CCLabelBMFont::create("SWITCH COM", nswos::kFont);
	title->setScale(nswos::textScale(nswos::kFont, nswos::type::Heading));
	title->setColor(ccc3(244, 236, 218));
	title->setAnchorPoint(Vec2(0, 0.5f));
	title->setPosition(Vec2(14.0f, _dialogH - 17.0f));
	_comPickerOverlay->addChild(title, 5);

	_pickerActiveComLabel = CCLabelBMFont::create(format("ACTIVE: {}", fullDisplayName(activeBase)).c_str(), nswos::kFont);
	fitLabel(_pickerActiveComLabel, 8.5f, 170.0f);
	_pickerActiveComLabel->setColor(ccc3(240, 212, 130));
	_pickerActiveComLabel->setAnchorPoint(Vec2(1, 0.5f));
	_pickerActiveComLabel->setPosition(Vec2(_dialogW - 36.0f, _dialogH - 17.0f));
	_comPickerOverlay->addChild(_pickerActiveComLabel, 5);

	if (auto *line = nswos::sprite("select/line", 0.3f))
	{
		line->setScaleX(line->getScaleX() * (_dialogW - 28.0f) / std::max(1.0f, line->getContentSize().width * line->getScaleX()));
		line->setPosition(Vec2(_dialogW * 0.5f, _dialogH - 33.0f));
		_comPickerOverlay->addChild(line, 4);
	}

	// --- left: full-body preview of the focused hero, NSWOS gold rings behind it ---
	const float previewCX = kPreviewL + kPreviewW * 0.5f;
	const float previewBot = 52.0f, previewTop = _dialogH - 38.0f;
	if (auto *ring = nswos::sprite("select/circle", 0.30f))
	{
		ring->setPosition(Vec2(previewCX, previewBot + 92.0f));
		ring->setOpacity(150);
		ring->runAction(RepeatForever::create(RotateBy::create(24.0f, 360.0f)));
		_comPickerOverlay->addChild(ring, 2);
	}
	auto *stencil = LayerColor::create(ccc4(255, 255, 255, 255), kPreviewW, previewTop - previewBot);
	stencil->setPosition(Vec2(kPreviewL, previewBot));
	auto *clipper = ClippingNode::create(stencil);
	_comPickerOverlay->addChild(clipper, 3);
	_pickerPreviewNode = Node::create();
	clipper->addChild(_pickerPreviewNode, 1);
	auto *fade = CCLayerGradient::create(ccc4(14, 10, 12, 245), ccc4(14, 10, 12, 0), Vec2(0, 1));
	fade->setContentSize(CCSize(kPreviewW, 34.0f));
	fade->setPosition(Vec2(kPreviewL, previewBot));
	clipper->addChild(fade, 2);

	if (auto *plate = Sprite::create(nswos::path("select/button_bg").c_str()))
	{
		plate->setScaleX(kPreviewW / plate->getContentSize().width);
		plate->setScaleY(30.0f / plate->getContentSize().height);
		plate->setPosition(Vec2(previewCX, previewBot + 4.0f));
		_comPickerOverlay->addChild(plate, 4);
	}
	_pickerNameLabel = CCLabelBMFont::create("", nswos::kFont);
	_pickerNameLabel->setPosition(Vec2(previewCX, previewBot + 6.0f));
	_comPickerOverlay->addChild(_pickerNameLabel, 5);
	_pickerStateLabel = CCLabelBMFont::create("", nswos::kFont);
	_pickerStateLabel->setPosition(Vec2(previewCX, previewTop - 8.0f));
	_comPickerOverlay->addChild(_pickerStateLabel, 5);

	// --- right: diamond grid + paging ---
	_pickerGridNode = Node::create();
	_comPickerOverlay->addChild(_pickerGridNode, 10);

	_pickerPageLabel = CCLabelBMFont::create("1 / 1", nswos::kFont);
	_pickerPageLabel->setScale(nswos::textScale(nswos::kFont, 9.0f));
	_pickerPageLabel->setColor(ccc3(228, 214, 180));
	_pickerPageLabel->setPosition(Vec2((kGridL + kGridR) * 0.5f, kPageRowY));
	_comPickerOverlay->addChild(_pickerPageLabel, 10);

	CCArray *pickerItems = CCArray::create();
	if (auto *closeBtn = nswos::makeButton("X", nswos::ButtonVariant::Icon, 20.0f, 18.0f,
										   this, menu_selector(TrainingInspectorLayer::onComPickerClose)))
	{
		closeBtn->setPosition(Vec2(_dialogW - 18.0f, _dialogH - 17.0f));
		pickerItems->addObject(closeBtn);
	}
	if (auto *confirmBtn = nswos::makeButton("SWITCH", nswos::ButtonVariant::Primary, 116.0f, 24.0f,
											 this, menu_selector(TrainingInspectorLayer::onComPickerConfirm)))
	{
		confirmBtn->setPosition(Vec2(previewCX, 22.0f));
		pickerItems->addObject(confirmBtn);
	}
	// page arrows flank the "n / m" label under the grid instead of overlapping the outer columns
	const float arrowY = kPageRowY;
	const float pageCX = (kGridL + kGridR) * 0.5f;
	auto arrow = [&](const char *key, float x, float dx, SEL_MenuHandler sel) {
		auto *item = nswos::imageItem(key, key, 0.06f, this, sel);
		item->setPosition(Vec2(x, arrowY));
		auto *move = MoveBy::create(0.9f, Vec2(dx, 0));
		item->runAction(RepeatForever::create(newSequence(move, move->reverse())));
		pickerItems->addObject(item);
	};
	arrow("select/arrow_l", pageCX - 46.0f, -3.0f, menu_selector(TrainingInspectorLayer::onComPickerPrev));
	arrow("select/arrow_r", pageCX + 46.0f, 3.0f, menu_selector(TrainingInspectorLayer::onComPickerNext));
	Menu *pickerMenu = Menu::createWithArray(pickerItems);
	pickerMenu->setPosition(Vec2(0, 0));
	_comPickerOverlay->addChild(pickerMenu, 20);

	_pickerFocus.clear();
	populateComPickerPage();
	focusComPickerHero(activeBase, false);
}

void TrainingInspectorLayer::closeComPicker()
{
	if (_comPickerOverlay)
	{
		_comPickerOverlay->removeFromParentAndCleanup(true);
		_comPickerOverlay = nullptr;
		_pickerGridNode = nullptr;
		_pickerPreviewNode = nullptr;
		_pickerCursor = nullptr;
		_pickerPageLabel = nullptr;
		_pickerActiveComLabel = nullptr;
		_pickerNameLabel = nullptr;
		_pickerStateLabel = nullptr;
	}
	_pickerFocus.clear();
	for (int i = 0; i < kPickerPerPage; ++i)
	{
		_pickerRects[i] = Rect(0, 0, 0, 0);
		_pickerHeroNames[i].clear();
	}
	if (_actionMenu)
		_actionMenu->setEnabled(true);
	if (_topMenu)
		_topMenu->setEnabled(true);
}

void TrainingInspectorLayer::populateComPickerPage()
{
	if (!_pickerGridNode)
		return;
	_pickerGridNode->removeAllChildren();
	_pickerCursor = nullptr;

	auto *gl = getGameLayer();
	Hero *com = gl ? gl->getTrainingComHero() : nullptr;
	const string activeBase = com ? CharacterRegistry::getBaseCharacter(com->getName()) : HeroEnum::Naruto;

	if (_pickerPageLabel)
		_pickerPageLabel->setString(format("{} / {}", _pickerPage + 1, _pickerPageCount).c_str());

	const size_t startIdx = static_cast<size_t>(_pickerPage) * kPickerPerPage;
	const float stepX = (kGridR - kGridL) / (kPickerCols - 1);

	for (int slot = 0; slot < kPickerPerPage; ++slot)
	{
		const size_t heroIdx = startIdx + static_cast<size_t>(slot);
		if (heroIdx >= kHeroNum)
		{
			_pickerRects[slot] = Rect(0, 0, 0, 0);
			_pickerHeroNames[slot].clear();
			continue;
		}

		const string heroName = kHeroList[heroIdx];
		_pickerHeroNames[slot] = heroName;

		const float cx = kGridL + (slot % kPickerCols) * stepX;
		const float cy = kGridTop - (slot / kPickerCols) * kGridStepY;
		_pickerRects[slot] = Rect(_dialogX + cx - stepX * 0.5f, _dialogY + cy - 34.0f, stepX, kGridStepY);

		Sprite *icon = Sprite::create(nswos::path("hero/sel/" + heroName).c_str());
		if (!icon)
			icon = Sprite::create(nswos::path("result/small/" + heroName).c_str());
		if (!icon)
			icon = Sprite::createWithSpriteFrameName(format("{}_avatar.png", heroName).c_str());
		if (icon)
		{
			const float maxDim = std::max(icon->getContentSize().width, icon->getContentSize().height);
			if (maxDim > 0.0f)
				icon->setScale(kCellIcon / maxDim);
			icon->setPosition(Vec2(cx, cy));
			// pop in row by row like the NSWOS select grid
			const float base = icon->getScale();
			icon->setScale(base * 0.6f);
			icon->setOpacity(0);
			icon->runAction(newSequence(DelayTime::create(0.025f * slot),
										Spawn::createWithTwoActions(FadeIn::create(0.12f), CCEaseBackOut::create(ScaleTo::create(0.18f, base)))));
			_pickerGridNode->addChild(icon, 1);
		}

		if (activeBase == heroName)
		{
			// small gold seal on the hero currently fighting as COM
			if (auto *seal = nswos::sprite("select/picked", 0.10f))
			{
				seal->setScale(16.0f / std::max(1.0f, seal->getContentSize().width));
				seal->setPosition(Vec2(cx + 17.0f, cy + 16.0f));
				_pickerGridNode->addChild(seal, 4);
			}
		}

		auto *lbl = CCLabelBMFont::create(shortDisplayName(heroName).c_str(), nswos::kFont);
		if (lbl)
		{
			fitLabel(lbl, 7.0f, stepX - 6.0f);
			lbl->setColor(activeBase == heroName ? ccc3(240, 212, 130) : ccc3(228, 224, 214));
			lbl->setPosition(Vec2(cx, cy - 29.0f));
			_pickerGridNode->addChild(lbl, 3);
		}

		if (heroName == _pickerFocus)
		{
			_pickerCursor = Sprite::create(nswos::path("select/com_select").c_str());
			if (_pickerCursor)
			{
				const float m = std::max(_pickerCursor->getContentSize().width, _pickerCursor->getContentSize().height);
				const float sc = (kCellIcon + 8.0f) / std::max(1.0f, m);
				_pickerCursor->setScale(sc);
				_pickerCursor->setPosition(Vec2(cx, cy));
				_pickerCursor->runAction(RepeatForever::create(newSequence(ScaleTo::create(0.45f, sc * 1.06f), ScaleTo::create(0.45f, sc))));
				_pickerGridNode->addChild(_pickerCursor, 2);
			}
		}
	}
}

void TrainingInspectorLayer::focusComPickerHero(const std::string &hero, bool animated)
{
	if (!_comPickerOverlay || hero.empty())
		return;
	_pickerFocus = hero;

	auto *gl = getGameLayer();
	Hero *com = gl ? gl->getTrainingComHero() : nullptr;
	const string activeBase = com ? CharacterRegistry::getBaseCharacter(com->getName()) : HeroEnum::Naruto;

	if (_pickerPreviewNode)
	{
		_pickerPreviewNode->removeAllChildren();
		Sprite *art = Sprite::create(nswos::path("hero/half/" + hero).c_str());
		const float previewCX = kPreviewL + kPreviewW * 0.5f;
		const float previewTop = _dialogH - 38.0f;
		if (art && art->getContentSize().width > 0)
		{
			// same framing as the Skill detail card: canvas width -> card width / 0.72, anchored at the top
			const float sc = (kPreviewW + 30.0f) / (art->getContentSize().width * 0.72f);
			art->setScale(sc);
			art->setAnchorPoint(Vec2(0.5f, 1.0f));
			art->setPosition(Vec2(previewCX, previewTop + 6.0f));
		}
		else
		{
			art = Sprite::create(nswos::path("hero/sel/" + hero).c_str());
			if (art)
			{
				art->setScale(120.0f / std::max(1.0f, art->getContentSize().width));
				art->setPosition(Vec2(previewCX, 150.0f));
			}
		}
		if (art)
		{
			_pickerPreviewNode->addChild(art);
			if (animated)
			{
				const Vec2 to = art->getPosition();
				art->setPosition(to - Vec2(0, 26.0f));
				art->setOpacity(0);
				art->runAction(Spawn::createWithTwoActions(EaseOut::create(MoveTo::create(0.22f, to), 2.0f), FadeIn::create(0.18f)));
			}
		}
	}
	if (_pickerNameLabel)
	{
		_pickerNameLabel->setString(fullDisplayName(hero).c_str());
		fitLabel(_pickerNameLabel, 10.5f, kPreviewW - 22.0f);
		_pickerNameLabel->setColor(ccc3(250, 244, 230));
	}
	if (_pickerStateLabel)
	{
		const bool active = hero == activeBase;
		_pickerStateLabel->setString(active ? "CURRENT COM" : "TAP AGAIN OR SWITCH");
		fitLabel(_pickerStateLabel, 7.5f, kPreviewW - 16.0f);
		_pickerStateLabel->setColor(active ? ccc3(240, 212, 130) : ccc3(190, 200, 210));
	}
	populateComPickerPage();
}

void TrainingInspectorLayer::onComPickerConfirm(Ref *sender)
{
	if (!_pickerFocus.empty())
		applyComPickerHero(_pickerFocus);
}

void TrainingInspectorLayer::applyComPickerHero(const std::string &hero)
{
	const string chosenHero = hero;
	auto *gl = getGameLayer();
	if (gl && gl->switchTrainingComHero(chosenHero))
	{
		nswos::playUiSfx(nswos::UiSfx::Confirm);
		closeComPicker();
		updateComStatusLabel();
		showFeedback(format("COM -> {}", fullDisplayName(chosenHero)).c_str(), ccc3(118, 224, 40));
	}
	else
	{
		nswos::playUiSfx(nswos::UiSfx::Error);
		showFeedback("SWITCH FAILED", ccc3(240, 90, 60));
	}
}

bool TrainingInspectorLayer::ccTouchBegan(Touch *touch, Event *event)
{
	_touchStart = touch->getLocation();
	_touchMoved = false;
	return true;
}

void TrainingInspectorLayer::ccTouchMoved(Touch *touch, Event *event)
{
	if (_touchStart.getDistance(touch->getLocation()) > 8.0f)
	{
		_touchMoved = true;
	}
}

void TrainingInspectorLayer::layoutKillButton()
{
	if (!_killItem)
		return;
	_killItem->setScale(1.0f);
	_killItem->setPosition(Vec2(88.0f, 23.0f));
}

bool TrainingInspectorLayer::isDoubleTap(int key, bool wasEquipped)
{
	struct cc_timeval now;
	CCTime::gettimeofdayCocos2d(&now, nullptr);
	const double nowMs = now.tv_sec * 1000.0 + now.tv_usec / 1000.0;
	const bool isDouble = key == _lastTapKey && _lastTapWasEquipped && wasEquipped &&
						  nowMs - _lastTapMs <= kDoubleTapMs;
	// A double tap consumes the pair; otherwise remember this tap as the possible first one.
	_lastTapKey = isDouble ? -1 : key;
	_lastTapMs = nowMs;
	_lastTapWasEquipped = wasEquipped;
	return isDouble;
}

void TrainingInspectorLayer::showFeedback(const char *text, const ccColor3B &color)
{
	if (!_feedbackLabel)
		return;
	_feedbackLabel->stopAllActions();
	_feedbackLabel->setString(text);
	_feedbackLabel->setColor(color);
	_feedbackLabel->setOpacity(255);
	_feedbackLabel->runAction(newSequence(DelayTime::create(1.0f), FadeOut::create(0.4f)));
}

void TrainingInspectorLayer::refreshAfterGearChange(CharacterBase *target)
{
	if (target && target->isPlayer() && getGameLayer() && getGameLayer()->getHudLayer())
		getGameLayer()->getHudLayer()->updateGears();
	updateTargetUI();
	updateGearGridUI();
	updateSelectedGearDetail();
}

void TrainingInspectorLayer::tryBuyGear(CharacterBase *target, GearType type)
{
	auto &gears = target->getGearArray();
	if (std::find(gears.begin(), gears.end(), type) != gears.end())
		return; // already equipped: a single tap only selects it
	if (gears.size() >= 3)
	{
		showFeedback("GEAR SLOTS FULL", ccc3(240, 90, 60));
		nswos::playUiSfx(nswos::UiSfx::Error);
		return;
	}
	const uint32_t cost = gearCost(static_cast<int>(type));
	if (target->getCoin() < cost)
	{
		showFeedback(format("NOT ENOUGH GOLD ({})", cost).c_str(), ccc3(240, 90, 60));
		nswos::playUiSfx(nswos::UiSfx::Error);
		return;
	}
	// Existing gear system: CharacterBase::setGear charges the coin (HudLayer::offCoin for the
	// player) and applies the effect.
	if (target->setGear(type))
	{
		showFeedback(format("BOUGHT  -{}", cost).c_str(), ccc3(118, 224, 40));
		nswos::playUiSfx(nswos::UiSfx::Confirm);
		refreshAfterGearChange(target);
	}
}

void TrainingInspectorLayer::removeGearWithRefund(CharacterBase *target, GearType type)
{
	// Same as selling in the normal gear shop (GearLayer): refund the price.
	if (target->removeGear(type, true))
	{
		showFeedback(format("REMOVED  +{}", gearCost(static_cast<int>(type))).c_str(), ccc3(255, 205, 60));
		nswos::playUiSfx(nswos::UiSfx::Cancel);
		refreshAfterGearChange(target);
	}
}

void TrainingInspectorLayer::ccTouchEnded(Touch *touch, Event *event)
{
	Vec2 touchLoc = touch->getLocation();
	if (_comPickerOverlay)
	{
		if (_touchMoved)
		{
			// horizontal swipe on the picker turns the page
			const float dx = touchLoc.x - _touchStart.x;
			if (std::abs(dx) > 40.0f && std::abs(dx) > std::abs(touchLoc.y - _touchStart.y))
				dx < 0 ? onComPickerNext(nullptr) : onComPickerPrev(nullptr);
			return;
		}
		for (int i = 0; i < kPickerPerPage; ++i)
		{
			if (_pickerHeroNames[i].empty() || !_pickerRects[i].containsPoint(touchLoc))
				continue;
			const string tapped = _pickerHeroNames[i];
			if (tapped == _pickerFocus)
				applyComPickerHero(tapped);
			else
			{
				nswos::playUiSfx(nswos::UiSfx::Hover);
				focusComPickerHero(tapped, true);
			}
			return;
		}
		return;
	}
	if (_touchMoved)
		return;

	auto target = getTarget();
	if (!target)
		return;
	auto &gears = target->getGearArray();

	// Player's 3 gear slots: double tap an equipped slot to unequip (refund);
	// tapping an empty slot buys the gear selected in the grid.
	for (int i = 0; i < 3; ++i)
	{
		if (!_slotRects[i].containsPoint(touchLoc))
			continue;
		if (i < (int)gears.size())
		{
			GearType gType = gears[i];
			if (isDoubleTap(100 + i, true))
				removeGearWithRefund(target, gType);
			else
			{
				_selectedGearIndex = static_cast<int>(gType);
				updateGearGridUI();
				updateSelectedGearDetail();
				showFeedback("DOUBLE TAP TO REMOVE", ccc3(200, 200, 200));
			}
		}
		else if (_selectedGearIndex < static_cast<int>(GearType::None))
		{
			isDoubleTap(-1, false);
			tryBuyGear(target, static_cast<GearType>(_selectedGearIndex));
		}
		return;
	}

	// 15-gear grid: single tap = select + buy; double tap on an already equipped gear = unequip.
	for (int i = 0; i < kTotalGears; ++i)
	{
		if (!_gridRects[i].containsPoint(touchLoc))
			continue;
		_selectedGearIndex = i;
		if (i >= static_cast<int>(GearType::None))
		{
			isDoubleTap(-1, false);
			showFeedback("LOCKED", ccc3(150, 150, 150));
		}
		else
		{
			GearType gType = static_cast<GearType>(i);
			const bool equipped = std::find(gears.begin(), gears.end(), gType) != gears.end();
			// equipped is evaluated BEFORE buying, so the tap that buys a gear can never be the
			// first half of a "remove" double tap.
			if (isDoubleTap(i, equipped))
				removeGearWithRefund(target, gType);
			else if (!equipped)
				tryBuyGear(target, gType);
			else
				showFeedback("DOUBLE TAP TO REMOVE", ccc3(200, 200, 200));
		}
		updateGearGridUI();
		updateSelectedGearDetail();
		return;
	}
}
