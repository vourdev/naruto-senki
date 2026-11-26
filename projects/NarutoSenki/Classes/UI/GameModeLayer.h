#pragma once
#include "GameMode/GameModeImpl.h"

class ModeMenuButton;

class GameModeLayer : public Layer
{
public:
	bool init();
	void backToMenu(Ref *sender);

	void initModeData();
	bool pushMode(const GameModeData &data);
	void removeMode(const GameModeData &data);
	void selectMode(GameMode mode);

	CREATE_FUNC(GameModeLayer);

private:
	inline bool setSelect(GameMode mode);
	void enterMode(GameMode mode);
	void showSelection(GameMode mode);
	void showPage(int page);
	void onPrevPage(Ref *sender);
	void onNextPage(Ref *sender);
	Node *_pages = nullptr;
	int _page = 0;
	int _pageCount = 1;

	CCLabelBMFont *menuLabel = nullptr;
	CCLabelBMFont *descLabel = nullptr;
	Sprite *selectionFrame = nullptr;
	float cardScale = 1.0f;

	vector<ModeMenuButton *> menuButtons = vector<ModeMenuButton *>(static_cast<size_t>(GameMode::__Internal_Max_Length));
	vector<GameModeData> modes = vector<GameModeData>(static_cast<size_t>(GameMode::__Internal_Max_Length));
};
