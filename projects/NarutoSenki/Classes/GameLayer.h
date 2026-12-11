#pragma once
#include "GameOver.h"
#include "GearLayer.h"
#include "PauseLayer.h"
#include "Data/UnitData.h"
#include <chrono>
#include <memory>

#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
#include "glfw3.h"
#include <windows.h>
#define _isPressed(vk_code) (GetAsyncKeyState(vk_code) & 0x8000 ? 1 : 0)
#define isKeyDown(vk_code) (GetAsyncKeyState(vk_code) & 0x8000 ? 1 : 0)
#define getKeyUp(vk_code) (GetAsyncKeyState(vk_code) & 0x8000 ? 0 : 1)
#elif (CC_TARGET_PLATFORM == CC_PLATFORM_LINUX)
#if __has_include("glfw3.h")
#include "glfw3.h"
#elif __has_include(<GLFW/glfw3.h>)
#include <GLFW/glfw3.h>
#elif __has_include("glfw3/include/mac/glfw3.h")
#include "glfw3/include/mac/glfw3.h"
#else
#error "GLFW header not found. Check include paths."
#endif
#define _isPressed(__WINDOW__, __KEY__) glfwGetKey(__WINDOW__, __KEY__)
#elif (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
#include "../../../cocos2dx/platform/android/jni/JniHelper.h"
#endif

class BGLayer;
class CharacterBase;
class Hero;
class Flog;
class Tower;
class GameLayer;
class HudLayer;
class BattleRuntimeSystem;
class SpawnSystem;
struct SessionState;
struct OnlineSyncState;

extern GameLayer *_gLayer;
extern bool _isFullScreen;
#if (CC_TARGET_PLATFORM == CC_PLATFORM_LINUX || CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
static GLFWwindow *_window = nullptr;
#endif

inline GameLayer *getGameLayer()
{
	return _gLayer;
}

class GameLayer : public Layer
{
	using OnHUDInitializedCallback = std::function<void()>;

	friend class LoadLayer;
	friend class BattleRuntimeSystem;

public:
	GameLayer();
	~GameLayer();

	TMXTiledMap *currentMap;
	CharacterBase *currentPlayer;

	uint32_t _second;
	uint32_t _minute;
	int mapId;

	const char *kName;
	const char *aName;
	int kEXPBound;
	int aEXPBound;

	bool _isAttackButtonRelease;
	bool _hasSpawnedGuardian[2] = {false, false};
	bool _hasPreloadedGuardian = false;
	bool _returnToSelect = false;
	// int _guardianNum;
	vector<Flog *> _KonohaFlogArray;
	vector<Flog *> _AkatsukiFlogArray;
	vector<Tower *> _TowerArray;
	vector<Hero *> _CharacterArray;

	bool _isShacking;

	int _playNum;
	void checkBackgroundMusic(float dt);

	PROP(HudLayer *, _hudLayer, HudLayer);
	void onHUDInitialized(const OnHUDInitializedCallback &callback);
	bool isHUDInit();
	void setTowerState(int charId);

	PROP_UInt(totalKills, TotalKills);
	PROP_UInt(totalTime, TotalTime);

	SpriteBatchNode *skillEffectBatch;
	SpriteBatchNode *damageEffectBatch;
	SpriteBatchNode *bulletBatch;
	SpriteBatchNode *shadowBatch;

	bool init();
	void initTileMap();
	void initHeros();
	void initFlogs();
	void initTower();
	void initGard(Group guardianGroup);
	void initEffects();

	void updateViewPoint(float dt);
	void updateGameTime(float dt);

	Hero *addHero(const HeroData &data, int charId);
	Hero *addHero(const string &name, Role role, Group group, Vec2 spawnPoint, int charNo);
	void addFlog(float dt);

	void attackButtonClick(ABType type);
	void gearButtonClick(GearType type);
	void attackButtonRelease();

	void JoyStickRelease();
	void JoyStickUpdate(Vec2 direction);

	PROP(bool, _isSkillFinish, SkillFinish);
	void checkTower();
	int getTowerSheetId() const;
	int getTowerCount(Group group) const { return group == Group::Konoha ? _konohaTowerCount : _akatsukiTowerCount; }
	bool hasTowersForGroup(Group group) const;
	void recordTowerDamage(Group group);
	bool isLastTowerUnderAttack(Group group) const;
	/** X of the group's frontmost standing tower (the last one when only one is left); -1 if none. */
	float getFrontTowerX(Group group) const;

	void onPause();
	void resumeFromPause();
	void onGear();
	void closeGear(); // pops the shop scene, or removes the online shop overlay
	void releaseLocalInput();
	void playGameOpeningAnimation(float dt);
	void onGameStart(float dt);
	void onGameOver(bool isWin);

