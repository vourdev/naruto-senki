#pragma once
#include "cocos-ext.h"

// gap between the attack/skill cluster and the right / bottom screen edges (thumb room)
constexpr float kHudMarginRight = 16.0f;
constexpr float kHudMarginBottom = 10.0f;
#include "ActionButton.h"
#include "JoyStick.h"

#define DESKTOP_UI_SCALE 0.8f
#define DESKTOP_UI_MASK_SCALE 0.8f + 0.04f

class CharacterBase;
class Hero;

class MiniIcon : public Sprite
{
public:
	MiniIcon();
	~MiniIcon();

	bool init(const char *szImage, bool isNotification);

	PROP(int, _charId, CharId);

	void updateMap(Ref *sender);
	void updateState();
	void updatePosition(Vec2 location);

	static MiniIcon *create(const char *szImage, bool isNotification);

	Layer *_delegate = nullptr;
};

struct ReportData
{
	string slayer;
	string dead;
	int char1Id = 0;
	uint32_t num = 0;
	uint32_t kills = 0;
	uint32_t bounty = 0;

	bool isDisplay = false;
};

class HudLayer : public Layer
{
public:
	HudLayer();

	Sprite *status_bar;
	Sprite *status_hpbar;
	Sprite *status_hpMark;
	ProgressTimer *status_expbar;
	ProgressTimer *_hpFill = nullptr; // HP bar fill inside status_hpbar
	Menu *_shopMenu = nullptr;
	MenuItem *_shopItem = nullptr;
	extension::CCScale9Sprite *_shopBg = nullptr;
	float _shopLabelW = -1;
	void layoutShopButton();
	void updateShopButton(float dt);
	static constexpr float kHudPanelScale = 0.344f; // HUD panel / head canvas scale
	std::map<ActionButton *, Sprite *> _skillRings;
	void syncSkillRings();
	void applyGearImage(Sprite *image, bool isHead);

	ActionButton *nAttackButton;
	ActionButton *skill1Button;
	ActionButton *skill2Button;
	ActionButton *skill3Button;
	ActionButton *skill4Button;
	ActionButton *skill5Button;

	ActionButton *item1Button;
	PROP_PTR(ActionButton, item2Button, Item2Button);
	PROP_PTR(ActionButton, item3Button, Item3Button);
	PROP_PTR(ActionButton, item4Button, Item4Button);

	MenuItemSprite *gearMenuSprite;
	ActionButton *gear1Button;
	ActionButton *gear2Button;
	ActionButton *gear3Button;
	Node *reportSprite;
	Sprite *reportSPCSprite;

	int _buffCount = 0;

	CCLabelBMFont *hpLabel;
	CCLabelBMFont *expLabel;

	CCLabelBMFont *coinLabel;
	CCLabelBMFont *killLabel;
	CCLabelBMFont *deadLabel;

	CCLabelBMFont *KonoLabel;
	CCLabelBMFont *AkaLabel;
	CCLabelBMFont *_vsLabel = nullptr;
	float _killScoreY = 0.0f;
	void updateKillScoreLayout();

	// Musou: top-right skull badge with the live frog-kill counter (no team score, no minimap).
	CCLabelBMFont *_musouKillLabel = nullptr;
	void updateMusouKills(uint32_t kills);

	CCLabelBMFont *gameClock;
	Menu *pauseNenu;
	Menu *gearMenu;
	Menu *optionMenu = nullptr;
	MenuItemSprite *optionMenuItem = nullptr;

	Layer *miniLayer;
	JoyStick *_joyStick;

	void setHPLose(float percent);
	void setCKRLose(bool isCRK2);
	void setEXPLose();

	void initHeroInterface();
	void attackButtonClick(ABType type);
	void gearButtonClick(GearType type);
	void attackButtonRelease();
	void pauseButtonClick(Ref *sender);
	void gearButtonClick(Ref *sender);
	void setReport(const string &slayer, const string &dead, uint32_t killNum, uint32_t bounty = 0);
	void attachBountyLabel(Node *banner, uint32_t bounty);
	void setReportCache();
	void setBuffDisplay(const char *buffName, float buffStayTime);
	void clearSPCReport();
	void clearBuffDisplay(Sprite *bs);

	void updateBuffDisplay(float dt);
	void updateBuffDisplay2(float dt);
	void stopSPCReport();
	void updateSPCReprot(float dt);
	void setTowerState(int charId);
	void playGameOpeningAnimation();

