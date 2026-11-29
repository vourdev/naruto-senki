#include "Defines.h"
#include "CharacterBase.h"
#include "GameLayer.h"
#include "BGLayer.h"
#include "HudLayer.h"
#include "StartMenu.h"
#include "Core/Provider.hpp"
#include "Core/Tower/Tower.hpp"
#include "Core/Warrior/Flog.hpp"
#include <algorithm>
#include "Data/CharacterRegistry.h"
#include "GameMode/GameModeImpl.h"
#include "UI/TrainingInspectorLayer.h"
#include "Constants/UiFlowKeys.hpp"
#include "Online/OnlineService.h"
#include "UI/NswosTheme.hpp"
#include "UI/NswosOptions.hpp"
#include "Systems/BattleRuntimeSystem.hpp"
#include "Systems/SpawnSystem.hpp"
#include "Systems/SessionState.hpp"

GameLayer *_gLayer = nullptr;
bool _isFullScreen = false;

bool isDummyAIDisabled()
{
	auto handler = getGameModeHandler();
	if (handler)
	{
		return !handler->isDummyAIEnabled();
	}
	return false;
}

void BattleRuntimeSystem::onGameStart(GameLayer *layer, bool skipInitFlogs, float flogSpawnDuration) const
{
	if (!layer)
		return;

	layer->_isStarted = true;
	layer->getHudLayer()->openingSprite->removeFromParent();
	layer->getHudLayer()->openingSprite = nullptr;
	layer->schedule(schedule_selector(GameLayer::checkBackgroundMusic), 2.0f);
	if (!layer->isOnlineGame() || online::OnlineService::get()->isHost())
	{
		layer->schedule(schedule_selector(GameLayer::updateGameTime), 1.0f);
	}
	if (!skipInitFlogs)
	{
		if (!layer->isOnlineGame() || online::OnlineService::get()->isHost())
		{
			layer->schedule(schedule_selector(GameLayer::addFlog), flogSpawnDuration);
			layer->initFlogs();
			layer->addFlog(0);
		}
		else
		{
			layer->initFlogs();
		}
	}

	layer->setKeyEventHandler();
	for (auto hero : layer->_CharacterArray)
	{
		hero->setWalkSpeed(hero->_originSpeed);
		if (hero->isCom())
		{
			extern GameMode s_GameMode;
			if (s_GameMode == GameMode::Training)
			{
				auto trainingHandler = dynamic_cast<ModeTraining *>(getGameModeHandler());
				if (trainingHandler && trainingHandler->dummyAIEnabled)
				{
					hero->doAI();
				}
				else
				{
					hero->unschedule(schedule_selector(CharacterBase::setAI));
					hero->idle();
				}
			}
			else
			{
				hero->doAI();
			}
		}
	}
	layer->checkHasAnyMovement();
}

void BattleRuntimeSystem::updateGameTime(GameLayer *layer) const
{
	if (!layer)
		return;

	layer->_second += 1;
	if (layer->_second == 60)
	{
		layer->_minute += 1;
		layer->_second = 0;
	}
	auto tempTime = format("{:02d}:{:02d}", layer->_minute, layer->_second);
	layer->getHudLayer()->gameClock->setString(tempTime.c_str());
	layer->setTotalTime(layer->getTotalTime() + 1);
}

void BattleRuntimeSystem::updateViewPoint(GameLayer *layer) const
{
	if (!layer || !layer->currentPlayer)
		return;

	Vec2 playerPoint;
	if (layer->ougisChar)
		playerPoint = layer->ougisChar->getPosition();
	else if (layer->controlChar)
		playerPoint = layer->controlChar->getPosition();
	else
		playerPoint = layer->currentPlayer->getPosition();

	if (!layer->ougisChar)
	{
		playerPoint = playerPoint + layer->_cameraPanOffset;
	}

	float minX = 0.0f, maxX = 0.0f, minY = 0.0f, maxY = 0.0f;
	GameLayer::computeCameraBounds(layer, minX, maxX, minY, maxY);
	float x = clampf(playerPoint.x, minX, maxX);
	// Vertically the camera stays on the ground lane (bottom of the map) like the original game;
	// only a manual drag (pan offset) moves it up. Following the hero's Y made the lane bottom drop
	// off screen on 448-480 px maps whenever the hero walked high or was knocked into the air.
	float panY = layer->ougisChar ? 0.0f : layer->_cameraPanOffset.y;
	float y = clampf(minY + panY, minY, maxY);
	layer->setPosition(Vec2(winSize.width * 0.5f - x, winSize.height * 0.5f - y));
}

void GameLayer::computeCameraBounds(const GameLayer *layer, float &minX, float &maxX, float &minY, float &maxY)
{
	float mapW = (layer && layer->currentMap)
					 ? layer->currentMap->getMapSize().width * layer->currentMap->getTileSize().width
					 : winSize.width;
	float mapH = (layer && layer->currentMap)
					 ? layer->currentMap->getMapSize().height * layer->currentMap->getTileSize().height
					 : winSize.height;

	extern GameMode s_GameMode;
	if (s_GameMode == GameMode::Training)
	{
		float trainMin = 960.0f + winSize.width * 0.5f;
		float trainMax = 2112.0f - winSize.width * 0.5f;
		if (trainMin <= trainMax)
		{
			minX = trainMin;
			maxX = trainMax;
		}
		else
		{
			minX = 1536.0f;
			maxX = 1536.0f;
		}
	}
	else
	{
		minX = winSize.width * 0.5f;
		maxX = MAX(minX, mapW - winSize.width * 0.5f);
	}

	minY = winSize.height * 0.5f;
	maxY = MAX(minY, mapH - winSize.height * 0.5f);
}

void SpawnSystem::initMatchUnits(GameLayer *layer) const
{
	if (!layer)
		return;
	layer->initTileMap();
	if (!layer->currentMap)
		return;
	layer->initEffects();
}

GameLayer::GameLayer()
{
	_battleRuntimeSystem = std::make_unique<BattleRuntimeSystem>();
	_spawnSystem = std::make_unique<SpawnSystem>();
	_sessionState = std::make_unique<SessionState>();

	mapId = 0;

	_isAttackButtonRelease = true;
	_isSkillFinish = true;

	_second = 0;
	_minute = 0;
	_playNum = 2;

	kEXPBound = 25;
	aEXPBound = 25;

	_isShacking = false;
	_isSurrender = false;
	_hasSpawnedGuardian[0] = false;
	_hasSpawnedGuardian[1] = false;
	_hasPreloadedGuardian = false;
	_returnToSelect = false;

	_isStarted = false;
	_isExiting = false;

	ougisChar = nullptr;
	controlChar = nullptr;

	_enableGear = true;
	_isOugis2Game = false;
	_isHardCoreGame = false;
	_isRandomChar = false;

	currentPlayer = nullptr;

	_isGear = false;
	_isPause = false;
	_isAutoMode = false;

#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
	_lastPressedMovementKey = -100;
#elif (CC_TARGET_PLATFORM == CC_PLATFORM_LINUX)
	_lastPressedMovementKey = -100;
	_window = GLView::sharedOpenGLView()->m_window;
#elif (CC_TARGET_PLATFORM == CC_PLATFORM_MAC)
	_lastPressedMovementKey = -100;
#endif
}

GameLayer::~GameLayer()
{
	_gLayer = nullptr;
	removeKeyEventHandler();
}

bool GameLayer::init()
{
	RETURN_FALSE_IF(!Layer::init());
	Texture2D::setDefaultAlphaPixelFormat(kCCTexture2DPixelFormat_RGBA8888);
	setTouchEnabled(true);

	_gLayer = this;
	auto handler = getGameModeHandler();
	const auto &gd = handler->gd;
	_enableGear = gd.enableGear;
	_isHardCoreGame = gd.isHardCore;
	_isRandomChar = gd.isRandomChar;
	_isOnlineGame = gd.isOnline;
	is4V4Mode = gd.use4v4SpawnLayout;
	playerGroup = gd.playerGroup;
	_hasPreloadedGuardian = handler->hasAnyTowers() &&
							(gd.isOnline
								 ? (gd.enemyGuardian || gd.teamGuardian)
								 : (nswos::options::isEnemyGuardianEnabled() || nswos::options::isTeamGuardianEnabled()));

	if (_isOnlineGame)
	{
		_onlineSlotHeroes.assign(online::kMaxSlots, nullptr);
		startOnlineBattleLoop();
	}

	return true;
}

void GameLayer::onEnter()
{
	if (_isExiting)
	{
		onLeft();
		return;
	}
	if (_returnToSelect)
	{
		onReturnToSelect();
		return;
	}

	if (currentPlayer && !ougisChar)
	{
		if (currentPlayer->getState() == State::WALK)
		{
			currentPlayer->idle();
		}
	}

	Layer::onEnter();

	if (_isSurrender)
	{
		onGameOver(false);
	}
}

void GameLayer::onExit()
{
	Layer::onExit();

	if (_isExiting)
	{
		_isExiting = false;
	}
}

void GameLayer::onHUDInitialized(const OnHUDInitializedCallback &callback)
{
	callbackssList.push_back(callback);
}

bool GameLayer::isHUDInit()
{
	return isHUDInitialized;
}

void GameLayer::initTileMap()
{
	setRand();
	int mapCount = getMapCount();
	if (mapCount == 0)
	{
		CCMessageBox("Not found any map", "[Error] Not found any map");
		return;
	}
	auto handler = getGameModeHandler();
	if (handler && handler->mapId > 0 && handler->mapId <= mapCount)
	{
		mapId = handler->mapId;
	}
	else
	{
		mapId = random(mapCount) + 1;
	}
	currentMap = TMXTiledMap::create(GetMapPath(mapId));
	addChild(currentMap, kMapOrder);
}

void GameLayer::initGard(Group guardianGroup)
{
	const int sideIdx = (guardianGroup == Group::Konoha) ? 0 : 1;
	if (_hasSpawnedGuardian[sideIdx])
		return;

	if (!_hasPreloadedGuardian)
	{
		addSprites(kGuardian_Han);
		addSprites(kGuardian_Roshi);
		KTools::prepareFileOGG(GuardianEnum::Han);
		KTools::prepareFileOGG(GuardianEnum::Roshi);
		_hasPreloadedGuardian = true;
	}

	string guardianName;
	for (auto *unit : _CharacterArray)
	{
		if (unit && unit->isGuardian())
		{
			guardianName = (unit->getName() == GuardianEnum::Roshi)
							   ? GuardianEnum::Han
							   : GuardianEnum::Roshi;
			break;
		}
	}
	if (!_pendingOnlineGuardianName.empty())
	{
		guardianName = _pendingOnlineGuardianName;
		_pendingOnlineGuardianName.clear();
	}
	else if (guardianName.empty())
	{
		setRand();
		guardianName = (random(2) == 0) ? GuardianEnum::Roshi : GuardianEnum::Han;
	}
	if (_isOnlineGame && online::OnlineService::get()->isHost())
	{
		online::BattleEvent ev;
		ev.kind = static_cast<uint8_t>(online::BattleEventKind::GuardianSpawn);
		ev.flags = (guardianGroup == Group::Konoha) ? 0 : 1;
		ev.name = guardianName;
		online::OnlineService::get()->broadcastBattleEvent(ev);
	}

	auto guardian = Provider::create(guardianName, Role::Com, guardianGroup);
	if (!guardian)
		return;

	if (guardianGroup == Group::Konoha)
	{
		guardian->setPosition(Vec2(272, 80));
		guardian->setSpawnPoint(Vec2(272, 80));
	}
	else
	{
		guardian->setPosition(Vec2(2800, 80));
		guardian->setSpawnPoint(Vec2(2800, 80));
		guardian->setFlipX(true);
		guardian->_isFlipped = true;
	}

	addChild(guardian, -guardian->getPositionY());
	guardian->setLV(6);
	guardian->setHPbar();
	guardian->setShadows();
	guardian->setCharId(_CharacterArray.size() + 1);

	guardian->idle();
	guardian->setSkillEffect("smk");

	guardian->doAI();

	_CharacterArray.push_back(guardian);
	if (_hudLayer)
		_hudLayer->addMapIcon(guardian);

	_hasSpawnedGuardian[sideIdx] = true;
}