	void updateHudSkillButtons();
	void setHPLose(float percent);
	void setCKRLose(bool isCRK2);

	void setReport(const string &slayer, const string &dead, uint32_t killNum, uint32_t bounty = 0);
	void clearDoubleClick();
	void resetStatusBar();
	void setCoin(const char *value);
	void removeOugisMark(int type);
	void setOugis(CharacterBase *sender);
	void removeOugis();

	CharacterBase *ougisChar;
	CharacterBase *controlChar;
	Hero *_spectateTarget = nullptr;
	Hero *resolveSpectateTarget();
	void cycleSpectateTarget();
	void resetCameraPanOffset() { _cameraPanOffset = Vec2(0, 0); }
	Layer *blend;

	void cleanupMatchResources(bool endAudioEngine);
	void onLeft();
	void onReturnToSelect();
	void startOnlineBattleLoop();
	void updateOnlineBattle(float dt);
	void sendOnlineClientAction(uint8_t kind, uint8_t arg);
	void handleOnlineGearRefresh();
	bool isOnlineHost() const;
	bool isOnlineGuardianEnabled(Group guardianGroup) const;
	void notifyOnlineActionCast(CharacterBase *unit, ABType type);
	void notifyOnlineTransform(CharacterBase *unit, const string &targetHero);
	void notifyOnlineKillReport(CharacterBase *slayer, CharacterBase *victim, uint32_t bounty = 0);
	void notifyOnlineTowerDestroyed(int towerCharId, const string &slayerName);
	void onUnitDamaged(CharacterBase *victim, CharacterBase *attacker, int realValue, int criticalValue);
	bool tryOnlineGearBuy(GearType type);
	bool tryOnlineGearSell(GearType type);

	bool _isSurrender;

	bool _enableGear;
	bool _isOugis2Game;
	bool _isHardCoreGame;
	bool _isRandomChar;
	bool _isOnlineGame = false;
	std::string _pendingOnlineGuardianName;

	bool isOnlineGame() const { return _isOnlineGame; }

	Group playerGroup;
	bool _isStarted;
	bool _isExiting;

	bool hasSpawnedGuardian(Group guardianGroup) const
	{
		return _hasSpawnedGuardian[guardianGroup == Group::Konoha ? 0 : 1];
	}

	const char *getGuardianGroup(Group guardianGroup) const
	{
		return guardianGroup == Group::Konoha ? TowerEnum::KonohaCenter : TowerEnum::AkatsukiCenter;
	}

	bool _isGear;
	bool _isPause;
	bool _isAutoMode = false;
	GearLayer *_gearLayer = nullptr;
	bool _gearIsOverlay = false; // online: shop drawn over the running match
	PauseLayer *_pauseLayer = nullptr;

	bool isAutoMode() const { return _isAutoMode; }
	void setAutoMode(bool enabled);
	// Re-apply AUTO mode to the unit the player currently drives after something cleared its AI
	// (Ino mind control ending, death while controlled, respawn, Random Deathmatch hero swap).
	void reapplyAutoMode(CharacterBase *unit);
	void toggleAutoMode();
	bool isPlayerManualInputBlocked() const;

	void clearAllFlogsMainTarget(CharacterBase *target);
	void clearAllUnitsMainTarget(CharacterBase *target);
	Hero *getTrainingComHero() const;
	bool switchTrainingComHero(const string &newHeroName);

	CREATE_FUNC(GameLayer);
	static constexpr float kTrainingArenaCenterX = 1536.0f;
	static constexpr float kTrainingEdgeMargin = 24.0f;
	static bool checkHasAnyMovement();
	// Musou wave tick (ModeMusou::spawnFrogWave).
	void updateMusouWaves(float dt);
	// Training, Musou and 1v1 play on one fixed screen around kTrainingArenaCenterX.
	static bool isSingleScreenMode();
	static int getMapCount();
	static void computeCameraBounds(const GameLayer *layer, float &minX, float &maxX, float &minY, float &maxY);
	static void getArenaBoundsX(const GameLayer *layer, float &outMinX, float &outMaxX, float edgeMargin = kTrainingEdgeMargin);

#if (CC_TARGET_PLATFORM == CC_PLATFORM_LINUX || CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
	static void keyEventHandle(GLFWwindow *window, int key, int scancode, int action, int modes);
#elif (CC_TARGET_PLATFORM == CC_PLATFORM_MAC)
	static void keyEventHandle(int key, int keyState);
#endif

private:
	void onEnter() override;
	void onExit() override;
	void keyBackClicked() override;

