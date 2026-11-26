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

	Layer *gears_layer = nullptr;
	Layer *currentGear_layer = nullptr;
	CCLabelBMFont *coinLabel = nullptr;

	Sprite *gearDetail = nullptr;
	CCLabelBMFont *gearTitleLabel = nullptr;
	CCLabelBMFont *gearDescLabel = nullptr;
	CCLabelBMFont *gearTagLabel = nullptr;

	// NSWOS shop layout (design units, relative to the panel's bottom-left)
	static constexpr float kCellW = 42, kCellH = 40;
	static constexpr float kPitchX = 52, kPitchY = 54;
	static constexpr float kGridX = 22, kGridTop = 206;
	static constexpr float kEquipY = 30;
	static int priceOf(GearType type);
	void highlight(GearButton *btn);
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