void GameLayer::initHeros()
{
	_spawnSystem->initMatchUnits(this);
	if (currentMap == nullptr)
	{
		// initTileMap() failed (e.g. no map asset bundled). The error has
		// already been surfaced to the user via CCMessageBox; bail out here
		// instead of dereferencing the null tilemap below.
		return;
	}

	addSprites("UI/hpBar/hpBar.plist");

	auto handler = getGameModeHandler();
	auto herosDataVector = handler->getHerosArray();

	_isOugis2Game = true;

	// Spawn points come from the map's "object" layer (Konoha 0..2, Akatsuki 3..5).
	// A map without it (or with fewer than 6 points) used to bail out here and
	// leave the game stuck on Loading / crash later, so fall back to the stock layout.
	static const Vec2 kDefaultSpawns[MapPosCount * 2] = {
		Vec2(352, 128), Vec2(352, 32), Vec2(304, 80),
		Vec2(2688, 128), Vec2(2736, 80), Vec2(2688, 32)};
	TMXObjectGroup *group = currentMap->objectGroupNamed("object");
	CCArray *objectArray = group ? group->getObjects() : nullptr;
	if (!objectArray || objectArray->count() < MapPosCount * 2)
	{
		CCLOG("[GameLayer] map %d has no usable 'object' layer, using default spawn points", mapId);
		objectArray = nullptr;
	}

	// 4v4 spawn layout
	if (is4V4Mode)
	{
		auto &hero1 = herosDataVector.at(0);
		auto &hero5 = herosDataVector.at(4);

		hero1.setSpawnPoint(getCustomSpawnPoint(hero1));
		addHero(hero1, 1);

		hero5.setSpawnPoint(getCustomSpawnPoint(hero5));
		addHero(hero5, 5);
	}

	int i = 0;
	int konohaSpawnIdx = 0;
	int akatsukiSpawnIdx = 0;
	for (auto &data : herosDataVector)
	{
		if (data.isInit)
			continue;

		int &teamOrdinal = (data.group == Group::Konoha) ? konohaSpawnIdx : akatsukiSpawnIdx;
		if (teamOrdinal < MapPosCount)
		{
			int mapPos = (data.group == Group::Konoha ? 0 : MapPosCount) + teamOrdinal;
			if (objectArray && mapPos < static_cast<int>(objectArray->count()))
			{
				auto mapdict = (CCDictionary *)objectArray->objectAtIndex(mapPos);
				int x = ((CCString *)mapdict->objectForKey("x"))->intValue();
				int y = ((CCString *)mapdict->objectForKey("y"))->intValue();
				data.setSpawnPoint(Vec2(x, y));
			}
			else
			{
				data.setSpawnPoint(Vec2(kDefaultSpawns[mapPos % (MapPosCount * 2)]));
			}
		}
		else if (teamOrdinal == 3)
		{
			data.setSpawnPoint(data.group == Group::Konoha ? Vec2(432, 80) : Vec2(2608, 80));
		}
		else
		{
			data.setSpawnPoint(data.group == Group::Konoha ? Vec2(432, 112) : Vec2(2608, 112));
		}
		teamOrdinal++;

		if (is4V4Mode)
		{
			int id = i + 2;
			if (id >= 5)
				id++;
			addHero(data, id);
		}
		else
		{
			addHero(data, i + 1);
		}
		i++;
	}

	// Tower HP bar color depends on currentPlayer group, so towers must be
	// initialized after at least one hero/player is created.
	if (handler->enableKonohaTowers || handler->enableAkatsukiTowers)
	{
		initTower();
	}
	else if (currentMap)
	{
		if (auto towerLayer = currentMap->layerNamed("tower"))
			towerLayer->setVisible(false);
	}

	schedule(schedule_selector(GameLayer::updateViewPoint), 0.00f);
	if (!_isOnlineGame)
	{
		scheduleOnce(schedule_selector(GameLayer::playGameOpeningAnimation), 0.5f);
	}
}

Hero *GameLayer::addHero(const HeroData &data, int charId)
{
	auto *hero = addHero(data.name, data.role, data.group, data.spawnPoint, charId);
	if (hero)
	{
		hero->_onlineSlot = data.onlineSlot;
		hero->_isRemotePlayer = data.isRemoteHuman;
		hero->_isAttackButtonRelease = true;
		if (data.onlineSlot < _onlineSlotHeroes.size())
			_onlineSlotHeroes[data.onlineSlot] = hero;
	}
	return hero;
}

Hero *GameLayer::addHero(const string &name, Role role, Group group, Vec2 spawnPoint, int charId)
{
	auto hero = Provider::create(name, role, group);
	if (hero->isPlayer())
	{
		currentPlayer = hero;
	}
	hero->setPosition(spawnPoint);
	hero->setSpawnPoint(spawnPoint);
	// NOTE: Set all characters speed to zero. (Control movement before game real start)
	hero->setWalkSpeed(0);
	if (group == Group::Akatsuki)
	{
		hero->_isFlipped = true;
		hero->setFlipX(true);
	}
	hero->setHPbar();
	hero->setShadows();
	hero->idle();
	hero->setCharId(charId);
	hero->schedule(schedule_selector(CharacterBase::setRestore2), 1.0f);

	addChild(hero, -hero->getPositionY());
	_CharacterArray.push_back(hero);

	getGameModeHandler()->onCharacterInit(hero);
	return hero;
}

void GameLayer::playGameOpeningAnimation(float dt)
{
	getHudLayer()->playGameOpeningAnimation();

	setRand();
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice", true))
	{
		auto path = random(2) == 0 ? "Audio/Menu/battle_start1.ogg" : "Audio/Menu/battle_start.ogg";
		SimpleAudioEngine::sharedEngine()->playEffect(path);
	}

	scheduleOnce(schedule_selector(GameLayer::onGameStart), 0.75f);
}

void GameLayer::onGameStart(float dt)
{
	auto handler = getGameModeHandler();
	_battleRuntimeSystem->onGameStart(this, handler->skipInitFlogs, handler->flogSpawnDuration);

	getGameModeHandler()->onGameStart();
}

void GameLayer::initFlogs()
{
	addSprites("UI/hpBar/flogBar.plist");

	kName = FlogEnum::KotetsuFlog;
	aName = FlogEnum::FemalePainFlog;
}

void GameLayer::addFlog(float dt)
{
	auto KonohaFlogName = kName;
	auto AkatsukiFlogName = aName;

	int i;
	Flog *flog;
	float mainPosY;
	for (i = 0; i < kFlogCount; i++)
	{
		flog = Flog::create();
		flog->setID(KonohaFlogName, Role::Flog, Group::Konoha);
		if (_onlineNextFlogId == 0)
			_onlineNextFlogId = 1;
		flog->_onlineFlogId = _onlineNextFlogId++;
		if (i < kFlogCount / 2)
			mainPosY = (5.5 - i / 1.5) * 32;
		else
			mainPosY = (3.5 - i / 1.5) * 32;
		flog->_mainPosY = mainPosY;
		flog->setPosition(Vec2(13 * 32, flog->_mainPosY));
		flog->setHPbar();
		flog->idle();
		flog->doAI();
		_KonohaFlogArray.push_back(flog);
		addChild(flog, -int(flog->getPositionY()));
	}

	for (i = 0; i < kFlogCount; i++)
	{
		flog = Flog::create();
		flog->setID(AkatsukiFlogName, Role::Flog, Group::Akatsuki);
		if (_onlineNextFlogId == 0)
			_onlineNextFlogId = 1;
		flog->_onlineFlogId = _onlineNextFlogId++;
		if (i < kFlogCount / 2)
			mainPosY = (5.5 - i / 1.5) * 32;
		else
			mainPosY = (3.5 - i / 1.5) * 32;
		flog->_mainPosY = mainPosY;
		flog->setPosition(Vec2(83 * 32, flog->_mainPosY));
		flog->setHPbar();
		flog->idle();
		flog->doAI();
		_AkatsukiFlogArray.push_back(flog);
		addChild(flog, -flog->getPositionY());
	}
}

// NSWOS maps 1..30 each have their own tower art (tools/import_nswos_towers.py);
// other maps fall back to the 5 legacy tower sets.
int GameLayer::getTowerSheetId() const
{
	if (FileUtils::sharedFileUtils()->isFileExist(format("Unit/Tower/Tower{}.plist", mapId)))
		return mapId;
	return ((mapId - 1) % 5) + 1;
}

void GameLayer::initTower()
{
	auto handler = getGameModeHandler();
	if (!handler->enableKonohaTowers && !handler->enableAkatsukiTowers)
		return;

	addSprites(format("Unit/Tower/Tower{}.plist", getTowerSheetId()));

	TMXObjectGroup *metaGroup = currentMap->objectGroupNamed("meta");
	if (!metaGroup || !metaGroup->getObjects())
	{
		CCLOG("[GameLayer] map %d has no 'meta' layer, no towers spawned", mapId);
		return;
	}
	CCArray *metaArray = metaGroup->getObjects();
	Ref *pObject;
	int i = 0;

	CCARRAY_FOREACH(metaArray, pObject)
	{
		auto dict = (CCDictionary *)pObject;

		int metaX = ((CCString *)dict->objectForKey("x"))->intValue();
		int metaY = ((CCString *)dict->objectForKey("y"))->intValue();

		int metaWidth = ((CCString *)dict->objectForKey("width"))->intValue();
		int metaHeight = ((CCString *)dict->objectForKey("height"))->intValue();

		auto name = ((CCString *)dict->objectForKey("name"))->m_sString;

		char towerName[7] = "abcdef";
		strncpy(towerName, name.c_str(), 6);
		bool isKonohaTower = is_same(towerName, kGroupKonoha);
		if ((isKonohaTower && !handler->enableKonohaTowers) || (!isKonohaTower && !handler->enableAkatsukiTowers))
		{
			i++;
			continue;
		}

		Tower *tower = Tower::create();
		if (isKonohaTower)
		{
			tower->setID(name, Role::Tower, Group::Konoha);
		}
		else
		{
			tower->setID(name, Role::Tower, Group::Akatsuki);
			tower->setFlipX(true);
			tower->_isFlipped = true;
		}
		float posX = metaX + metaWidth / 2;
		float posY = metaY + metaHeight / 2;
		tower->setPosition(Vec2(posX, posY));
		tower->setSpawnPoint(Vec2(posX, posY));
		tower->setCharId(i + 1);

		if (i == 1 || i == 4)
		{
			if (is4V4Mode)
			{
				tower->setMaxHPValue(80000, false);
			}
			else
			{
				tower->setMaxHPValue(50000, false);
			}
			tower->setHPValue(tower->getMaxHP(), false);
		}
		tower->setHPbar();
		tower->_hpBar->setVisible(false);
		tower->idle();
		addChild(tower, -tower->getPositionY());

		_TowerArray.push_back(tower);
		i++;
	}

	_konohaTowerCount = 0;
	_akatsukiTowerCount = 0;
	for (auto tower : _TowerArray)
	{
		if (tower->isKonohaGroup())
			_konohaTowerCount++;
		else
			_akatsukiTowerCount++;
	}
}

void GameLayer::initEffects()
{
	addSprites("Effects/SkillEffect.plist");
	skillEffectBatch = SpriteBatchNode::create("Effects/SkillEffect.png");
	addChild(skillEffectBatch, kSkillEffectOrder);

	addSprites("Effects/DamageEffect.plist");
	damageEffectBatch = SpriteBatchNode::create("Effects/DamageEffect.png");
	addChild(damageEffectBatch, kDamageEffectOrder);

	addSprites("Effects/Shadows.plist");
	shadowBatch = SpriteBatchNode::create("Effects/Shadows.png");
	addChild(shadowBatch, kShadowOrder);
}

void GameLayer::updateGameTime(float dt)
{
	_battleRuntimeSystem->updateGameTime(this);
}

static bool isHudOverlayTouch(const Vec2 &loc)
{
	// Status bar / avatar / gear menu (top-left) and minimap / score / auto toggle (top-right)
	if (loc.x <= 125.0f && loc.y >= winSize.height - 95.0f)
		return true;
	if (loc.x >= winSize.width - 170.0f && loc.y >= winSize.height - 65.0f)
		return true;
	return false;
}

static Touch *findPanTouch(CCSet *pTouches, int panTouchId)
{
	if (!pTouches || pTouches->count() == 0)
		return nullptr;
	for (auto it = pTouches->begin(); it != pTouches->end(); ++it)
	{
		auto t = static_cast<Touch *>(*it);
		if (t && t->getID() == panTouchId)
			return t;
	}
	// Only the finger that started the pan may move or end it (a second finger lifting or moving
	// alone must not end the pan or make the camera jump).
	return nullptr;
}

void GameLayer::updateViewPoint(float dt)
{
	if (ougisChar || _isPause || _isGear)
	{
		_isCameraPanning = false;
		_hasPanTouch = false;
		_panTouchId = -1;
		if (ougisChar)
			_cameraPanOffset = Vec2(0, 0);
	}
	else if (!_isCameraPanning && (_cameraPanOffset.x != 0.0f || _cameraPanOffset.y != 0.0f))
	{
		const float safeDt = clampf(dt, 0.0f, 0.05f);
		const float decay = expf(-9.5f * safeDt);
		_cameraPanOffset.x *= decay;
		_cameraPanOffset.y *= decay;
		if (_cameraPanOffset.getLengthSq() < 1.0f)
			_cameraPanOffset = Vec2(0, 0);
	}

	_battleRuntimeSystem->updateViewPoint(this);

	if (s_GameMode == GameMode::Training)
	{
		for (auto hero : _CharacterArray)
		{
			if (hero && hero->isPlayer())
			{
				hero->setCKR(45000);
				hero->setCKR2(50000);
				hero->_isCanOugis1 = true;
				hero->_isCanOugis2 = true;
			}
		}
	}
}

