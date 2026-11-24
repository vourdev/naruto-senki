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
	CharacterBase *getPlayer();

	void setupUI();
	void updatePlayerUI();
	void updateGearGridUI();
	void updateSelectedGearDetail();

	// Action callbacks
	void onMaxLvClicked(Ref *sender);
	void onFullHpClicked(Ref *sender);
	void onKillOrRespawnClicked(Ref *sender);
	void onBuyClicked(Ref *sender);
	void onSellClicked(Ref *sender);
	void onCloseClicked(Ref *sender);

	// Root dialog node & dimensions
	Node *_dialogNode = nullptr;
	float _dialogX = 0.0f;
	float _dialogY = 0.0f;
	float _dialogW = 0.0f;
	float _dialogH = 0.0f;

	// Left Panel (Player Inspector)
	Sprite *_playerAvatar = nullptr;
	CCLabelTTF *_playerNameLabel = nullptr;
	CCLabelTTF *_playerStatusLabel = nullptr;
	CCLabelTTF *_playerLvLabel = nullptr;
	Node *_playerLvStarsNode = nullptr;

	// HP Bar
	LayerColor *_hpBarBg = nullptr;
	LayerColor *_hpBarFill = nullptr;
	CCLabelTTF *_hpBarText = nullptr;

	// Player Gear Slots
	CCLabelTTF *_playerGearCountLabel = nullptr;
	Sprite *_playerGearSlots[3] = { nullptr, nullptr, nullptr };
	Sprite *_playerGearIcons[3] = { nullptr, nullptr, nullptr };
	Rect _playerSlotRects[3];

	// Player Action buttons
	MenuItemSprite *_maxLvItem = nullptr;
	MenuItemSprite *_fullHpItem = nullptr;
	MenuItemSprite *_killItem = nullptr;
	CCLabelTTF *_killBtnLabel = nullptr;
	Menu *_playerActionsMenu = nullptr;

	// Right Panel (15 Gear Grid)
	static constexpr int kTotalGears = 15;
	Sprite *_gearGridBg[kTotalGears] = { nullptr };
	Sprite *_gearGridIcons[kTotalGears] = { nullptr };
	Sprite *_gearGridSo[kTotalGears] = { nullptr };
	Rect _gearGridRects[kTotalGears];
	Sprite *_selectionBox = nullptr;

	// Selected gear detail
	int _selectedGearIndex = 10; // Default to Smoke Bomb (index 10) as in screenshot
	CCLabelTTF *_gearTitleLabel = nullptr;
	CCLabelTTF *_gearTagLabel = nullptr;
	CCLabelTTF *_gearDescLabel = nullptr;
	CCLabelTTF *_playerCoinLabel = nullptr;

	// Action Menu for Buy / Sell
	MenuItemSprite *_buyBtn = nullptr;
	MenuItemSprite *_sellBtn = nullptr;
	Menu *_buySellMenu = nullptr;

	// Touch tracking
	Vec2 _touchStart;
	bool _touchMoved = false;
};
