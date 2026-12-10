#pragma once
#include "GameMode/GameModeImpl.h"

class ModeMenuButton;

class GameModeLayer : public Layer
{
public:
	bool init() override;
	void onEnter() override;
	void onExit() override;
	void keyBackClicked() override;
	void backToMenu(Ref *sender);

	void initModeData();
	bool pushMode(const GameModeData &data);
	void removeMode(const GameModeData &data);
	void selectMode(GameMode mode);
	bool wasSwipeConsumed() const { return _swipeConsumed; }

	bool ccTouchBegan(Touch *touch, Event *event) override;
	void ccTouchMoved(Touch *touch, Event *event) override;
	void ccTouchEnded(Touch *touch, Event *event) override;
	void ccTouchCancelled(Touch *touch, Event *event) override;

	CREATE_FUNC(GameModeLayer);

private:
	inline bool setSelect(GameMode mode);
	void enterMode(GameMode mode);
	void showSelection(GameMode mode);
	float cardScaleFor(const Node *btn) const;
	void showPage(int page);
	void onPrevPage(Ref *sender);
	void onNextPage(Ref *sender);
	Node *_pages = nullptr;
	int _page = 0;
	int _pageCount = 1;
	float _swipeStartX = 0.0f;
	float _swipeStartY = 0.0f;
	float _swipeBaseX = 0.0f;
	bool _swiping = false;
	bool _swipeConsumed = false;
	bool _leaving = false;

	CCLabelBMFont *menuLabel = nullptr;
	CCLabelBMFont *descLabel = nullptr;
	Sprite *selectionFrame = nullptr;
	float cardScale = 1.0f;
	float _cardHeight = 194.0f;

	vector<ModeMenuButton *> menuButtons = vector<ModeMenuButton *>(static_cast<size_t>(GameMode::__Internal_Max_Length));
	vector<GameModeData> modes = vector<GameModeData>(static_cast<size_t>(GameMode::__Internal_Max_Length));
};