void GameLayer::ccTouchesBegan(CCSet *pTouches, CCEvent *pEvent)
{
	if (!_isStarted || _isPause || _isGear || ougisChar || _hasPanTouch || !pTouches || pTouches->count() == 0)
		return;
	for (auto it = pTouches->begin(); it != pTouches->end(); ++it)
	{
		auto touch = static_cast<Touch *>(*it);
		if (!touch)
			continue;
		Vec2 loc = touch->getLocation();
		if (isHudOverlayTouch(loc))
			continue;
		_panStartTouch = loc;
		_lastPanTouch = loc;
		_panTouchId = touch->getID();
		_hasPanTouch = true;
		_isCameraPanning = false;
		break;
	}
}

void GameLayer::ccTouchesMoved(CCSet *pTouches, CCEvent *pEvent)
{
	if (!_hasPanTouch || !_isStarted || _isPause || _isGear || ougisChar || !currentMap || !currentPlayer || !pTouches || pTouches->count() == 0)
		return;
	auto touch = findPanTouch(pTouches, _panTouchId);
	if (!touch)
		return;

	Vec2 loc = touch->getLocation();
	if (!_isCameraPanning)
	{
		if ((loc - _panStartTouch).getLength() < 6.0f)
			return;
		_isCameraPanning = true;
		_lastPanTouch = loc;
		return;
	}

	Vec2 delta = loc - _lastPanTouch;
	_lastPanTouch = loc;

	Vec2 basePos = controlChar ? controlChar->getPosition() : currentPlayer->getPosition();
	float minX = 0.0f, maxX = 0.0f, minY = 0.0f, maxY = 0.0f;
	computeCameraBounds(this, minX, maxX, minY, maxY);

	// Horizontal panning only: the camera stays on the ground lane (see updateViewPoint).
	Vec2 target = Vec2(basePos.x, minY) + _cameraPanOffset - Vec2(delta.x * 1.25f, 0);
	target.x = clampf(target.x, minX, maxX);
	_cameraPanOffset = Vec2(target.x - basePos.x, 0);
}

void GameLayer::ccTouchesEnded(CCSet *pTouches, CCEvent *pEvent)
{
	if (!_hasPanTouch)
		return;
	if (!pTouches || pTouches->count() == 0 || findPanTouch(pTouches, _panTouchId))
	{
		_isCameraPanning = false;
		_hasPanTouch = false;
		_panTouchId = -1;
	}
}

void GameLayer::ccTouchesCancelled(CCSet *pTouches, CCEvent *pEvent)
{
	ccTouchesEnded(pTouches, pEvent);
}

void GameLayer::setTowerState(int charId)
{
	_hudLayer->setTowerState(charId);
}

void GameLayer::updateHudSkillButtons()
{
	_hudLayer->updateSkillButtons();
}

void GameLayer::setHPLose(float percent)
{
	if (_hudLayer)
		_hudLayer->setHPLose(percent);
}

void GameLayer::setCKRLose(bool isCRK2)
{
	if (_hudLayer)
		_hudLayer->setCKRLose(isCRK2);
}

void GameLayer::setReport(const string &slayer, const string &dead, uint32_t killNum)
{
	if (_hudLayer)
		_hudLayer->setReport(slayer, dead, killNum);
}

void GameLayer::resetStatusBar()
{
	_hudLayer->status_hpbar->setRotation(0);
}

void GameLayer::setCoin(const char *value)
{
	_hudLayer->setCoin(value);
}

void GameLayer::removeOugisMark(int type)
{
	ActionButton *btn = (type == 1) ? _hudLayer->skill4Button : _hudLayer->skill5Button;
	if (!btn)
		return;

	const bool wasLocked = (btn->lockLabel1 != nullptr || btn->ougismarkSprite != nullptr);
	if (btn->lockLabel1)
	{
		btn->lockLabel1->removeFromParent();
		btn->lockLabel1 = nullptr;
	}
	if (btn->ougismarkSprite)
	{
		btn->ougismarkSprite->setVisible(false);
		btn->ougismarkSprite->removeFromParentAndCleanup(true);
		btn->ougismarkSprite = nullptr;
	}
	btn->_isMarkVisable = false;
	if (!btn->clipper)
	{
		btn->setProgressMark();
		btn->updateProgressMark();
	}
	if (wasLocked)
	{
		constexpr int kOugiUnlockPulseTag = 9501;
		if (!btn->getActionByTag(kOugiUnlockPulseTag))
		{
			const float baseScale = btn->getScale() > 0.1f ? btn->getScale() : 1.0f;
			auto pulse = newSequence(
				ScaleTo::create(0.18f, baseScale * 1.1f),
				ScaleTo::create(0.18f, baseScale));
			pulse->setTag(kOugiUnlockPulseTag);
			btn->runAction(pulse);
		}
	}
}

bool GameLayer::hasTowersForGroup(Group group) const
{
	auto handler = getGameModeHandler();
	if (!handler)
		return false;
	return group == Group::Konoha ? handler->enableKonohaTowers : handler->enableAkatsukiTowers;
}

void GameLayer::recordTowerDamage(Group group)
{
	auto now = std::chrono::steady_clock::now();
	if (group == Group::Konoha)
	{
		_lastKonohaTowerHit = now;
		_hasKonohaTowerHit = true;
	}
	else
	{
		_lastAkatsukiTowerHit = now;
		_hasAkatsukiTowerHit = true;
	}
}

bool GameLayer::isLastTowerUnderAttack(Group group) const
{
	if (!hasTowersForGroup(group) || getTowerCount(group) != 1)
		return false;
	bool hasHit = (group == Group::Konoha) ? _hasKonohaTowerHit : _hasAkatsukiTowerHit;
	if (!hasHit)
		return false;
	auto last = (group == Group::Konoha) ? _lastKonohaTowerHit : _lastAkatsukiTowerHit;
	return std::chrono::duration<float>(std::chrono::steady_clock::now() - last).count() <= 3.0f;
}

float GameLayer::getFrontTowerX(Group group) const
{
	float x = -1;
	for (auto tower : _TowerArray)
	{
		if (tower->getGroup() != group || tower->getState() == State::DEAD)
			continue;
		float tx = tower->getPositionX();
		// Konoha pushes right, Akatsuki pushes left: the front tower is the one nearest the enemy.
		if (x < 0 || (group == Group::Konoha ? tx > x : tx < x))
			x = tx;
	}
	return x;
}

void GameLayer::checkTower()
{
	auto handler = getGameModeHandler();
	if (!handler->enableKonohaTowers && !handler->enableAkatsukiTowers)
		return;

	int konohaTowerCount = 0;
	int akatsukiTowerCount = 0;

	for (auto tower : _TowerArray)
	{
		if (tower->isKonohaGroup())
			konohaTowerCount++;
		else
			akatsukiTowerCount++;
	}

	_konohaTowerCount = konohaTowerCount;
	_akatsukiTowerCount = akatsukiTowerCount;

	if (konohaTowerCount == 2)
	{
		aName = FlogEnum::PainFlog;
		kEXPBound = 50;
	}
	else if (konohaTowerCount == 1)
	{
		aName = FlogEnum::ObitoFlog;
		kEXPBound = 100;
	}

	if (akatsukiTowerCount == 2)
	{
		kName = FlogEnum::IzumoFlog;
		aEXPBound = 50;
	}
	else if (akatsukiTowerCount == 1)
	{
		kName = FlogEnum::KakashiFlog;
		aEXPBound = 100;
	}

	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (hero->isNotCom())
			continue;

		if (hero->isKonohaGroup())
		{
			hero->battleCondiction = konohaTowerCount - akatsukiTowerCount;
			hero->isBaseDanger = (konohaTowerCount == 1);
		}
		else
		{
			hero->battleCondiction = akatsukiTowerCount - konohaTowerCount;
			// Match Konoha behavior in all tower modes rather than gating Akatsuki base defense on HardCore.
			hero->isBaseDanger = (akatsukiTowerCount == 1);
		}
	}

	if (konohaTowerCount == 0 || akatsukiTowerCount == 0)
	{
		if (_isOnlineGame && !online::OnlineService::get()->isHost())
			return;
		if (playerGroup == Group::Konoha)
			onGameOver(konohaTowerCount != 0);
		else
			onGameOver(akatsukiTowerCount != 0);
	}
}

void GameLayer::clearDoubleClick()
{
	if (_hudLayer->skill1Button->getDoubleSkill() &&
		_hudLayer->skill1Button->_clickNum >= 1)
	{
		_hudLayer->skill1Button->setFreezeAction(nullptr);
		_hudLayer->skill1Button->beganAnimation();
	}
}

bool GameLayer::isPlayerManualInputBlocked() const
{
	return _isAutoMode || (currentPlayer && currentPlayer->_isAI);
}

void GameLayer::setAutoMode(bool enabled)
{
	extern GameMode s_GameMode;
	if (_isOnlineGame || s_GameMode == GameMode::Training)
	{
		_isAutoMode = false;
		return;
	}
	if (!currentPlayer)
		return;
	// Do not activate player AI while Ino's mind-control owns an enemy unit.
	if (enabled && controlChar != nullptr)
		return;

	const bool changed = (_isAutoMode != enabled);
	_isAutoMode = enabled;
	_isAttackButtonRelease = true;
	currentPlayer->_isAttackButtonRelease = true;

	if (enabled)
	{
		if (_hudLayer && _hudLayer->_joyStick)
			_hudLayer->_joyStick->resetPosition();
		currentPlayer->_isAI = true;
		currentPlayer->unschedule(schedule_selector(CharacterBase::setAI));
		if (currentPlayer->getState() != State::DEAD)
			currentPlayer->doAI();
	}
	else
	{
		if (_hudLayer && _hudLayer->_joyStick)
			_hudLayer->_joyStick->resetPosition();
		currentPlayer->unschedule(schedule_selector(CharacterBase::setAI));
		currentPlayer->_isAI = false;
		currentPlayer->_aiHealState = CharacterBase::AIHealState::Normal;
		if (currentPlayer->getState() == State::WALK)
			currentPlayer->idle();
	}

	if (_hudLayer)
		_hudLayer->updateAutoButtonState(_isAutoMode, changed);
}

void GameLayer::reapplyAutoMode(CharacterBase *unit)
{
	if (!_isAutoMode || !unit || unit != currentPlayer || unit->getState() == State::DEAD)
		return;
	unit->_isAI = true;
	unit->unschedule(schedule_selector(CharacterBase::setAI));
	unit->doAI();
}

void GameLayer::toggleAutoMode()
{
	setAutoMode(!_isAutoMode);
}

void GameLayer::JoyStickRelease()
{
	_onlineJoyX = 0;
	_onlineJoyY = 0;
	if (isPlayerManualInputBlocked())
		return;
	if (currentPlayer->getState() == State::WALK)
	{
		currentPlayer->idle();
	}
}

void GameLayer::JoyStickUpdate(Vec2 direction)
{
	if (_isOnlineGame)
	{
		_onlineJoyX = static_cast<int8_t>(clamp(static_cast<int>(std::lround(direction.x * 100.0f)), -100, 100));
		_onlineJoyY = static_cast<int8_t>(clamp(static_cast<int>(std::lround(direction.y * 100.0f)), -100, 100));
	}
	if (isPlayerManualInputBlocked())
		return;
	if (!ougisChar)
	{
		// CCLOG("x:%f,y:%f",direction.x,direction.y);
		currentPlayer->walk(direction);
	}
}

void GameLayer::attackButtonClick(ABType type)
{
	if (isPlayerManualInputBlocked())
		return;
	if (type == NAttack)
	{
		_isAttackButtonRelease = false;
		if (currentPlayer)
			currentPlayer->_isAttackButtonRelease = false;
	}

	if (_isOnlineGame && !online::OnlineService::get()->isHost())
	{
		switch (type)
		{
		case NAttack: _onlinePendingBtnEdges |= online::kBtnNAttackClick; break;
		case SKILL1: _onlinePendingBtnEdges |= online::kBtnSkill1; break;
		case SKILL2: _onlinePendingBtnEdges |= online::kBtnSkill2; break;
		case SKILL3: _onlinePendingBtnEdges |= online::kBtnSkill3; break;
		case OUGIS1: _onlinePendingBtnEdges |= online::kBtnOugi1; break;
		case OUGIS2: _onlinePendingBtnEdges |= online::kBtnOugi2; break;
		case Item1:
			sendOnlineClientAction(static_cast<uint8_t>(online::ClientActionKind::UseItem), 0);
			break;
		default:
			break;
		}
		return;
	}

	if (type == Item1)
	{
		currentPlayer->setItem(type);
	}
	else
	{
		currentPlayer->attack(type);
	}
}

void GameLayer::gearButtonClick(GearType type)
{
	if (isPlayerManualInputBlocked())
		return;
	if (_isOnlineGame && !online::OnlineService::get()->isHost())
	{
		sendOnlineClientAction(static_cast<uint8_t>(online::ClientActionKind::UseGear), static_cast<uint8_t>(type));
		return;
	}
	currentPlayer->useGear(type);
}