	CCLabelBMFont *bcdLabel1;
	CCLabelBMFont *bcdLabel2;

	void JoyStickRelease();
	void JoyStickUpdate(Vec2 direction);
	Sprite *openingSprite;

	Node *createReport(const string &slayer, const string &dead);
	Sprite *createSPCReport(uint32_t killNum, int num);

	bool getSkillFinish();
	bool getOugisEnable(bool isCKR2);

	Layer *ougisLayer;
	void setOugis(const string &name, Group group);
	void removeOugis();

	bool _isAllButtonLocked;
	bool isManualInputBlocked() const;

	void initAutoModeButton();
	void onAutoModeToggle(Ref *sender);
	void updateAutoButtonState(bool enabled, bool showBanner);
	void updateComAiButtonState(bool enabled, bool showBanner);
	void notifySkillUsed(ABType type);
	void notifyGearUsed(GearType type);
	void reduceClosestSkillCD(int ms);
	void refreshBuffIndicators();
	void updateBuffTimers(float dt);
	void onBuffMenuItemTapped(Ref *sender);
	void onBuffSlotTapped(const std::string &key);
	void hideBuffTooltip();

	void addMapIcon(Hero *guardian = nullptr);

	void costCKR(uint32_t value, bool isCKR2);
	void setCoin(const char *value);
	bool offCoin(const char *value);

	bool init();

	void updateGears();
	void initGearButton(const string &charName);
	void setGearAvatar(const string &frameName);
	void setSkillIcon(int index, const string &frameName);

	void initSkillButtons();
	void setSkillButtons(bool isVisable);
	void updateSkillButtons();
	void updateSpecialSkillButtons();
	void resetSkillButtons();
	void addActionButton(ActionButton *btn);

	void applyCustomHudLayout();
	void initPracticeOptionButton();
	void initPracticeControls();
	void onPracticeResetCD(Ref *sender);
	void onPracticeToggleAI(Ref *sender);
	void onPracticeResetPos(Ref *sender);
	void onPracticeAddGold(Ref *sender);

	void updateSpectatorBanner();
	void onSpectatorSwitch(Ref *sender);
	void onScoreboardTapped(Ref *sender);
	void openScoreboardModal();
	void closeScoreboardModal();
	void refreshScoreboardModal(float dt);
	bool isScoreboardModalOpen() const { return _scoreboardModal != nullptr; }
	bool isSpectatorBannerVisible() const { return _spectatorMenu && _spectatorMenu->isVisible(); }

	CREATE_FUNC(HudLayer);

private:
	void onEnter();
	void onExit();

	void initSpectatorBanner();
	void rebuildScoreboardRows();

	struct BuffSlotUI
	{
		ProgressTimer *progress = nullptr;
		CCLabelBMFont *label = nullptr;
		int lastSec = -1;
	};

	CCLabelTTF *_practiceAiLabel = nullptr;
	Menu *_autoMenu = nullptr;
	MenuItemSprite *_autoMenuItem = nullptr;
	bool _autoIsComAi = false; // Training: the AUTO slot is the COM AI ON/OFF toggle
	void setTopToggleFace(bool enabled);
	void showTopToggleToast(const char *text, bool enabled);
	Node *_buffContainer = nullptr;
	std::vector<BuffSlotUI> _buffSlots;
	Node *_buffTooltipNode = nullptr;
	CCLabelBMFont *_buffTooltipHeader = nullptr;
	CCLabelBMFont *_buffTooltipBody = nullptr;
	std::string _buffTooltipKey;
	float _buffTooltipTTL = 0.0f;

	Menu *_spectatorMenu = nullptr;
	MenuItemSprite *_spectatorItem = nullptr;
	CCLabelBMFont *_spectatorLabel = nullptr;
	std::string _lastSpectateHero;
	bool _lastSpectateMultiple = false;

	Menu *_scoreMenu = nullptr;
	Layer *_scoreboardModal = nullptr;
	Node *_scoreboardRowsLayer = nullptr;
	CCLabelBMFont *_scoreboardTitleClock = nullptr;
	CCLabelBMFont *_scoreboardHeaderScore = nullptr;

	bool _isInitPlayerHud = false;
	CharacterBase *_skillButtonOwner = nullptr;
	vector<ReportData> _reportListArray;
	vector<MiniIcon *> _towerIconArray;
};
