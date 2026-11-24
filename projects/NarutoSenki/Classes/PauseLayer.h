#pragma once
#include "Defines.h"

class PauseLayer : public Layer
{
public:
	bool init(RenderTexture *snapshoot);

	Menu *pauseMenu = nullptr;
	Menu *soundMenu = nullptr;
	Menu *preMenu = nullptr;
	Layer *exitLayer = nullptr;
	MenuItem *bgm_btn = nullptr;
	MenuItem *voice_btn = nullptr;
	MenuItem *pre_btn = nullptr;

	static PauseLayer *create(RenderTexture *snapshoot);

private:
	Layer *blend = nullptr;
	Sprite *menu_bar_b = nullptr;
	Sprite *menu_bar_t = nullptr;
	CCLabelBMFont *pauseTitle = nullptr;
	Sprite *surrender_text = nullptr;
	Layer *optionsLayer = nullptr;

	Layer *hudEditorLayer = nullptr;
	int selectedHandleIdx = -1;
	Vec2 dragOffset = Vec2(0, 0);
	float editScale = 1.0f;
	vector<Node *> hudHandles;
	vector<Vec2> hudHandlePos;
	vector<float> hudHandleScale;  // per-button scale (hud_<key>_s)
	int hudSelectedIdx = -1;	   // stays selected after the finger lifts (for Skala +/-)
	CCLabelBMFont *hudStatusLabel = nullptr;
	CCDrawNode *hudSelBox = nullptr;

	void onHudScaleUp(Ref *sender);
	void onHudScaleDown(Ref *sender);
	void changeHudScale(float delta);
	void clampHudHandle(int idx);
	void refreshHudSelection();

	CCLabelBMFont *ai_label = nullptr;
	CCLabelBMFont *ai_opt_label = nullptr;

	void onResume(Ref *sender);
	void onBackToMenu(Ref *sender);
	void onOptions(Ref *sender);
	void onOptionsClose(Ref *sender);
	void onToggleAI(Ref *sender);
	void onCustomHud(Ref *sender);
	void onHudReset(Ref *sender);
	void onHudSave(Ref *sender);
	void onHudCancel(Ref *sender);
	void onLeft(Ref *sender);
	void onCancel(Ref *sender);
	void onBGM(Ref *sender);
	void onPreload(Ref *sender);
	void onVoice(Ref *sender);

	bool ccTouchBegan(Touch *touch, Event *event);
	void ccTouchMoved(Touch *touch, Event *event);
	void ccTouchEnded(Touch *touch, Event *event);
};
