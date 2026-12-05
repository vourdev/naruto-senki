#pragma once
#include "Defines.h"
#include "CharacterBase.h"

class GameLayer;

class TrainingInspectorLayer : public Layer
{
public:
	TrainingInspectorLayer();
	virtual ~TrainingInspectorLayer();

	static TrainingInspectorLayer *create(RenderTexture *snapshoot);
	bool init(RenderTexture *snapshoot);

	virtual void onEnter() override;
	virtual void onExit() override;
	virtual void update(float dt) override;

	// Touch dispatcher delegates
	virtual bool ccTouchBegan(Touch *touch, Event *event) override;
	virtual void ccTouchMoved(Touch *touch, Event *event) override;
	virtual void ccTouchEnded(Touch *touch, Event *event) override;

	virtual void keyBackClicked() override;

private:
	CharacterBase *getTarget();

	void setupUI();
	void updateTargetUI();
	void updateGearGridUI();
	void updateSelectedGearDetail();

	// Action callbacks
	void onMaxLvClicked(Ref *sender);
	void onFullHpClicked(Ref *sender);
	void onKillOrRespawnClicked(Ref *sender);
	void onSwitchComClicked(Ref *sender);
	void onCloseClicked(Ref *sender);
	void onComPickerClose(Ref *sender);
	void onComPickerPrev(Ref *sender);
	void onComPickerNext(Ref *sender);

	void openComPicker();
	void closeComPicker();
	void populateComPickerPage(bool popIn = true);
	void onComPickerConfirm(Ref *sender);
	void focusComPickerHero(const std::string &hero, bool animated);
	void applyComPickerHero(const std::string &hero);
	void updateComStatusLabel();

	// Gear actions (single tap = buy, double tap on an equipped gear = unequip + refund)
	static uint32_t gearCost(int type) { return type % 3 == 0 ? 500 : 1000; }
	void tryBuyGear(CharacterBase *target, GearType type);
	void removeGearWithRefund(CharacterBase *target, GearType type);
	bool isDoubleTap(int key, bool wasEquipped);
	void showFeedback(const char *text, const ccColor3B &color);
	void refreshAfterGearChange(CharacterBase *target);
	void layoutKillButton();

	// Root dialog node & dimensions
	Node *_dialogNode = nullptr;
	float _dialogX = 0.0f;
	float _dialogY = 0.0f;
	float _dialogW = 0.0f;
	float _dialogH = 0.0f;

	// Left Panel (Target / Dummy Inspector)
	Sprite *_targetAvatar = nullptr;
	CCLabelBMFont *_targetNameLabel = nullptr;
	CCLabelBMFont *_targetStatusLabel = nullptr;
	CCLabelBMFont *_targetLvLabel = nullptr;
	Node *_targetLvStarsNode = nullptr;

	// HP Bar
	LayerColor *_hpBarBg = nullptr;
	LayerColor *_hpBarFill = nullptr;
	CCLabelBMFont *_hpBarText = nullptr;

	// Target Gear Slots
	CCLabelBMFont *_gearCountLabel = nullptr;
	CCLabelBMFont *_tapToRemoveLabel = nullptr;
	Sprite *_gearSlots[3] = { nullptr, nullptr, nullptr };
	Sprite *_gearIcons[3] = { nullptr, nullptr, nullptr };
	Sprite *_gearBorders[3] = { nullptr, nullptr, nullptr };
	Rect _slotRects[3];

	// Action buttons
	Menu *_topMenu = nullptr;
	MenuItemSprite *_switchComItem = nullptr;
	CCLabelBMFont *_comNameLabel = nullptr;
	MenuItemSprite *_maxLvItem = nullptr;
	MenuItemSprite *_fullHpItem = nullptr;
	MenuItemSprite *_killItem = nullptr;
	bool _wasTargetAlive = true;
	Menu *_actionMenu = nullptr;

	// Switch COM hero picker overlay
	// 4 x 3 diamonds per page next to a full-body preview of the focused hero
	static constexpr int kPickerCols = 4;
	static constexpr int kPickerRows = 3;
	static constexpr int kPickerPerPage = kPickerCols * kPickerRows;
	Node *_comPickerOverlay = nullptr;
	Node *_pickerGridNode = nullptr;
	Node *_pickerPreviewNode = nullptr;
	Sprite *_pickerCursor = nullptr;
	CCLabelBMFont *_pickerPageLabel = nullptr;
	CCLabelBMFont *_pickerActiveComLabel = nullptr;
	CCLabelBMFont *_pickerNameLabel = nullptr;
	CCLabelBMFont *_pickerStateLabel = nullptr;
	std::string _pickerFocus;
	int _pickerPage = 0;
	int _pickerPageCount = 1;
	Rect _pickerRects[kPickerPerPage];
	std::string _pickerHeroNames[kPickerPerPage];

	// Right Panel (15 Gear Grid)
	static constexpr int kTotalGears = 15;
	Sprite *_gridBgs[kTotalGears] = { nullptr };
	Sprite *_gridIcons[kTotalGears] = { nullptr };
	Sprite *_gridEquippedBorders[kTotalGears] = { nullptr };
	Rect _gridRects[kTotalGears];
	Sprite *_selectionBox = nullptr;

	// Selected gear detail
	int _selectedGearIndex = 10; // Default to Smoke Bomb (index 10) as in screenshot
	CCLabelBMFont *_gearTitleLabel = nullptr;
	CCLabelBMFont *_gearTagLabel = nullptr;
	CCLabelBMFont *_gearDescLabel = nullptr;

	// Touch tracking
	Vec2 _touchStart;
	bool _touchMoved = false;

	// Double-tap detection: key = grid index (0..14) or 100 + slot index
	int _lastTapKey = -1;
	double _lastTapMs = 0;
	bool _lastTapWasEquipped = false;
	static constexpr double kDoubleTapMs = 320.0;

	// Gold & feedback
	CCLabelBMFont *_goldLabel = nullptr;
	CCLabelBMFont *_feedbackLabel = nullptr;
};
