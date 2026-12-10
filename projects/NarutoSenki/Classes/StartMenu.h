#pragma once
#include "SelectLayer.h"
#include "CreditsLayer.h"
#include "UI/GameModeLayer.h"
#include "MyUtils/KTools.h"
#include "MyUtils/CCStrokeLabel.h"
#include "MyUtils/CCScrewLayer.h"

// Main menu: one menu item at a time (Free Battle / Online Battle / Options / Credits / Exit)
// switched with the gold arrows, hero silhouettes, drifting fog and a pulsing red flare.
// Layout and timings follow the reference lua/ui/MainMenu.lua (see Classes/UI/NswosTheme.hpp).
class StartMenu : public Layer
{
public:
	bool init();

	void onTrainingCallBack(); // "Free Battle": game mode select
	void onCreditsCallBack();
	void onExitCallBack();
	void keyBackClicked() override;

	void setCheats(int cheats);

	CREATE_FUNC(StartMenu);

private:
	enum Item
	{
		FreeBattle,
		OnlineBattle,
		Options,
		Credits,
		Exit,
		ItemCount
	};

	void onEnter() override;
	void onExit() override;

	void onMenuItem(Ref *sender);
	void onArrowUp(Ref *sender);
	void onArrowDown(Ref *sender);
	void showItem(int index);

	void openOptions();
	void closeOptions();
	void onExitDialogYes(Ref *sender);
	void onExitDialogNo(Ref *sender);

	MenuItemSprite *_items[ItemCount] = {};
	CCLabelBMFont *_labels[ItemCount] = {};
	int _current = FreeBattle;
	bool _leaving = false;

	LayerColor *_optionsLayer = nullptr;
	Layer *_exitDialog = nullptr;
};
