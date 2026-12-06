#pragma once
#include "Defines.h"

class HudLayer;

class ActionButton : public Sprite, public CCTouchDelegate
{
public:
	ActionButton();

	int _clickNum;
	float _clickTime;
	ProgressTimer *markSprite;
	Sprite *ougismarkSprite;
	ProgressTimer *_ougiRing = nullptr; // ougi: chakra gathered towards the next cast
	Node *_ougiAura = nullptr;          // ougi: circular chakra aura while it can be cast
	bool _ougiWasReady = false;
	const char *_cost;
	bool _isLock;

	bool _isColdChanged;

	bool init(const string &szImage);
	bool isCanClick();
	CCRect getRect();

	void click();
	void setMarkSprite(const char *mark);
	void setOugisMark();
	void setProgressMark();
	bool hasProgressMark() const;
	void updateProgressMark();
	void reset();

	Sprite *gearSign;
	CCLabelBMFont *cdLabel;

	CCLabelBMFont *lockLabel1;
	Vec2 _ovlPos;           // button position the overlays were last laid out for
	float _ovlScale = 0.0f; // button scale the overlays were last laid out for (0 = not yet)
	float _ovlBaseScale = 0.0f; // button scale the overlay creation formulas assume
	CCLabelBMFont *lockLabel2;

	bool _isMarkVisable;

	PROP(ABType, _abType, ABType);
	GearType _gearType;

	PROP_UInt(_cooldown, CD);
	PROP(bool, _isDoubleSkill, DoubleSkill);
	PROP_UInt(_timeCount, TimeCount);

	void setLock();
	void unLock(bool suppressFlash = false);
	void clearOugisMark();
	void syncOugisOverlays();
	void syncOugiReadiness();
	void resetOugiTransitionState();
	// Re-anchor every overlay drawn as a HudLayer sibling (cooldown mark/label, gear sign, ougi
	// lock + LV label, progress/blink, aura) after the button was moved or rescaled.
	void syncOverlays();
	// Size an overlay created now (at the button's current position, at the default button
	// scale) to the button's current scale.
	void fitNewOverlay(Node *node);
	void captureOverlayBase();
	void setGearType(GearType type);
	void clearGearType();
	void syncActiveGearBadge(GearType type);
	void reduceCooldown(int reduceMs);

	void setDisplayFrame(SpriteFrame *newFrame) override;
	void draw() override;
	SpriteFrame *displayIconFrame();

protected:
	Sprite *gearIcon = nullptr;
	Sprite *_hdIconSprite = nullptr;
	CCSize _iconDesignSize = CCSizeZero;

	void applyIconFrame(SpriteFrame *frame);

	PROP_PTR(Action, _freezeAction, FreezeAction);
	PROP(HudLayer *, _delegate, Delegate);
	void beganAnimation(bool isLock = false);
	void updateCDLabel(float dt);

	static ActionButton *create(const string &szImage);

protected:
	void onEnter();
	void onExit();
	bool ccTouchBegan(Touch *touch, Event *event);
	void ccTouchEnded(Touch *touch, Event *event);

	void createFreezeAnimation();
	void clearClick();

	bool containsTouchLocation(Touch *touch);
};