void GameLayer::attackButtonRelease()
{
	_isAttackButtonRelease = true;
	if (currentPlayer)
		currentPlayer->_isAttackButtonRelease = true;
}

void GameLayer::onPause()
{
	if (_isPause)
		return;

	_isPause = true;
	RenderTexture *snapshoot = RenderTexture::create(winSize.width, winSize.height);
	Scene *f = Director::sharedDirector()->getRunningScene();
	Ref *pObject = f->getChildren()->objectAtIndex(0);
	BGLayer *bg = (BGLayer *)pObject;
	snapshoot->begin();
	bg->visit();

	visit();
	snapshoot->end();

	Scene *pscene = Scene::create();
	PauseLayer *layer = PauseLayer::create(snapshoot);
	pscene->addChild(layer);
	Director::sharedDirector()->pushScene(pscene);
}

void GameLayer::resumeFromPause()
{
	if (!_isPause)
		return;

	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM"))
	{
		SimpleAudioEngine::sharedEngine()->resumeBackgroundMusic();
	}
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		SimpleAudioEngine::sharedEngine()->resumeAllEffects();
	}

	Director::sharedDirector()->popScene();
	_isPause = false;
}

void GameLayer::onGear()
{
	extern GameMode s_GameMode;
	if (s_GameMode != GameMode::Training && !_enableGear)
		return;
	if (_isGear)
		return;
	_isGear = true;

	RenderTexture *snapshoot = RenderTexture::create(winSize.width, winSize.height);
	Scene *f = Director::sharedDirector()->getRunningScene();
	Ref *pObject = f->getChildren()->objectAtIndex(0);
	BGLayer *bg = (BGLayer *)pObject;
	snapshoot->begin();
	bg->visit();

	visit();
	snapshoot->end();

	Scene *pscene = Scene::create();
	extern GameMode s_GameMode;
	if (s_GameMode == GameMode::Training)
	{
		auto layer = TrainingInspectorLayer::create(snapshoot);
		pscene->addChild(layer);
	}
	else
	{
		GearLayer *layer = GearLayer::create(snapshoot);
		_gearLayer = layer;
		layer->updatePlayerGear();
		pscene->addChild(layer);
	}
	Director::sharedDirector()->pushScene(pscene);
}

void GameLayer::onGameOver(bool isWin)
{
	if (_isOnlineGame)
	{
		if (_onlineMatchEnded)
			return;
		_onlineMatchEnded = true;
		unschedule(schedule_selector(GameLayer::updateOnlineBattle));
		if (online::OnlineService::get()->isHost())
		{
			const uint16_t teamKills = (_hudLayer && _hudLayer->KonoLabel) ? to_int(_hudLayer->KonoLabel->getString()) : 0;
			const uint16_t enemyKills = (_hudLayer && _hudLayer->AkaLabel) ? to_int(_hudLayer->AkaLabel->getString()) : 0;
			const uint16_t konohaKills = (playerGroup == Group::Konoha) ? teamKills : enemyKills;
			const uint16_t akatsukiKills = (playerGroup == Group::Konoha) ? enemyKills : teamKills;
			const bool konohaWin = (playerGroup == Group::Konoha) ? isWin : !isWin;
			const uint16_t totalSec = static_cast<uint16_t>(getTotalTime());
			online::OnlineService::get()->finishHostMatch(konohaWin, konohaKills, akatsukiKills, totalSec);

			online::BattleEvent ev;
			ev.kind = static_cast<uint8_t>(online::BattleEventKind::MatchEnd);
			ev.arg1 = konohaKills;
			ev.arg2 = akatsukiKills;
			ev.flags = konohaWin ? 1 : 0;
			online::OnlineService::get()->broadcastBattleEvent(ev);
		}
	}
	removeKeyEventHandler();

	if (_isPause)
	{
		_isPause = false;
		Director::sharedDirector()->popScene();
	}
	if (_isGear)
	{
		_isGear = false;
		Director::sharedDirector()->popScene();
	}

	RenderTexture *snapshoot = RenderTexture::create(winSize.width, winSize.height);
	Scene *f = Director::sharedDirector()->getRunningScene();
	Ref *pObject = f->getChildren()->objectAtIndex(0);
	BGLayer *bg = (BGLayer *)pObject;
	snapshoot->begin();
	bg->visit();
	visit();
	snapshoot->end();

	getGameModeHandler()->Internal_GameOver();

	Scene *pscene = Scene::create();
	GameOver *layer = GameOver::create(snapshoot);
	layer->setWin(isWin);
	pscene->addChild(layer);
	Director::sharedDirector()->pushScene(pscene);
}

void GameLayer::cleanupMatchResources(bool endAudioEngine)
{
	CCNotificationCenter::sharedNotificationCenter()->purgeNotificationCenter();

	unscheduleUpdate();
	unscheduleAllSelectors();
	if (_hudLayer)
	{
		_hudLayer->unscheduleUpdate();
		_hudLayer->unscheduleAllSelectors();
	}

	CCArray *childArray = getChildren();
	Ref *pObject;
	CCARRAY_FOREACH(childArray, pObject)
	{
		auto ac = (Node *)pObject;
		ac->unscheduleUpdate();
		ac->unscheduleAllSelectors();
	}

	LoadLayer::unloadAllCharsIMG(_CharacterArray);
	if (getGameModeHandler()->hasAnyTowers())
	{
		removeSprites(format("Unit/Tower/Tower{}.plist", getTowerSheetId()));
	}

	if (_hasPreloadedGuardian)
	{
		removeSprites(kGuardian_Han);
		removeSprites(kGuardian_Roshi);
		KTools::prepareFileOGG(GuardianEnum::Han, true);
		KTools::prepareFileOGG(GuardianEnum::Roshi, true);
		_hasPreloadedGuardian = false;
	}

	KTools::prepareFileOGG("Effect", true);
	KTools::prepareFileOGG("Ougis", true);

	_CharacterArray.clear();
	_TowerArray.clear();
	_KonohaFlogArray.clear();
	_AkatsukiFlogArray.clear();

	removeSprites("UI.plist");
	removeSprites("Map.plist");

	if (endAudioEngine)
	{
		SimpleAudioEngine::sharedEngine()->end();
	}
	else
	{
		SimpleAudioEngine::sharedEngine()->stopBackgroundMusic(true);
		SimpleAudioEngine::sharedEngine()->stopAllEffects();
	}
}

void GameLayer::onLeft()
{
	_isExiting = false;
	unschedule(schedule_selector(GameLayer::updateOnlineBattle));
	const bool wasOnline = _isOnlineGame;
	if (wasOnline)
		online::OnlineService::get()->leave();
	cleanupMatchResources(true);
	lua_call_func(wasOnline ? UiFlowKeys::kEnterOnlineMenu : UiFlowKeys::kOnGameOver);
}

void GameLayer::onReturnToSelect()
{
	_returnToSelect = false;
	// HudLayer::onEnter runs after this (HUD is added after GameLayer): keep it from
	// re-activating buttons whose sprite sheets cleanup is about to unload
	_isExiting = true;
	removeKeyEventHandler();
	cleanupMatchResources(false);

	auto handler = getGameModeHandler();
	if (handler)
	{
		handler->Internal_GameOver();
		handler->setOldCheats(Cheats);
		handler->init();
	}

	extern GameMode s_GameMode;
	auto pStack = get_luastack;
	auto state = pStack->getLuaState();
	lua_getglobal(state, UiFlowKeys::kEnterSelectLayer);
	pStack->pushInt(s_GameMode);
	pStack->pushBoolean(isCustomSelectMode(s_GameMode));
	pStack->executeFunction(2);
}

void GameLayer::checkBackgroundMusic(float dt)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM"))
	{
		if (!SimpleAudioEngine::sharedEngine()->isBackgroundMusicPlaying())
		{
			if (!_isHardCoreGame)
			{
				SimpleAudioEngine::sharedEngine()->playBackgroundMusic(BATTLE_MUSIC);
			}
			else
			{
				int id = (mapId - 1) > 4 ? 4 : (mapId - 1);
				int trackNum = 1 + id * 3;
				if (_playNum == 0)
				{
					trackNum = 2 + id * 3;
					_playNum++;
				}
				else if (_playNum == 1)
				{
					trackNum = 3 + id * 3;
					_playNum++;
				}
				else
				{
					trackNum = 1 + id * 3;
					_playNum = 0;
				}
				auto track = format("Audio/Music/Battle{}.ogg", trackNum);
				if (!FileUtils::sharedFileUtils()->isFileExist(track.c_str()))
					track = BATTLE_MUSIC;
				SimpleAudioEngine::sharedEngine()->playBackgroundMusic(track.c_str(), false);
			}
		}
	}
}

void GameLayer::setOugis(CharacterBase *sender)
{
	if (_isOnlineGame && (!sender || !sender->isPlayer()))
		return;

	if (!_hudLayer->ougisLayer)
	{
		if (!_isOnlineGame)
		{
			ougisChar = sender;

			CCArray *childArray = getChildren();
			Ref *pObject;
			CCARRAY_FOREACH(childArray, pObject)
			{
				auto object = (Node *)pObject;
				object->pauseSchedulerAndActions();
			}
			pauseSchedulerAndActions();

			updateViewPoint(0.01f);

			blend = LayerColor::create(ccc4(0, 0, 0, 200), winSize.width, winSize.height);
			blend->setPosition(Vec2(-getPositionX(), -getPositionY()));
			addChild(blend, 1000);
			auto flash = LayerColor::create(ccc4(255, 255, 255, 150), winSize.width, winSize.height);
			flash->setPosition(Vec2(-getPositionX(), -getPositionY()));
			addChild(flash, 1001);
			flash->runAction(newSequence(FadeTo::create(0.15f, 0), CCRemoveSelf::create()));
			sender->setZOrder(2000);
		}
		else
		{
			ougisChar = nullptr;
			blend = nullptr;
		}

		string ougisName = sender->getName();
		if (sender->getName() == HeroEnum::Guy && sender->_skillChangeBuffValue == 17)
		{
			ougisName = "MG";
		}
		else if ((ougisName == HeroEnum::ImmortalSasuke || ougisName == HeroEnum::SasukeRinnegan) &&
				 !FileUtils::sharedFileUtils()->isFileExist(format("Audio/Ougis/{}_ougis.ogg", ougisName)))
		{
			// legacy fallback: units without their own ougi clip use SasukeImmortal's
			ougisName = HeroEnum::SasukeImmortal;
		}
		else if (ougisName == HeroEnum::SageNaruto)
		{
			ougisName = HeroEnum::NarutoSage;
		}
		else if (ougisName == HeroEnum::RikudoNaruto)
		{
			ougisName = HeroEnum::NarutoRikudo;
		}
		else if (ougisName == HeroEnum::SageJiraiya)
		{
			ougisName = HeroEnum::JiraiyaSage;
		}

		if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
		{
			string ougisSfx = format("Audio/Ougis/{}_ougis.ogg", ougisName);
			if (FileUtils::sharedFileUtils()->isFileExist(ougisSfx))
			{
				SimpleAudioEngine::sharedEngine()->playEffect(ougisSfx.c_str());
			}
		}

		_hudLayer->setOugis(ougisName, sender->getGroup());
	}
}

void GameLayer::removeOugis()
{
	if (_isOnlineGame)
	{
		ougisChar = nullptr;
		blend = nullptr;
		return;
	}
	if (ougisChar)
		ougisChar->setZOrder(-ougisChar->getPositionY());
	CCArray *childArray = getChildren();
	Ref *pObject;
	CCARRAY_FOREACH(childArray, pObject)
	{
		auto object = (Node *)pObject;
		object->resumeSchedulerAndActions();
	}
	resumeSchedulerAndActions();

	if (blend)
	{
		blend->removeFromParent();
		blend = nullptr;
	}
	ougisChar = nullptr;
}

#if (CC_TARGET_PLATFORM == CC_PLATFORM_MAC)
extern "C" void MacKeyboard_register();
extern "C" void MacKeyboard_unregister();
#endif

void GameLayer::setKeyEventHandler()
{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
	Director::sharedDirector()->getOpenGLView()->setAccelerometerKeyHook((GLView::LPFN_ACCELEROMETER_KEYHOOK)(&GameLayer::LPFN_ACCELEROMETER_KEYHOOK));
#elif (CC_TARGET_PLATFORM == CC_PLATFORM_LINUX)
	glfwSetKeyCallback(_window, keyEventHandle);
#elif (CC_TARGET_PLATFORM == CC_PLATFORM_MAC)
	MacKeyboard_register();
#endif
}

void GameLayer::removeKeyEventHandler()
{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
	Director::sharedDirector()->getOpenGLView()->setAccelerometerKeyHook(nullptr);
#elif (CC_TARGET_PLATFORM == CC_PLATFORM_LINUX)
	glfwSetKeyCallback(_window, nullptr);
#elif (CC_TARGET_PLATFORM == CC_PLATFORM_MAC)
	MacKeyboard_unregister();
#endif
}

