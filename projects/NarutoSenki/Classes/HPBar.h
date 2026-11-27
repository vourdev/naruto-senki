#pragma once
#include "CharacterBase.h"

// NSWOS HP bar art (Resources/UI/NSWOS/hpbar, tools/build_nswos_hpbar.py) is drawn at this scale
constexpr float kHpBarArtScale = 0.2f;

class HPBar : public Sprite
{
public:
	bool init(const char *szImage);

	void changeBar(const char *szImage);
	void loseHP(float percent);

	// level circle / plain trough; keeps the bar inside the trough of the new art
	void setBottomFrame(SpriteFrame *frame);
	// on-screen width of the plate (centre the bar over a unit with it)
	float getDisplayWidth() const;
	// registers the NSWOS art under the BlackSoul hpBar / flogBar frame names (idempotent)
	static void registerNswosFrames();

	PROP(CharacterBase *, _delegate, Delegate);
	PROP_PTR(Sprite, hpBottom, HPBottom);
	PROP_PTR(Sprite, hpBar, HPBAR);

	static HPBar *create(const char *szImage);

private:
	void syncBar();
	Node *_art = nullptr;
	bool _isFlogBar = false;
};
