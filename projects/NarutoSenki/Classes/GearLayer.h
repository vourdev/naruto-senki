#pragma once
#include "Defines.h"

class GameLayer;
class ScrewLayer;
class GearButton;

enum class GearButtonType : uint8_t
{
	Buy,
	Sell
};

class GearLayer : public Layer
{
public:
	GearLayer();
	~GearLayer();

	bool init(RenderTexture *snapshoot);
	void onEnter() override;
	void onExit() override;
	void keyBackClicked() override;

	Layer *gears_layer = nullptr;
	Layer *currentGear_layer = nullptr;
	CCLabelBMFont *coinLabel = nullptr;

	Sprite *gearDetail = nullptr;
	CCLabelBMFont *gearTitleLabel = nullptr;
	CCLabelBMFont *gearDescLabel = nullptr;
	CCLabelBMFont *gearTagLabel = nullptr;

	// Shop layout (art coordinates of UI/GearUI/gear_bg, 629 x 441)
	static constexpr float kShopScale = 0.544f;
	static constexpr float kRowPitch = 112.0f;
	static constexpr float kIconD = 40.0f;  // list icon diameter, design units
	static constexpr float kEquipD = 27.0f; // equipped slot icon diameter
	static int priceOf(GearType type);
	void highlight(GearButton *btn);
	bool isInList(const Vec2 &p) const;
	Vec2 pt(float x, float y) const;
	Sprite *gears_bg = nullptr;

	ScrewLayer *_screwLayer = nullptr;
	GearType currentGear = GearType::None;
	void updatePlayerGear();
	void updateGearList();
	void updateGearDetail(GearType type);
	void confirmPurchase();

	static GearLayer *create(RenderTexture *snapshoot);

private:
	Vec2 _panelOrigin = Vec2(0, 0);
	float _k = 1.0f;
	CCRect _listRect;
	float _detailCenterX = 0;
	Sprite *_selection = nullptr;
	CCLabelBMFont *_goldTag = nullptr;
	void onResume(Ref *sender);
	void onGearBuy(Ref *sender);
};

class GearButton : public Sprite, public CCTouchDelegate
{
public:
	bool init(const char *szImage);

	bool _isBuyed;
	GearType _gearType;
	GearButtonType _btnType;
	Sprite *soIcon;
	Sprite *_icon = nullptr;
	PROP(GearLayer *, _delegate, Delegate);

	CCRect getRect();
	void setBtnType(GearType type, GearButtonType btnType, bool isBuyed);
	GearType getBtnType();
	void playSound();
	void click();

	static GearButton *create(const char *szImage);

protected:
	void onEnter();
	void onExit();
	bool ccTouchBegan(Touch *touch, Event *event);
	void ccTouchMoved(Touch *touch, Event *event);
	void ccTouchEnded(Touch *touch, Event *event);

	Vec2 _touchStart = Vec2(0, 0);
	bool _touchMoved = false;
	inline bool containsTouchLocation(Touch *touch);
};

class ScrewLayer : public Layer
{
public:
	bool init();

	float prePosY;
	float minY = 0, maxY = 0;
	int totalRow;
	int gearNum;
	Sprite *screwBar;
	PROP_Vector(vector<GearButton *>, _gearBtnArray, GearBtnArray);
	PROP(GearLayer *, _delegate, Delegate);

	CREATE_FUNC(ScrewLayer);

protected:
	bool ccTouchBegan(Touch *touch, Event *event);
	void ccTouchMoved(Touch *touch, Event *event);
	void ccTouchEnded(Touch *touch, Event *event);

	void onEnter();
	void onExit();
};