int GameLayer::getMapCount()
{
	int index = 1;
	int mapCount = 0;
	auto fileUtils = FileUtils::sharedFileUtils();
	while (fileUtils->isFileExist(format("Maps/{}.tmx", index++).c_str()))
		mapCount++;
	const int kMaxStandardMaps = 30;
	mapCount = std::min(mapCount, kMaxStandardMaps);
	CCLOG("===== Found %d maps (capped to %d) =====", mapCount, kMaxStandardMaps);
	return mapCount;
}

void GameLayer::invokeAllCallbacks()
{
	isHUDInitialized = true;
	if (callbackssList.size() > 0)
	{
		for (auto &callback : callbackssList)
			callback();
		callbackssList.clear();
	}
}

Vec2 GameLayer::getCustomSpawnPoint(HeroData &data)
{
	data.isInit = true;
	return data.group == Group::Konoha ? Vec2(432, 80) : Vec2(2608, 80);
}

void GameLayer::clearAllFlogsMainTarget(CharacterBase *target)
{
	UnitEx::clearMainTarget(target, _KonohaFlogArray);
	UnitEx::clearMainTarget(target, _AkatsukiFlogArray);
}

void GameLayer::clearAllUnitsMainTarget(CharacterBase *target)
{
	clearAllFlogsMainTarget(target);
	UnitEx::clearMainTarget(target, _AkatsukiFlogArray);
}

#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32 || CC_TARGET_PLATFORM == CC_PLATFORM_LINUX)

#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
#define isPressed(__KEY__) _isPressed(__KEY__)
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
#define isPressed(__KEY__) glfwGetKey(_window, __KEY__)
#endif

/**
 * Use __W __S __D __A control when to force move
 */
#define MOVE(__W, __S, __D, __A, name, keyState)                                    \
	{                                                                               \
		if (keyState)                                                               \
			_gLayer->_lastPressedMovementKey = name;                                \
		else if (_gLayer->_lastPressedMovementKey == name)                          \
			_gLayer->_lastPressedMovementKey = -100;                                \
		int horizontal;                                                             \
		int vertical;                                                               \
		if (__W)                                                                    \
		{                                                                           \
			vertical = (isPressed(KEY_W) ? 1 : -1);                                 \
		}                                                                           \
		else if (__S)                                                               \
		{                                                                           \
			vertical = (isPressed(KEY_S) ? -1 : 1);                                 \
		}                                                                           \
		else                                                                        \
		{                                                                           \
			vertical = (isPressed(KEY_W) ? 1 : -1) + (isPressed(KEY_S) ? -1 : 1);   \
			vertical = abs(vertical) > 1 ? vertical / 2 : vertical;                 \
		}                                                                           \
		if (__D)                                                                    \
		{                                                                           \
			horizontal = (isPressed(KEY_D) ? 1 : -1);                               \
		}                                                                           \
		else if (__A)                                                               \
		{                                                                           \
			horizontal = (isPressed(KEY_A) ? -1 : 1);                               \
		}                                                                           \
		else                                                                        \
		{                                                                           \
			horizontal = (isPressed(KEY_D) ? 1 : -1) + (isPressed(KEY_A) ? -1 : 1); \
			horizontal = abs(horizontal) > 1 ? horizontal / 2 : horizontal;         \
		}                                                                           \
		if (horizontal != 0 || vertical != 0)                                       \
		{                                                                           \
			if (!_gLayer->ougisChar)                                                \
				_gLayer->currentPlayer->walk(Vec2(horizontal, vertical));           \
		}                                                                           \
		else if (_gLayer->currentPlayer->getState() == State::WALK)                 \
		{                                                                           \
			_gLayer->_lastPressedMovementKey = -100;                                \
			_gLayer->currentPlayer->idle();                                         \
		}                                                                           \
		break;                                                                      \
	}

#define ON_GEAR_BY(__ID__, __KEY_STATE__)                                     \
	if (_gLayer->_isGear && __KEY_STATE__)                                    \
	{                                                                         \
		auto &gearBtns = _gLayer->_gearLayer->_screwLayer->getGearBtnArray(); \
		if (gearBtns.size() >= __ID__ - 1)                                    \
		{                                                                     \
			auto gear_btn = gearBtns.at(__ID__ - 1);                          \
			if (gear_btn)                                                     \
				gear_btn->click();                                            \
		}                                                                     \
	}                                                                         \
	break;

bool GameLayer::checkHasAnyMovement()
{
	if (_gLayer)
	{
		if (_gLayer->_lastPressedMovementKey != -100)
		{
			keyEventHandle(_window, _gLayer->_lastPressedMovementKey, 0, 1, 0);
			return true;
		}
	}
	return false;
}

/** NOTE: Impl key listener */
void GameLayer::keyEventHandle(GLFWwindow *window, int key, int scancode, int keyState, int mods)
{
	// NOTE: only attack button can hold
	//  Other keys is only click
	if (keyState == 2 && key != KEY_J)
		return;
	if (_gLayer && _gLayer->isAutoMode())
	{
		if (key == KEY_J && !keyState)
			_gLayer->_isAttackButtonRelease = true;
		bool allowInAuto = (key == KEY_ESCAPE || key == KEY_ENTER || key == KEY_SPACE ||
							(_gLayer->_isGear && (key == KEY_B || (key >= KEY_1 && key <= KEY_9) || (key >= KEY_KP_1 && key <= KEY_KP_9))));
		if (!allowInAuto)
			return;
	}
	switch (key)
	{
	case KEY_W:
		// case KEY_UP:
		MOVE(keyState, 0, 0, 0, KEY_W, keyState);
	case KEY_S:
		// case KEY_DOWN:
		MOVE(0, keyState, 0, 0, KEY_S, keyState);
	case KEY_A:
		// case KEY_LEFT:
		MOVE(0, 0, keyState, 0, KEY_A, keyState);
	case KEY_D:
		// case KEY_RIGHT:
		MOVE(0, 0, 0, keyState, KEY_D, keyState);
	case KEY_J:
		if (keyState)
			_gLayer->_hudLayer->nAttackButton->click();
		else
		{
			_gLayer->_isAttackButtonRelease = true;
			if (_gLayer->currentPlayer)
				_gLayer->currentPlayer->_isAttackButtonRelease = true;
		}
		break;
	case KEY_L: // Ramen button
		if (keyState)
			_gLayer->_hudLayer->item1Button->click();
		break;
	case KEY_H: // Ougis 2 buttons
		if (keyState)
			_gLayer->_hudLayer->skill5Button->click();
		break;
	case KEY_K: // Ougis 1 buttons
		if (keyState)
			_gLayer->_hudLayer->skill4Button->click();
		break;
	case KEY_U: // skill 1
		if (keyState)
			_gLayer->_hudLayer->skill1Button->click();
		break;
	case KEY_I: // skill 2
		if (keyState)
			_gLayer->_hudLayer->skill2Button->click();
		break;
	case KEY_O: // skill 3
		if (keyState)
			_gLayer->_hudLayer->skill3Button->click();
		break;
		// Gear buttons
	case KEY_1:
	case KEY_KP_1:
		ON_GEAR_BY(1, keyState);
	case KEY_2:
	case KEY_KP_2:
		ON_GEAR_BY(2, keyState);
	case KEY_3:
	case KEY_KP_3:
		ON_GEAR_BY(3, keyState);
	case KEY_4:
	case KEY_KP_4:
		ON_GEAR_BY(4, keyState);
	case KEY_5:
	case KEY_KP_5:
		ON_GEAR_BY(5, keyState);
	case KEY_6:
	case KEY_KP_6:
		ON_GEAR_BY(6, keyState);
	case KEY_7:
	case KEY_KP_7:
		ON_GEAR_BY(7, keyState);
	case KEY_8:
	case KEY_KP_8:
		ON_GEAR_BY(8, keyState);
	case KEY_9:
	case KEY_KP_9:
		ON_GEAR_BY(9, keyState);
	case KEY_0:
	case KEY_KP_0:
		break;
	/* Item buttons */
	// Item 1 & Purchase
	case KEY_B:
		if (keyState)
		{
			if (_gLayer->_isGear)
				_gLayer->_gearLayer->confirmPurchase();
			else
				_gLayer->_hudLayer->getItem3Button()->click();
		}
		break;
	// Item 2
	case KEY_N:
		if (keyState)
			_gLayer->_hudLayer->getItem4Button()->click();
		break;
	// Item 3
	case KEY_M:
		if (keyState)
			_gLayer->_hudLayer->getItem2Button()->click();
		break;
	case KEY_ESCAPE:
	case KEY_ENTER:
		if (keyState && _gLayer->_isStarted == true)
		{
			if (_gLayer->_isPause)
			{
				_gLayer->resumeFromPause();
			}
			else if (_gLayer->_isGear)
			{
				Director::sharedDirector()->popScene();
				_gLayer->_isGear = false;
			}
			else
			{
				_gLayer->onPause(); // enter pause menu
			}
		}
		break;
	case KEY_SPACE:
		if (_gLayer->_enableGear && _gLayer->_isStarted && keyState && !_gLayer->_isPause)
		{
			if (_gLayer->_isGear)
			{
				Director::sharedDirector()->popScene();
				_gLayer->_isGear = false;
			}
			else
			{
				_gLayer->onGear(); // enter gear shop
			}
		}
		break;
	case KEY_F11:
		// if (keyState)
		// {
		// 	// SET_FULL_SCREEN_MODE(_window, _isFullScreen);
		// 	GLFWmonitor *monitor = glfwGetPrimaryMonitor();
		// 	if (nullptr == monitor)
		// 	{
		// 		return;
		// 	}
		// 	const GLFWvidmode *videoMode = glfwGetVideoMode(monitor);
		// 	int width, height;
		// 	glfwGetWindowSize(_window, &width, &height);
		// 	if (_isFullScreen)
		// 	{
		// 		glfwSetWindowMonitor(_window, nullptr, videoMode->width / 2, videoMode->height / 2, WIDTH, HEIGHT, videoMode->refreshRate);
		// 		glfwSetWindowPos(_window,
		// 						 (videoMode->width - WIDTH) / 2,
		// 						 (videoMode->height - HEIGHT) * 0.35f);
		// 	}
		// 	else
		// 	{
		// 		glfwSetWindowMonitor(_window, nullptr, 0, 0, videoMode->width, videoMode->height, videoMode->refreshRate);
		// 		Director::sharedDirector()->getOpenGLView()->updateFrameSize(videoMode->width,videoMode->height);
		// 	}
		// 	_isFullScreen = !_isFullScreen;
		// }
		break;
	}
}

#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)

void GameLayer::LPFN_ACCELEROMETER_KEYHOOK(UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_SYSKEYDOWN:
	case WM_KEYDOWN:
		keyEventHandle(nullptr, wParam, 0, 1, 0);
		break;
	case WM_SYSKEYUP:
	case WM_KEYUP:
		keyEventHandle(nullptr, wParam, 0, 0, 0);
		break;
	}
}

#endif

#endif

#if (CC_TARGET_PLATFORM == CC_PLATFORM_MAC)

static bool s_macKeyState[256] = {};

#define isPressed(__KEY__) ((__KEY__) < 256 && s_macKeyState[__KEY__])

#define MOVE_MAC(__W, __S, __D, __A, name, keyState)                                    \
	{                                                                               \
		if (keyState)                                                               \
			_gLayer->_lastPressedMovementKey = name;                                \
		else if (_gLayer->_lastPressedMovementKey == name)                          \
			_gLayer->_lastPressedMovementKey = -100;                                \
		int horizontal;                                                             \
		int vertical;                                                               \
		if (__W)                                                                    \
		{                                                                           \
			vertical = (isPressed(KEY_W) ? 1 : -1);                                \
		}                                                                           \
		else if (__S)                                                               \
		{                                                                           \
			vertical = (isPressed(KEY_S) ? -1 : 1);                                \
		}                                                                           \
		else                                                                        \
		{                                                                           \
			vertical = (isPressed(KEY_W) ? 1 : -1) + (isPressed(KEY_S) ? -1 : 1);  \
			vertical = abs(vertical) > 1 ? vertical / 2 : vertical;                \
		}                                                                           \
		if (__D)                                                                    \
		{                                                                           \
			horizontal = (isPressed(KEY_D) ? 1 : -1);                              \
		}                                                                           \
		else if (__A)                                                               \
		{                                                                           \
			horizontal = (isPressed(KEY_A) ? -1 : 1);                              \
		}                                                                           \
		else                                                                        \
		{                                                                           \
			horizontal = (isPressed(KEY_D) ? 1 : -1) + (isPressed(KEY_A) ? -1 : 1); \
			horizontal = abs(horizontal) > 1 ? horizontal / 2 : horizontal;        \
		}                                                                           \
		if (horizontal != 0 || vertical != 0)                                       \
		{                                                                           \
			if (!_gLayer->ougisChar)                                                \
				_gLayer->currentPlayer->walk(Vec2(horizontal, vertical));           \
		}                                                                           \
		else if (_gLayer->currentPlayer->getState() == State::WALK)                 \
		{                                                                           \
			_gLayer->_lastPressedMovementKey = -100;                                \
			_gLayer->currentPlayer->idle();                                         \
		}                                                                           \
		break;                                                                      \
	}

