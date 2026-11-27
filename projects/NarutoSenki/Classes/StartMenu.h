#pragma once
#include "SelectLayer.h"
#include "CreditsLayer.h"
#include "UI/GameModeLayer.h"
#include "MyUtils/KTools.h"
#include "MyUtils/CCStrokeLabel.h"
#include "MyUtils/CCScrewLayer.h"

// Main menu, NSWOS style: one menu item at a time (Free Battle / Online Battle / Options / Credits / Exit)
// switched with the gold arrows, hero silhouettes, drifting fog and a pulsing red flare.
// Layout and timings follow NSWOS Ninja Legends lua/ui/MainMenu.lua (see Classes/UI/NswosTheme.hpp).
class StartMenu : public Layer
{
public:
	bool init();

	void onTrainingCallBack(); // "Free Battle": game mode select
	void onCreditsCallBack();
	void onExitCallBack();
	void keyBackClicked();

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

	void onEnter();
	void onExit();

	void onMenuItem(Ref *sender);
	void onArrowUp(Ref *sender);
	void onArrowDown(Ref *sender);
	void showItem(int index);

	void openOptions();
	void closeOptions();
	void onOptionsOutside(Ref *sender);
	void onToggleMusic(Ref *sender);
	void onToggleVoice(Ref *sender);
	void refreshOptionToggles();

	MenuItemSprite *_items[ItemCount] = {};
	CCLabelBMFont *_labels[ItemCount] = {};
	int _current = FreeBattle;
	bool _leaving = false;

	LayerColor *_optionsLayer = nullptr;
	MenuItemSprite *_musicToggle = nullptr;
	MenuItemSprite *_voiceToggle = nullptr;
};