	Vec2 _cameraPanOffset = Vec2(0, 0);
	Vec2 _lastPanTouch = Vec2(0, 0);
	Vec2 _panStartTouch = Vec2(0, 0);
	bool _hasPanTouch = false;
	int _panTouchId = -1;
	bool _isCameraPanning = false;
	int _konohaTowerCount = 0;
	int _akatsukiTowerCount = 0;
	bool _hasKonohaTowerHit = false;
	bool _hasAkatsukiTowerHit = false;
	std::chrono::steady_clock::time_point _lastKonohaTowerHit;
	std::chrono::steady_clock::time_point _lastAkatsukiTowerHit;

	void ccTouchesBegan(CCSet *pTouches, CCEvent *pEvent);
	void ccTouchesMoved(CCSet *pTouches, CCEvent *pEvent);
	void ccTouchesEnded(CCSet *pTouches, CCEvent *pEvent);
	void ccTouchesCancelled(CCSet *pTouches, CCEvent *pEvent);

	void setKeyEventHandler();
	void removeKeyEventHandler();

#if (CC_TARGET_PLATFORM == CC_PLATFORM_LINUX || CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
	int _lastPressedMovementKey;
#elif (CC_TARGET_PLATFORM == CC_PLATFORM_MAC)
	int _lastPressedMovementKey;
#endif
#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
	static void LPFN_ACCELEROMETER_KEYHOOK(UINT message, WPARAM wParam, LPARAM lParam);
#endif

	void invokeAllCallbacks();

	inline Vec2 getCustomSpawnPoint(HeroData &data);

	bool isHUDInitialized = false;
	bool is4V4Mode = false;
	vector<OnHUDInitializedCallback> callbackssList;

	std::unique_ptr<BattleRuntimeSystem> _battleRuntimeSystem;
	std::unique_ptr<SpawnSystem> _spawnSystem;
	std::unique_ptr<SessionState> _sessionState;

	std::vector<Hero *> _onlineSlotHeroes;
	uint16_t _onlineNextFlogId = 1;
	uint32_t _onlineClientTick = 0;
	double _onlineLastInputSentSec = -1.0;
	double _onlineLastSnapshotSentSec = -1.0;
	int8_t _onlineJoyX = 0;
	int8_t _onlineJoyY = 0;
	int8_t _onlineLastSentJoyX = 0;
	int8_t _onlineLastSentJoyY = 0;
	uint16_t _onlinePendingBtnEdges = 0;
	bool _onlineBeginTriggered = false;
	bool _onlineMatchEnded = false;
	bool _onlineHostLostShown = false;
	uint16_t _onlineSyncedSec = 0xFFFF;
	uint16_t _onlineSyncedKKills = 0xFFFF;
	uint16_t _onlineSyncedAKills = 0xFFFF;
	uint32_t _onlineSnapTick = 0;
	ABType _onlinePredictedSkill = NAttack; // joiner: locally predicted skill awaiting host confirm
	double _onlinePredictedAt = -1.0;
	uint16_t _onlineNextUnitId = 1;
	// online-only state lives in GameLayer.cpp (isolation rule: no online types in headers)
	std::unique_ptr<OnlineSyncState> _onlineSync;
	std::string _onlineExitMessage; // shown on the Online menu after leaving the battle

	// Ougi CutIn + pause, shared by offline, the online host and joiners (OugiStart event)
	string ougiCutInName(CharacterBase *sender) const;
	void playOugiCutIn(CharacterBase *sender, const string &ougisName, Group group);
	static constexpr const char *kOugiCutInFallbackSound = "Audio/Effect/ougis.ogg";
	static string ougiCutInSound(const string &ougisName);

	void flushOnlineInput(double now);
	void applyOnlineHostInputs(double now);
	void syncOnlineRemoteToCom();
	void broadcastOnlineSnapshot();
	void applyOnlineSnapshots();
	void interpolateOnlineBodies(float dt);
	void processOnlineDamageBatches();
	// defined and instantiated only in GameLayer.cpp with the online snapshot types
	template <class Snapshot> void applyOnlineSnapshotHeader(const Snapshot &snap);
	template <class HeroSnap> void applyOnlineHeroSnap(const HeroSnap &hs, uint32_t snapTick);
	template <class TowerSnaps> void applyOnlineTowerSnaps(const TowerSnaps &towers);
	template <class FlogSnaps> void applyOnlineFlogSnaps(const FlogSnaps &flogs, uint32_t snapTick);
	template <class UnitSnaps> void applyOnlineUnitSnaps(const UnitSnaps &units, uint32_t snapTick);
	template <class UnitSnap> Hero *spawnOnlineUnit(const UnitSnap &us);
	template <class Frame> void sweepOnlineMissing(const Frame &frame);
	// returns true when a MatchEnd ended the battle
	bool processOnlineBattleEvents();
	void showOnlineExitBanner(const std::string &message);
};

#define BIND(funcName) std::bind(&funcName, this)