void GameLayer::keyEventHandle(int key, int keyState)
{
	if (!_gLayer || !_gLayer->currentPlayer)
		return;

	if (key >= 0 && key < 256)
		s_macKeyState[key] = (keyState != 0);

	if (_gLayer->isAutoMode())
	{
		if (key == KEY_J && !keyState)
			_gLayer->_isAttackButtonRelease = true;
		bool allowInAuto = (key == KEY_ESCAPE || key == KEY_ENTER || key == KEY_SPACE ||
							(_gLayer->_isGear && (key == KEY_B || key == KEY_1 || key == KEY_2 || key == KEY_3 || key == KEY_KP_1 || key == KEY_KP_2 || key == KEY_KP_3)));
		if (!allowInAuto)
			return;
	}

	switch (key)
	{
	case KEY_W:
		MOVE_MAC(keyState, 0, 0, 0, KEY_W, keyState);
	case KEY_S:
		MOVE_MAC(0, keyState, 0, 0, KEY_S, keyState);
	case KEY_A:
		MOVE_MAC(0, 0, keyState, 0, KEY_A, keyState);
	case KEY_D:
		MOVE_MAC(0, 0, 0, keyState, KEY_D, keyState);
	case KEY_J:
		if (keyState)
			_gLayer->_hudLayer->nAttackButton->click();
		else
		{
			_gLayer->_isAttackButtonRelease = true;
			if (_gLayer->currentPlayer)
				_gLayer->currentPlayer->_isAttackButtonRelease = true;
		}
		break;
	case KEY_L:
		if (keyState)
			_gLayer->_hudLayer->item1Button->click();
		break;
	case KEY_H:
		if (keyState)
			_gLayer->_hudLayer->skill5Button->click();
		break;
	case KEY_K:
		if (keyState)
			_gLayer->_hudLayer->skill4Button->click();
		break;
	case KEY_U:
		if (keyState)
			_gLayer->_hudLayer->skill1Button->click();
		break;
	case KEY_I:
		if (keyState)
			_gLayer->_hudLayer->skill2Button->click();
		break;
	case KEY_O:
		if (keyState)
			_gLayer->_hudLayer->skill3Button->click();
		break;
	case KEY_1: case KEY_KP_1:
		if (_gLayer->_isGear && keyState) { auto &gb = _gLayer->_gearLayer->_screwLayer->getGearBtnArray(); if (gb.size()>=1 && gb.at(0)) gb.at(0)->click(); } break;
	case KEY_2: case KEY_KP_2:
		if (_gLayer->_isGear && keyState) { auto &gb = _gLayer->_gearLayer->_screwLayer->getGearBtnArray(); if (gb.size()>=2 && gb.at(1)) gb.at(1)->click(); } break;
	case KEY_3: case KEY_KP_3:
		if (_gLayer->_isGear && keyState) { auto &gb = _gLayer->_gearLayer->_screwLayer->getGearBtnArray(); if (gb.size()>=3 && gb.at(2)) gb.at(2)->click(); } break;
	case KEY_B:
		if (keyState) { if (_gLayer->_isGear) _gLayer->_gearLayer->confirmPurchase(); else _gLayer->_hudLayer->getItem3Button()->click(); } break;
	case KEY_N:
		if (keyState) _gLayer->_hudLayer->getItem4Button()->click(); break;
	case KEY_M:
		if (keyState) _gLayer->_hudLayer->getItem2Button()->click(); break;
	case KEY_SPACE:
		if (_gLayer->_enableGear && _gLayer->_isStarted && keyState && !_gLayer->_isPause)
		{
			if (_gLayer->_isGear)
			{
				Director::sharedDirector()->popScene();
				_gLayer->_isGear = false;
			}
			else
			{
				_gLayer->onGear();
			}
		}
		break;
	case KEY_ESCAPE: case KEY_ENTER:
		if (keyState && _gLayer->_isStarted)
		{
			if (_gLayer->_isPause) { _gLayer->resumeFromPause(); }
			else if (_gLayer->_isGear) { Director::sharedDirector()->popScene(); _gLayer->_isGear = false; }
			else { _gLayer->onPause(); }
		}
		break;
	}
}

bool GameLayer::checkHasAnyMovement()
{
	if (_gLayer && _gLayer->_lastPressedMovementKey != -100)
	{
		keyEventHandle(_gLayer->_lastPressedMovementKey, 1);
		return true;
	}
	return false;
}

#elif !(CC_TARGET_PLATFORM == CC_PLATFORM_WIN32 || CC_TARGET_PLATFORM == CC_PLATFORM_LINUX)
bool GameLayer::checkHasAnyMovement()
{
	if (_gLayer && _gLayer->_isStarted && _gLayer->currentPlayer &&
		_gLayer->currentPlayer->getWalkSpeed() > 0 &&
		!_gLayer->isPlayerManualInputBlocked() && !_gLayer->ougisChar &&
		_gLayer->_hudLayer && _gLayer->_hudLayer->_joyStick &&
		_gLayer->_hudLayer->_joyStick->isHoldingDirection())
	{
		_gLayer->JoyStickUpdate(_gLayer->_hudLayer->_joyStick->getDirection());
		return true;
	}
	return false;
}
#endif

namespace
{
constexpr int kOnlineWaitingBannerTag = 9481;
constexpr int kOnlineHostLostBannerTag = 9482;

std::vector<online::InputSample> &onlineInputHistory()
{
	static std::vector<online::InputSample> s_history;
	return s_history;
}

uint16_t encodeHeroFlags(CharacterBase *hero)
{
	uint16_t f = 0;
	if (hero->_isFlipped) f |= (1u << 0);
	if (hero->_isVisable) f |= (1u << 1);
	if (hero->_isArmored) f |= (1u << 2);
	if (hero->_isInvincible) f |= (1u << 3);
	if (hero->getState() == State::DEAD) f |= (1u << 4);
	if (hero->_isAllAttackLocked || hero->_isOnlySkillLocked) f |= (1u << 5);
	return f;
}
} // namespace

bool GameLayer::isOnlineHost() const
{
	return _isOnlineGame && online::OnlineService::get()->isHost();
}

bool GameLayer::isOnlineGuardianEnabled(Group guardianGroup) const
{
	const bool isEnemySide = (guardianGroup != playerGroup);
	const auto &gd = getGameModeHandler()->gd;
	return isEnemySide ? gd.enemyGuardian : gd.teamGuardian;
}

void GameLayer::notifyOnlineActionCast(CharacterBase *unit, ABType type)
{
	if (!unit || !isOnlineHost() || unit->_onlineSlot == 255)
		return;
	online::BattleEvent ev;
	ev.kind = static_cast<uint8_t>(online::BattleEventKind::ActionCast);
	ev.slotIndex = unit->_onlineSlot;
	ev.arg1 = static_cast<uint16_t>(type);
	ev.arg2 = ++unit->_onlineActionSeq;
	ev.x = unit->getPositionX();
	ev.y = unit->getPositionY();
	ev.flags = unit->_isFlipped ? 1 : 0;
	online::OnlineService::get()->broadcastBattleEvent(ev);
}

void GameLayer::notifyOnlineTransform(CharacterBase *unit, const string &targetHero)
{
	if (!unit || !isOnlineHost() || unit->_onlineSlot == 255)
		return;
	online::BattleEvent ev;
	ev.kind = static_cast<uint8_t>(online::BattleEventKind::Transform);
	ev.slotIndex = unit->_onlineSlot;
	ev.x = unit->getPositionX();
	ev.y = unit->getPositionY();
	ev.name = targetHero;
	online::OnlineService::get()->broadcastBattleEvent(ev);
}

void GameLayer::notifyOnlineKillReport(CharacterBase *slayer, CharacterBase *victim)
{
	if (!slayer || !victim || !isOnlineHost())
		return;
	online::BattleEvent ev;
	ev.kind = static_cast<uint8_t>(online::BattleEventKind::KillReport);
	ev.slotIndex = slayer->_onlineSlot;
	ev.arg1 = victim->_onlineSlot;
	ev.arg2 = static_cast<uint16_t>(slayer->getKillNum());
	ev.flags = victim->isGuardian() ? 1 : 0;
	ev.name = slayer->getName();
	ev.extra = victim->getName();
	online::OnlineService::get()->broadcastBattleEvent(ev);
}

void GameLayer::notifyOnlineTowerDestroyed(int towerCharId, const string &slayerName)
{
	if (!isOnlineHost())
		return;
	online::BattleEvent ev;
	ev.kind = static_cast<uint8_t>(online::BattleEventKind::TowerDestroyed);
	ev.arg1 = static_cast<uint16_t>(towerCharId);
	ev.name = slayerName;
	online::OnlineService::get()->broadcastBattleEvent(ev);
}

bool GameLayer::tryOnlineGearBuy(GearType type)
{
	if (!_isOnlineGame || isOnlineHost() || !currentPlayer)
		return false;
	const uint32_t cost = (static_cast<uint32_t>(type) % 3 == 0) ? 500u : 1000u;
	if (currentPlayer->getGearArray().size() >= 3 || currentPlayer->getCoin() < cost)
		return false;
	sendOnlineClientAction(static_cast<uint8_t>(online::ClientActionKind::BuyGear), static_cast<uint8_t>(type));
	return true;
}

bool GameLayer::tryOnlineGearSell(GearType type)
{
	if (!_isOnlineGame || isOnlineHost() || !currentPlayer)
		return false;
	sendOnlineClientAction(static_cast<uint8_t>(online::ClientActionKind::SellGear), static_cast<uint8_t>(type));
	return true;
}

void GameLayer::startOnlineBattleLoop()
{
	_onlineBeginTriggered = false;
	_onlineMatchEnded = false;
	_onlineHostLostShown = false;
	_onlineNextFlogId = 1;
	_onlineClientTick = 0;
	_onlineLastInputSentSec = -1.0;
	_onlineLastSnapshotSentSec = -1.0;
	_onlineJoyX = 0;
	_onlineJoyY = 0;
	_onlineLastSentJoyX = 0;
	_onlineLastSentJoyY = 0;
	_onlinePendingBtnEdges = 0;
	_onlineSyncedSec = 0xFFFF;
	_onlineSyncedKKills = 0xFFFF;
	_onlineSyncedAKills = 0xFFFF;
	onlineInputHistory().clear();
	schedule(schedule_selector(GameLayer::updateOnlineBattle), 0.0f);
}

void GameLayer::sendOnlineClientAction(uint8_t kind, uint8_t arg)
{
	if (_isOnlineGame && !online::OnlineService::get()->isHost())
	{
		online::OnlineService::get()->sendClientAction(kind, arg);
	}
}

void GameLayer::handleOnlineGearRefresh()
{
	if (_hudLayer)
		_hudLayer->updateGears();
	if (_isGear && _gearLayer)
		_gearLayer->updatePlayerGear();
}

void GameLayer::updateOnlineBattle(float dt)
{
	(void)dt;
	if (!_isOnlineGame)
		return;
	auto *svc = online::OnlineService::get();
	if (!svc->active() && !_onlineHostLostShown && !_onlineMatchEnded)
	{
		// Lost host session cleanly
		_onlineHostLostShown = true;
		if (_hudLayer && !_hudLayer->getChildByTag(kOnlineHostLostBannerTag))
		{
			auto lbl = CCLabelBMFont::create("Host disconnected", nswos::kFont);
			lbl->setScale(0.55f * nswos::K);
			lbl->setColor(ccc3(255, 110, 100));
			lbl->setPosition(Vec2(winSize.width * 0.5f, winSize.height * 0.62f));
			lbl->setTag(kOnlineHostLostBannerTag);
			_hudLayer->addChild(lbl, 5200);
		}
		runAction(newSequence(
			DelayTime::create(1.8f),
			CallFunc::create([this]() {
				_isExiting = true;
				onLeft();
			})));
		return;
	}

	// Process reliable lifecycle/connection events
	const auto events = svc->poll();
	for (const auto &se : events)
	{
		if (se.type == "hostLost" && !_onlineHostLostShown && !_onlineMatchEnded)
		{
			_onlineHostLostShown = true;
			if (_hudLayer && !_hudLayer->getChildByTag(kOnlineHostLostBannerTag))
			{
				auto lbl = CCLabelBMFont::create("Host disconnected", nswos::kFont);
				lbl->setScale(0.55f * nswos::K);
				lbl->setColor(ccc3(255, 110, 100));
				lbl->setPosition(Vec2(winSize.width * 0.5f, winSize.height * 0.62f));
				lbl->setTag(kOnlineHostLostBannerTag);
				_hudLayer->addChild(lbl, 5200);
			}
			runAction(newSequence(
				DelayTime::create(1.8f),
				CallFunc::create([this]() {
					_isExiting = true;
					onLeft();
				})));
			return;
		}
		else if (se.type == "playerLeft" && svc->isHost() && se.playerId >= 0)
		{
			online::GoBattle gb;
			if (svc->goBattle(gb))
			{
				for (const auto &slot : gb.lineup)
				{
					if (slot.playerId == static_cast<uint8_t>(se.playerId) &&
						slot.slotIndex < _onlineSlotHeroes.size())
					{
						Hero *hero = _onlineSlotHeroes[slot.slotIndex];
						if (hero && hero->isRemotePlayer())
						{
							hero->_isRemotePlayer = false;
							hero->_isAttackButtonRelease = true;
							if (hero->getState() != State::DEAD)
								hero->doAI();

							online::BattleEvent ev;
							ev.kind = static_cast<uint8_t>(online::BattleEventKind::PlayerToCom);
							ev.slotIndex = slot.slotIndex;
							svc->broadcastBattleEvent(ev);
						}
					}
				}
			}
		}
	}

	// Load barrier before opening countdown
	if (!_onlineBeginTriggered)
	{
		if (_hudLayer && !_hudLayer->getChildByTag(kOnlineWaitingBannerTag) && !svc->isMatchBegun())
		{
			auto waitLbl = CCLabelBMFont::create("Waiting for players...", nswos::kFont);
			waitLbl->setScale(0.50f * nswos::K);
			waitLbl->setColor(ccc3(255, 225, 130));
			waitLbl->setPosition(Vec2(winSize.width * 0.5f, winSize.height * 0.62f));
			waitLbl->setTag(kOnlineWaitingBannerTag);
			_hudLayer->addChild(waitLbl, 5200);
		}
		if (svc->isMatchBegun())
		{
			if (_hudLayer)
				_hudLayer->removeChildByTag(kOnlineWaitingBannerTag, true);
			_onlineBeginTriggered = true;
			_onlineLastInputSentSec = svc->nowSec();
			_onlineLastSnapshotSentSec = svc->nowSec();
			playGameOpeningAnimation(0.0f);
		}
		return;
	}

	if (!_isStarted || _onlineMatchEnded)
		return;

	const double now = svc->nowSec();

	if (svc->isHost())
	{
		// 1. Apply remote human UDP inputs
		for (size_t s = 0; s < _onlineSlotHeroes.size(); ++s)
		{
			Hero *hero = _onlineSlotHeroes[s];
			if (!hero || !hero->isRemotePlayer())
				continue;
			auto *rc = svc->remoteController(static_cast<uint8_t>(s));
			if (!rc)
				continue;
			const auto step = rc->drainStep(now);
			if (!step.hasInput)
				continue;

			hero->_isAttackButtonRelease = !step.nAttackHeld;
			if (!hero->_isControlled && hero->getState() != State::DEAD)
			{
				if (step.edgePressed & online::kBtnSkill1)
				{
					if (hero->_isCanSkill1) hero->attack(SKILL1);
				}
				else if (step.edgePressed & online::kBtnSkill2)
				{
					if (hero->_isCanSkill2) hero->attack(SKILL2);
				}
				else if (step.edgePressed & online::kBtnSkill3)
				{
					if (hero->_isCanSkill3) hero->attack(SKILL3);
				}
				else if (step.edgePressed & online::kBtnOugi1)
				{
					if (hero->_isCanOugis1 && hero->getCKR() >= 15000) hero->attack(OUGIS1);
				}
				else if (step.edgePressed & online::kBtnOugi2)
				{
					if (hero->_isCanOugis2 && hero->getCKR2() >= 25000) hero->attack(OUGIS2);
				}
				else if (step.edgePressed & online::kBtnNAttackClick)
				{
					hero->attack(NAttack);
				}

				if (step.edgePressed & online::kBtnItem1)
				{
					if (hero->_isCanItem1 && hero->getCoin() >= 50)
						hero->setItem(Item1);
				}

				if (step.joyX != 0 || step.joyY != 0)
				{
					hero->walk(Vec2(step.joyX / 100.0f, step.joyY / 100.0f));
				}
				else if (hero->getState() == State::WALK)
				{
					hero->idle();
				}
				if (step.nAttackHeld && hero->isFreeState())
				{
					hero->attack(NAttack);
				}
			}
		}

		// 2. Apply reliable client actions (Shop / Gear / Item)
		const auto actions = svc->pollClientActions();
		if (!actions.empty())
		{
			online::GoBattle gb;
			svc->goBattle(gb);
			for (const auto &cq : actions)
			{
				Hero *hero = (cq.slotIndex < _onlineSlotHeroes.size()) ? _onlineSlotHeroes[cq.slotIndex] : nullptr;
				if (!hero)
				{
					for (const auto &slot : gb.lineup)
					{
						if (slot.playerId == cq.playerId && slot.slotIndex < _onlineSlotHeroes.size())
						{
							hero = _onlineSlotHeroes[slot.slotIndex];
							break;
						}
					}
				}
				if (!hero || !hero->isHumanPlayer())
					continue;
				const auto kind = static_cast<online::ClientActionKind>(cq.kind);
				if (kind == online::ClientActionKind::BuyGear)
				{
					hero->setGear(static_cast<GearType>(cq.arg));
				}
				else if (kind == online::ClientActionKind::SellGear)
				{
					hero->removeGear(static_cast<GearType>(cq.arg), true);
				}
				else if (kind == online::ClientActionKind::UseGear)
				{
					const auto gt = static_cast<GearType>(cq.arg);
					const auto &gears = hero->getGearArray();
					if (std::find(gears.begin(), gears.end(), gt) != gears.end())
						hero->useGear(gt);
				}
				else if (kind == online::ClientActionKind::UseItem)
				{
					if (hero->_isCanItem1 && hero->getCoin() >= 50)
						hero->setItem(Item1);
				}
			}
		}

		// 3. Broadcast authoritative BattleSnapshot at 20 Hz
		if (_onlineLastSnapshotSentSec < 0.0 || (now - _onlineLastSnapshotSentSec) >= 0.05)
		{
			_onlineLastSnapshotSentSec = now;
			online::BattleSnapshot snap;
			snap.gameSeconds = static_cast<uint16_t>(getTotalTime());
			const uint16_t teamKills = (_hudLayer && _hudLayer->KonoLabel) ? to_int(_hudLayer->KonoLabel->getString()) : 0;
			const uint16_t enemyKills = (_hudLayer && _hudLayer->AkaLabel) ? to_int(_hudLayer->AkaLabel->getString()) : 0;
			snap.konohaKills = (playerGroup == Group::Konoha) ? teamKills : enemyKills;
			snap.akatsukiKills = (playerGroup == Group::Konoha) ? enemyKills : teamKills;

			for (size_t s = 0; s < _onlineSlotHeroes.size(); ++s)
			{
				Hero *hero = _onlineSlotHeroes[s];
				if (!hero)
					continue;
				online::HeroSnap hs;
				hs.slotIndex = static_cast<uint8_t>(s);
				hs.x = hero->getPositionX();
				hs.y = hero->getPositionY();
				hs.hp = hero->getHP();
				hs.maxHp = hero->getMaxHP();
				hs.ckr = hero->getCKR();
				hs.ckr2 = hero->getCKR2();
				hs.coin = hero->getCoin();
				hs.lv = static_cast<uint8_t>(hero->getLV());
				hs.state = static_cast<uint8_t>(hero->getState());
				hs.flags = encodeHeroFlags(hero);
				hs.actionSeq = hero->_onlineActionSeq;
				hs.killNum = static_cast<uint8_t>(std::min<uint32_t>(255, hero->getKillNum()));
				hs.deadNum = static_cast<uint8_t>(std::min<uint32_t>(255, hero->_deadNum));
				hs.flogNum = static_cast<uint8_t>(std::min<uint32_t>(255, hero->_flogNum));
				hs.rebornSec = static_cast<uint8_t>(std::clamp(hero->rebornLabelTime, 0, 255));
				const auto &gears = hero->getGearArray();
				for (size_t g = 0; g < 3; ++g)
					hs.gears[g] = (g < gears.size()) ? static_cast<uint8_t>(gears[g]) : 255;
				snap.heroes.push_back(hs);
			}

			for (auto *tower : _TowerArray)
			{
				if (!tower)
					continue;
				online::TowerSnap ts;
				ts.towerIdx = static_cast<uint8_t>(tower->getCharId());
				ts.hp = tower->getHP();
				ts.maxHp = tower->getMaxHP();
				ts.destroyed = (tower->getState() == State::DEAD || tower->getHP() == 0);
				snap.towers.push_back(ts);
			}

			auto appendFlogs = [&](const std::vector<Flog *> &arr, uint8_t grp) {
				for (auto *flog : arr)
				{
					if (!flog || flog->getState() == State::DEAD)
						continue;
					if (snap.flogs.size() >= 24)
						break;
					online::FlogSnap fs;
					fs.flogId = flog->_onlineFlogId;
					fs.group = grp;
					fs.x = flog->getPositionX();
					fs.y = flog->getPositionY();
					fs.hp = flog->getHP();
					fs.maxHp = flog->getMaxHP();
					fs.state = static_cast<uint8_t>(flog->getState());
					fs.flipX = flog->_isFlipped;
					snap.flogs.push_back(fs);
				}
			};
			appendFlogs(_KonohaFlogArray, 0);
			appendFlogs(_AkatsukiFlogArray, 1);

			svc->broadcastSnapshot(snap);
		}
		return;
	}

	// Client puppet mode:
	// 1. Transmit local PlayerInput (30 Hz or immediate edge/axis change, 3-sample UDP buffer)
	const bool axisChanged = (_onlineJoyX != _onlineLastSentJoyX || _onlineJoyY != _onlineLastSentJoyY);
	const bool dueInput = (_onlineLastInputSentSec < 0.0 || (now - _onlineLastInputSentSec) >= (1.0 / 30.0));
	if (axisChanged || _onlinePendingBtnEdges != 0 || dueInput)
	{
		_onlineLastInputSentSec = now;
		_onlineLastSentJoyX = _onlineJoyX;
		_onlineLastSentJoyY = _onlineJoyY;

		online::InputSample sample;
		sample.tick = ++_onlineClientTick;
		sample.joyX = _onlineJoyX;
		sample.joyY = _onlineJoyY;
		sample.buttons = _onlinePendingBtnEdges;
		if (!_isAttackButtonRelease)
			sample.buttons |= online::kBtnNAttackHold;
		_onlinePendingBtnEdges = 0;

		onlineInputHistory().push_back(sample);
		if (onlineInputHistory().size() > 3)
			onlineInputHistory().erase(onlineInputHistory().begin());
		svc->sendInput(onlineInputHistory());
	}

	// 2. Reconcile authoritative state from latest BattleSnapshot
	const auto snaps = svc->pollSnapshots();
	if (!snaps.empty())
	{
		const auto &snap = snaps.back();
		if (snap.gameSeconds != _onlineSyncedSec)
		{
			_onlineSyncedSec = snap.gameSeconds;
			_minute = snap.gameSeconds / 60;
			_second = snap.gameSeconds % 60;
			if (_hudLayer && _hudLayer->gameClock)
			{
				const int hh = _minute / 60;
				const int mm = _minute % 60;
				_hudLayer->gameClock->setString(format("{:02d}:{:02d}:{:02d}", hh, mm, _second).c_str());
			}
		}

		if (snap.konohaKills != _onlineSyncedKKills || snap.akatsukiKills != _onlineSyncedAKills)
		{
			_onlineSyncedKKills = snap.konohaKills;
			_onlineSyncedAKills = snap.akatsukiKills;
			if (_hudLayer && _hudLayer->KonoLabel && _hudLayer->AkaLabel)
			{
				const uint16_t teamKills = (playerGroup == Group::Konoha) ? snap.konohaKills : snap.akatsukiKills;
				const uint16_t enemyKills = (playerGroup == Group::Konoha) ? snap.akatsukiKills : snap.konohaKills;
				_hudLayer->KonoLabel->setString(to_cstr(teamKills));
				_hudLayer->AkaLabel->setString(to_cstr(enemyKills));
				_hudLayer->updateKillScoreLayout();
			}
		}

		for (const auto &hs : snap.heroes)
		{
			Hero *hero = (hs.slotIndex < _onlineSlotHeroes.size()) ? _onlineSlotHeroes[hs.slotIndex] : nullptr;
			if (!hero)
				continue;

			const uint32_t prevLv = hero->getLV();
			const uint32_t prevCkr = hero->getCKR();
			const uint32_t prevCkr2 = hero->getCKR2();
			while (hero->getLV() < hs.lv)
			{
				hero->setLV(hero->getLV() + 1);
				hero->updateDataByLVOnly();
			}
			if (hero->getLV() != prevLv)
			{
				const uint32_t minExp = (hero->getLV() > 1) ? (hero->getLV() - 1) * 500u : 0u;
				if (hero->getEXP() < minExp)
					hero->setEXP(minExp);
				if (hero->_hpBar)
				{
					if (auto *frame = getSpriteFrame("hp_bottom{}.png", hero->getLV()))
						hero->_hpBar->setBottomFrame(frame);
				}
			}

			const uint32_t prevCoin = hero->getCoin();
			hero->setMaxHPValue(hs.maxHp, false);
			hero->setHPValue(hs.hp, false);
			hero->setCKR(hs.ckr);
			hero->setCKR2(hs.ckr2);
			hero->setCoin(hs.coin);
			hero->setKillNum(hs.killNum);
			hero->_deadNum = hs.deadNum;
			hero->_flogNum = hs.flogNum;

			const bool flipX = (hs.flags & (1u << 0)) != 0;
			const bool visible = (hs.flags & (1u << 1)) != 0;
			const bool armored = (hs.flags & (1u << 2)) != 0;
			const bool invinc = (hs.flags & (1u << 3)) != 0;
			const bool isDead = (hs.flags & (1u << 4)) != 0;
			const bool ougiLocked = (hs.flags & (1u << 5)) != 0;

			hero->_isArmored = armored;
			hero->_isInvincible = invinc;
			if (hero->_isVisable != visible)
			{
				hero->_isVisable = visible;
				if (visible)
				{
					hero->setOpacity(255);
					hero->setVisible(true);
				}
				else if (hero->isPlayer() || hero->getGroup() == playerGroup)
				{
					hero->setOpacity(150);
					hero->setVisible(true);
				}
				else
				{
					hero->setVisible(false);
				}
				if (hero->_hpBar) hero->_hpBar->setVisible(visible);
				if (hero->_shadow) hero->_shadow->setVisible(visible);
			}
			(void)ougiLocked;

			if (isDead && hero->getState() != State::DEAD)
			{
				hero->rebornLabelTime = hs.rebornSec;
				hero->dead();
			}
			else if (isDead)
			{
				// dead without the skull/timer (died through another path, or the indicator was
				// cleared by a transform): rebuild it before syncing the seconds
				if (!hero->hasRebornIndicator() && hero->isNotGuardian())
				{
					hero->rebornLabelTime = hs.rebornSec;
					hero->ensureRebornIndicator();
				}
				hero->syncOnlineRebornSeconds(hs.rebornSec);
			}
			else if (!isDead && hero->getState() == State::DEAD)
			{
				hero->cancelActionFinishCheck();
				hero->stopAllActions();
				hero->reborn(0.0f);
				hero->setPosition(Vec2(hs.x, hs.y));
			}

			if (!isDead)
			{
				const float dx = hs.x - hero->getPositionX();
				const float dy = hs.y - hero->getPositionY();
				const float d2 = dx * dx + dy * dy;
				if (hero == currentPlayer)
				{
					const bool localMoving = (_onlineJoyX != 0 || _onlineJoyY != 0 || hero->getState() == State::WALK);
					if (localMoving)
					{
						// Keep local movement prediction fluid while still correcting severe desync
						if (d2 > 160.0f * 160.0f)
							hero->setPosition(Vec2(hs.x, hs.y));
						else if (d2 > 88.0f * 88.0f)
							hero->setPosition(Vec2(hero->getPositionX() + dx * 0.18f, hero->getPositionY() + dy * 0.18f));
						if (_onlineJoyX == 0 && d2 > 88.0f * 88.0f)
						{
							hero->_isFlipped = flipX;
							hero->setFlipX(flipX);
						}
					}
					else
					{
						if (d2 > 140.0f * 140.0f)
							hero->setPosition(Vec2(hs.x, hs.y));
						else if (d2 > 10.0f * 10.0f)
							hero->setPosition(Vec2(hero->getPositionX() + dx * 0.35f, hero->getPositionY() + dy * 0.35f));
						hero->_isFlipped = flipX;
						hero->setFlipX(flipX);
					}
				}
				else
				{
					if (d2 > 96.0f * 96.0f)
						hero->setPosition(Vec2(hs.x, hs.y));
					else
						hero->setPosition(Vec2(hero->getPositionX() + dx * 0.45f, hero->getPositionY() + dy * 0.45f));
					hero->_isFlipped = flipX;
					hero->setFlipX(flipX);
					const State targetState = static_cast<State>(hs.state);
					if (targetState == State::IDLE && hero->getState() == State::WALK)
						hero->idle();
					else if (targetState == State::WALK && hero->getState() == State::IDLE)
						hero->walk(Vec2(flipX ? -1.0f : 1.0f, 0.0f));
				}
				reorderChild(hero, -hero->getPositionY());
			}

			hero->updateHpBar();

			// Reconcile equipped gears
			std::vector<GearType> serverGears;
			for (int g = 0; g < 3; ++g)
			{
				if (hs.gears[g] < 12)
					serverGears.push_back(static_cast<GearType>(hs.gears[g]));
			}
			auto &curGears = hero->getGearArray();
			if (serverGears != curGears)
			{
				const bool had10 = std::find(curGears.begin(), curGears.end(), GearType::Gear10) != curGears.end();
				curGears = serverGears;
				bool has05 = false;
				bool has10 = false;
				for (auto gt : curGears)
				{
					if (gt == GearType::Gear00) hero->_isCanGear00 = true;
					else if (gt == GearType::Gear03) hero->_isCanGear03 = true;
					else if (gt == GearType::Gear05) has05 = true;
					else if (gt == GearType::Gear06) hero->_isCanGear06 = true;
					else if (gt == GearType::Gear10) has10 = true;
				}
				hero->isGearCD = has05;
				if (has10 != had10 && _isStarted)
					hero->setWalkSpeed(MAX(0, int(hero->getWalkSpeed()) + (has10 ? 40 : -40)));
				if (hero == currentPlayer)
					handleOnlineGearRefresh();
			}

			if (hero == currentPlayer && _hudLayer)
			{
				if (_hudLayer->hpLabel)
					_hudLayer->hpLabel->setString(to_cstr(hero->getHP()));
				if (_hudLayer->coinLabel)
					_hudLayer->coinLabel->setString(to_cstr(hero->getCoin()));
				if (_hudLayer->killLabel)
					_hudLayer->killLabel->setString(to_cstr(hero->getKillNum()));
				if (_hudLayer->deadLabel)
					_hudLayer->deadLabel->setString(to_cstr(hero->_deadNum));
				_hudLayer->setHPLose(hero->getHpPercent());
				if (hero->getLV() != prevLv)
					_hudLayer->setEXPLose();
				if (prevCkr != hs.ckr || hero->getLV() != prevLv)
					_hudLayer->setCKRLose(false);
				if (prevCkr2 != hs.ckr2 || hero->getLV() != prevLv)
					_hudLayer->setCKRLose(true);
				if (prevCoin != hs.coin && _isGear && _gearLayer)
					_gearLayer->updatePlayerGear();
			}
		}

		// Towers
		std::vector<Tower *> toKillTowers;
		for (const auto &ts : snap.towers)
		{
			for (auto *tower : _TowerArray)
			{
				if (!tower || tower->getCharId() != ts.towerIdx)
					continue;
				tower->setMaxHPValue(ts.maxHp, false);
				tower->setHPValue(ts.hp, false);
				if (tower->_hpBar)
					tower->_hpBar->loseHP(tower->getHpPercent());
				if (ts.destroyed && tower->getState() != State::DEAD)
					toKillTowers.push_back(tower);
			}
		}
		for (auto *t : toKillTowers)
			t->dealloc();

		// Flogs
		std::vector<uint16_t> liveFlogIds;
		liveFlogIds.reserve(snap.flogs.size());
		for (const auto &fs : snap.flogs)
		{
			liveFlogIds.push_back(fs.flogId);
			auto &arr = (fs.group == 0) ? _KonohaFlogArray : _AkatsukiFlogArray;
			Flog *found = nullptr;
			for (auto *f : arr)
			{
				if (f && f->_onlineFlogId == fs.flogId)
				{
					found = f;
					break;
				}
			}
			if (!found && fs.hp > 0)
			{
				const string &fname = (fs.group == 0) ? kName : aName;
				const Group grp = (fs.group == 0) ? Group::Konoha : Group::Akatsuki;
				found = Flog::create();
				found->setID(fname.empty() ? string(fs.group == 0 ? FlogEnum::KotetsuFlog : FlogEnum::FemalePainFlog) : fname, Role::Flog, grp);
				found->_onlineFlogId = fs.flogId;
				found->setPosition(Vec2(fs.x, fs.y));
				found->setHPbar();
				found->idle();
				arr.push_back(found);
				addChild(found, -int(fs.y));
			}
			if (found)
			{
				found->setMaxHPValue(fs.maxHp, false);
				found->setHPValue(fs.hp, false);
				if (found->_hpBar)
					found->_hpBar->loseHP(found->getHpPercent());
				const float dx = fs.x - found->getPositionX();
				const float dy = fs.y - found->getPositionY();
				if (dx * dx + dy * dy > 80.0f * 80.0f)
					found->setPosition(Vec2(fs.x, fs.y));
				else
					found->setPosition(Vec2(found->getPositionX() + dx * 0.45f, found->getPositionY() + dy * 0.45f));
				reorderChild(found, -int(found->getPositionY()));
				found->_isFlipped = fs.flipX;
				found->setFlipX(fs.flipX);

				const State st = static_cast<State>(fs.state);
				if (st == State::WALK && found->getState() == State::IDLE)
					found->walk(Vec2(fs.flipX ? -1.0f : 1.0f, 0.0f));
				else if (st == State::NATTACK && (found->getState() == State::IDLE || found->getState() == State::WALK))
					found->attack(NAttack);
				else if (st == State::IDLE && found->getState() == State::WALK)
					found->idle();
			}
		}
		auto sweepDeadFlogs = [&](std::vector<Flog *> arrCopy) {
			for (auto *f : arrCopy)
			{
				if (!f || f->getState() == State::DEAD)
					continue;
				if (std::find(liveFlogIds.begin(), liveFlogIds.end(), f->_onlineFlogId) == liveFlogIds.end())
					f->dead();
			}
		};
		sweepDeadFlogs(_KonohaFlogArray);
		sweepDeadFlogs(_AkatsukiFlogArray);
	}

	// 3. Apply reliable BattleEvents from Host
	const auto bevs = svc->pollBattleEvents();
	for (const auto &ev : bevs)
	{
		const auto kind = static_cast<online::BattleEventKind>(ev.kind);
		if (kind == online::BattleEventKind::ActionCast)
		{
			Hero *hero = (ev.slotIndex < _onlineSlotHeroes.size()) ? _onlineSlotHeroes[ev.slotIndex] : nullptr;
			if (!hero || hero->getState() == State::DEAD)
				continue;
			hero->setPosition(Vec2(ev.x, ev.y));
			hero->_isFlipped = (ev.flags & 1) != 0;
			hero->setFlipX(hero->_isFlipped);
			const ABType ab = static_cast<ABType>(ev.arg1);
			hero->_isCanSkill1 = true;
			hero->_isCanSkill2 = true;
			hero->_isCanSkill3 = true;
			if (hero->getState() != State::IDLE && hero->getState() != State::WALK &&
				!(ab != NAttack && hero->getState() == State::NATTACK))
			{
				hero->setState(State::IDLE);
			}
			if (hero->isPlayer())
				_isSkillFinish = true;
			hero->attack(ab);
		}
		else if (kind == online::BattleEventKind::Transform)
		{
			Hero *hero = (ev.slotIndex < _onlineSlotHeroes.size()) ? _onlineSlotHeroes[ev.slotIndex] : nullptr;
			if (!hero || ev.name.empty() || hero->getName() == ev.name)
				continue;
			hero->setPosition(Vec2(ev.x, ev.y));
			if (auto *target = CharacterRegistry::getTransformTarget(hero->getName());
				target && ev.name == target)
			{
				hero->setTransform();
			}
			else
			{
				hero->setID(ev.name, hero->getRole(), hero->getGroup());
			}
		}
		else if (kind == online::BattleEventKind::GuardianSpawn)
		{
			const Group grp = (ev.flags == 0) ? Group::Konoha : Group::Akatsuki;
			if (!hasSpawnedGuardian(grp))
			{
				_pendingOnlineGuardianName = ev.name;
				initGard(grp);
			}
		}
		else if (kind == online::BattleEventKind::KillReport)
		{
			if (_hudLayer && !ev.name.empty() && !ev.extra.empty())
			{
				_hudLayer->setReport(ev.name, ev.extra, ev.arg2);
			}
		}
		else if (kind == online::BattleEventKind::TowerDestroyed)
		{
			Tower *victim = nullptr;
			for (auto *tower : _TowerArray)
			{
				if (tower && tower->getCharId() == static_cast<int>(ev.arg1))
				{
					victim = tower;
					break;
				}
			}
			if (_hudLayer && !ev.name.empty())
				_hudLayer->setReport(ev.name, kRoleTower, 0);
			if (victim)
			{
				victim->setHPValue(0, false);
				victim->dealloc();
			}
		}
		else if (kind == online::BattleEventKind::PlayerToCom)
		{
			Hero *hero = (ev.slotIndex < _onlineSlotHeroes.size()) ? _onlineSlotHeroes[ev.slotIndex] : nullptr;
			if (hero)
				hero->_isRemotePlayer = false;
		}
		else if (kind == online::BattleEventKind::MatchEnd)
		{
			const bool konohaWin = (ev.flags & 1) != 0;
			const bool localWin = (playerGroup == Group::Konoha) ? konohaWin : !konohaWin;
			onGameOver(localWin);
			return;
		}
	}
}

