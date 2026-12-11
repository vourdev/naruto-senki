#pragma once
#include "Core/Utils/Parser.hpp"
#include "Data/UnitData.h"
#include "Effect.h"
#include "GameLayer.h"
#include "HudLayer.h"
#include "MyUtils/KTools.h"
#include "Utils/Diagnostics.hpp"

enum class State : uint16_t
{
	DEAD,
	IDLE,
	WALK,
	NATTACK,
	SATTACK,	// Skills
	OATTACK,	// Ougi 1
	O2ATTACK,	// Ougi 2
	HURT,
	KNOCKDOWN,
	FLOAT,
	JUMP,
	AIRHURT
};

class HPBar;
class Hero;

enum class BuffCategory : uint8_t
{
	AttackUp,
	SpeedUp,
	DefenseUp,
	Heal,
	Stealth,
	Special
};

struct ActiveBuff
{
	std::string key;
	std::string iconFrame;
	float duration = 0.0f;
	float remaining = 0.0f;
	bool timed = true;
	std::string shortTag;
	std::string detail;
	BuffCategory category = BuffCategory::Special;
};

class CharacterBase : public Sprite
{
friend class CommandSystem;

using ActionMap = Map<ActionFlag, FiniteTimeAction *>;

public:
	CharacterBase();

	virtual void		setID(const string &name, Role role, Group group);
	virtual void		setHPbar();
	virtual void		changeHPbar();
	virtual void		setShadows();

	PPROP(string, _name, Name);
	PPROP(Role, _role, Role);
	PPROP(Group, _group, Group);
	VPROP(int, _charId, CharId);

	VPROP(State, _state, State);

	uint32_t			_deadNum;
	uint32_t			_flogNum;
	PROP_UInt(_killNum, KillNum);
	PROP_UInt(_streak, Streak); // hero kills since last death (bounty)
	PROP_UInt(_coin, Coin);


	CharacterBase*			_slayer;
	CharacterBase*			_sticker;
	RefPtr<CharacterBase>	_mainTarget;

	bool				isHurtingTower;

	enum class AIHealState
	{
		Normal,
		Retreating,
		Healing
	};

	bool				_isFlipped;
	bool				_isHitOne;
	const char			*_aiCastReason = nullptr; // COM AI reason for the next [NARSEN_AI] cast log
	bool				_isCatchOne;
	bool				_isHealing;
	bool				_isRestoreScheduled;
	AIHealState			_aiHealState;
	bool				_isVisable;

	// buff
	uint32_t			_healBuffValue;
	uint32_t			_dehealBuffValue;
	uint32_t			_powerUPBuffValue;
	uint32_t			_skillUPBuffValue;
	uint32_t			_skillChangeBuffValue;


	Sprite*				_heartEffect;
	Effect*				_healBuffEffect;
	Effect*				_powerBuffEffect;
	Effect*				_skillBuffEffect;
	Sprite*				_dehealBuffEffect;
	Effect*				_healItemEffect;
	Effect*				_speedItemEffect;
	float				_buffStartTime;
	float				_debuffStartTime;
	float				_debuffDurationMs = 10000.0f;
	int					_burnAttackerId = -1;
	std::vector<ActiveBuff> _activeBuffs;
	bool				_buffsDirty = false;
	int					_currentActionSlot = 0;
	int					_masterSkillSlot = 0;
	VPROP(int, _knockLength, KnockLength);
	VPROP(bool, _knockDirection, KnockDirection);

	bool				_isAllAttackLocked;
	bool				_isOnlySkillLocked;
	bool				_isInvincible;
	bool				_isTaunt;
	// Armor : 霸体
	bool				_isArmored;
	bool				_isSuicide;

	bool				_isSticking;
	bool				_isPausing;

	Vec2				_markPoint;
	Vec2				_startPoint; // NOTE: Only for Minano

	bool				_isAI;
	bool				_isControlled;
	bool				_isRemotePlayer = false;
	bool				_isAttackButtonRelease = true;
	uint8_t				_onlineSlot = 255;
	uint16_t			_onlineFlogId = 0;
	uint16_t			_onlineActionSeq = 0;
	uint16_t			_onlineUnitId = 0;		  // guardian/clone/summon id in online snapshots (0 = unbound)
	uint8_t				_onlineNAttackSeq = 0;	  // host: basic attacks so far; joiner: last one played
	uint8_t				_onlineUnboundSnaps = 0; // joiner: complete snapshots without a host match
	uint8_t				_onlineUnitAction = 0;	  // host: ABType of a guardian/clone/summon's latest cast
	uint8_t				_onlineUnitActionSeq = 0; // host: casts so far (joiners replay on change)
	uint8_t				_onlineLocalPredNAttack = 0; // joiner: unconfirmed optimistic local NAttack casts
	bool				_onlineQueuedNAttack = false; // joiner: replay next NAttack cleanly when current ends

	PROP_Vector(vector<GearType>, _gearArray, GearArray);

	bool				enableDead	 = true;
	bool				enableReborn = true;
	int					changeCharId = -1; // NOTE: Support for random deathmatch mode

	int					rebornLabelTime;
	int					battleCondiction;
	// True is only has one tower, false otherwise
	bool				isBaseDanger;
	int					_aiTowerLogTick = 0;


	HPBar*				_hpBar;
	Sprite*				_shadow;
	float				_originY;
	float				_backY;
	float				_diretionY;

	int					lbAttackerId = -1;
	uint32_t			lostBloodValue;
	int					gearCKRValue;
	uint32_t			gearRecoverValue;

	// 忍び：Kakuzu ability
	uint32_t			hearts;
	// Gear02 ability
	bool				isAttackGainCKR;
	// 口寄せ：Bikyu ability
	// 忍び：Guardian & Naruto-Rikutou & Naruto-Sage ability
	bool				hasArmorBroken;
	// Gear ability
	bool				hasArmor;
	bool				isGearCD;

	bool				_isCanGear00;
	bool				_isCanGear03;
	bool				_isCanGear06;
	bool				_isCanGear12;
	bool				_isGear00SpeedUp = false;
	bool				_hasVenomGourd = false;
	bool				_hasYouthBodysuit = false;

	VPROP(int,_walkSpeed,WalkSpeed);
	int					_originSpeed;

	PROP_UInt(_hp, HP);
	PROP_UInt(_maxHP, MaxHP);
	PROP_UInt(_ckr, CKR);
	PROP_UInt(_ckr2, CKR2);
	VPROP(int, _defense, DEF);
	VPROP(float, _exp, EXP);
	VPROP(uint32_t, _level, LV);
	VPROP(int, _height, Height);
	VPROP(int, _rebornTime, RebornTime);
	VPROP(Vec2, _spawnPoint, SpawnPoint);


	VPROP(CharacterBase*, _master, Master);
	VPROP(CharacterBase*, _controller, Controller);
	VPROP(CharacterBase*, _secmaster, SecMaster);

	PROP_REF(string,_attackType,AttackType);
	uint32_t		_attackValue;
	int				_attackRangeX;
	int				_attackRangeY;

	// int totalCombatPoint;
	int				enemyCombatPoint;
	int				friendCombatPoint;

	PROP_UInt(_nAttackValue,NAttackValue);
	PROP_REF(string,_nAttackType,NAttackType);
	int				_nAttackRangeX;
	int				_nAttackRangeY;

	PROP_UInt(_sAttackValue1,SAttackValue1);
	PROP_REF(string,_sAttackType1,SAttackType1);
	int				_sAttackRangeX1;
	int				_sAttackRangeY1;
	uint32_t		_sAttackCD1;
	bool			_sAttack1isDouble;
	int				_sAttackCombatPoint1;

	PROP_UInt(_sAttackValue2,SAttackValue2);
	PROP_REF(string,_sAttackType2,SAttackType2);
	int				_sAttackRangeX2;
	int				_sAttackRangeY2;
	uint32_t		_sAttackCD2;
	bool			_sAttack2isDouble;
	int				_sAttackCombatPoint2;

	PROP_UInt(_sAttackValue3,SAttackValue3);
	PROP_REF(string,_sAttackType3,SAttackType3);
	int				_sAttackRangeX3;
	int				_sAttackRangeY3;
	uint32_t		_sAttackCD3;
	bool			_sAttack3isDouble;
	int				_sAttackCombatPoint3;

	PROP_UInt(_sAttackValue4,SAttackValue4);
	PROP_REF(string,_sAttackType4,SAttackType4);
	int				_sAttackRangeX4;
	int				_sAttackRangeY4;
	uint32_t		_sAttackCD4;
	bool			_sAttack4isDouble;
	int				_sAttackCombatPoint4;

	PROP_UInt(_sAttackValue5,SAttackValue5);
	PROP_REF(string,_sAttackType5,SAttackType5);
	int				_sAttackRangeX5;
	int				_sAttackRangeY5;
	uint32_t		_sAttackCD5;
	int				_sAttackCombatPoint5;

	PROP_UInt(_spcAttackValue1,SpcAttackValue1);
	PROP_REF(string,_spcAttackType1,SpcAttack1Type);
	int				_spcAttackRangeX1;
	int				_spcAttackRangeY1;
	uint32_t		_spcAttackCD1;

	PROP_UInt(_spcAttackValue2,SpcAttackValue2);
	PROP_REF(string,_spcAttackType2,SpcAttack2Type);
	int				_spcAttackRangeX2;
	int				_spcAttackRangeY2;
	uint32_t		_spcAttackCD2;

	PROP_UInt(_spcAttackValue3,SpcAttackValue3);
	PROP_REF(string,_spcAttackType3,SpcAttack3Type);
	int				_spcAttackRangeX3;
	int				_spcAttackRangeY3;
	uint32_t		_spcAttackCD3;

	uint32_t		_sAttackValue6 = 0;
	string			_sAttackType6;
	int				_sAttackRangeX6 = 0;
	int				_sAttackRangeY6 = 0;
	uint32_t		_sAttackCD6 = 0;

	uint32_t		_sAttackValue7 = 0;
	string			_sAttackType7;
	int				_sAttackRangeX7 = 0;
	int				_sAttackRangeY7 = 0;
	uint32_t		_sAttackCD7 = 0;

	PROP_UInt(_tempAttackValue1,TempAttackValue1);


	PROP_REF(string, _effectType, EffectType);
	bool			_hurtFromLeft;
	bool			_hurtFromRight;

	int						_damageDisplayCount = 0;
	uint32_t				damageEffectCount;
	PROP_Vector(vector<CharacterBase *>, _monsterArray, MonsterArray);

	// movement
	PROP(Vec2, _velocity, Velocity);
	PROP(Vec2, _desiredPosition, DesiredPosition);

	// actions
	PPROP_PTR(FiniteTimeAction, _idleAction, IdleAction);
	PPROP_PTR(FiniteTimeAction, _nAttackAction, NAttackAction);
	PPROP_PTR(FiniteTimeAction, _walkAction, WalkAction);
	PPROP_PTR(FiniteTimeAction, _hurtAction, HurtAction);
	PPROP_PTR(FiniteTimeAction, _knockDownAction, KnockDownAction);
	PPROP_PTR(FiniteTimeAction, _airHurtAction, AirHurtAction);
	PPROP_PTR(FiniteTimeAction, _floatAction, FloatAction);
	PPROP_PTR(FiniteTimeAction, _deadAction, DeadAction); 

	PPROP_PTR(FiniteTimeAction, _skill1Action, Skill1Action);
	PPROP_PTR(FiniteTimeAction, _skill2Action, Skill2Action);
	PPROP_PTR(FiniteTimeAction, _skill3Action, Skill3Action);
	PPROP_PTR(FiniteTimeAction, _skill4Action, Skill4Action);
	PPROP_PTR(FiniteTimeAction, _skill5Action, Skill5Action);

	PPROP_PTR(FiniteTimeAction, _moveAction, MoveAction);
	PPROP_PTR(FiniteTimeAction, _floatUPAction, FloatUPAction);
	PPROP_PTR(FiniteTimeAction, _jumpUPAction, JumpUPAction);


	virtual void		update(float dt);
	void				updateHpBarPosition(float dt);
	void				acceptAttack(Ref* object);

	float				getHpPercent();

	bool				checkHasMovement();

	virtual void		idle();
	void				walk(Vec2 direction);
	virtual void		attack(ABType type);
	void				sAttack(ABType type);
	void				nAttack();
	void				oAttack(ABType type);
	bool				hurt();
	bool				hardHurt(int delayTime, bool isHurtAction, bool isCatch, bool isStick, bool isStun);
	// bool				hardHurt(int delayTime, bool isHurtAction, HardHurtState state);
	void				absorb(Vec2 position, bool isImmediate);
	void				jump() {}; // No reference
	void				knockDown();
	virtual void		dead();
	void				floatUP(float floatHeight, bool isCancelSkill);
	void				airHurt();
	void				syncOnlineVisualState(State targetState, bool flipX);

	virtual void		doAI();


	virtual void		changeAction();
	void				changeAction2();
	// Minato forms that throw the Flying Thunder God kunai (HiraishinKunai): skill02 switches to the
	// teleport strike (skillSPC2Array) when the kunai lands. Every form sharing the Minato class
	// must be listed, or the throw repeats forever (MinatoHokage, 2026-11-27).
	bool				isHiraishinUser()
	{
		return getName() == HeroEnum::HokageMinato;
	}
	void				changeGroup();
private:
	template <typename T>
	typename std::enable_if<std::is_base_of<CharacterBase, T>::value, void>::type
	changeGroupBy(const vector<T *> &list);
public:
	virtual void		resumeAction(float dt);
	virtual void		setActionResume();
	void				setActionResume2();
	void				reCatched(float dt);

	void				setShadow(SpriteFrame *frame);
	void				enableShadow(Sprite *charN);
	void				disableShadow(Sprite *charN);

	void				setItem(ABType type);
	void				disableEffect();
	void				disableHpBar(float dt);

	void				disableShack();
	void				disableDebuff(float dt);

	void				enableSkill1(float dt);
	void				enableSkill2(float dt);
	void				enableSkill3(float dt);
	void				enableItem1(float dt);

	void				enableGear00(float dt);
	void				enableGear03(float dt);
	void				enableGear06(float dt);
	void				enableGear12(float dt);
	void				endGear12Invincible(float dt);

	void				disableGear1(float dt);
	void				disableGear2(float dt);
	void				disableGear3(float dt);

	bool				setGear(GearType type);
	bool				removeGear(GearType type, bool refundGold = true);
	void				useGear(GearType type);

	void				setCoinDisplay(int num);
	void				removeCoinDisplay(Sprite *coinDisplay);
	void				addCoin(uint32_t num);
	void				minusCoin(uint32_t num);

	bool				_isCanSkill1;
	bool				_isCanSkill2;
	bool				_isCanSkill3;
	bool				_isCanItem1;
	bool				_isCanOugis1;
	bool				_isCanOugis2;

	CCArray*			idleArray = nullptr;
	CCArray*			walkArray = nullptr;
	CCArray*			hurtArray = nullptr;
	CCArray*			airHurtArray = nullptr;
	CCArray*			knockDownArray = nullptr;
	CCArray*			floatArray = nullptr;
	CCArray*			deadArray = nullptr;
	CCArray*			nattackArray = nullptr;
	CCArray*			skill1Array = nullptr;
	CCArray*			skill2Array = nullptr;
	CCArray*			skill3Array = nullptr;
	CCArray*			skill4Array = nullptr;
	CCArray*			skill5Array = nullptr;

	CCArray*			skillSPC1Array = nullptr;
	CCArray*			skillSPC2Array = nullptr;
	CCArray*			skillSPC3Array = nullptr;
	CCArray*			skillSPC4Array = nullptr;
	CCArray*			skillSPC5Array = nullptr;
	CCArray*			skill6Array = nullptr;
	CCArray*			skill7Array = nullptr;


	virtual void		dealloc();
	virtual void		reborn(float dt);


	void				resumePauseStuff(float dt);

	void				lostBlood(float dt);
	void				removeLostBlood(float dt);

	virtual void		setAI(float dt);
	virtual void		setRestore2(float dt);


	void				readData(CCArray* tmpData, string &attackType, uint32_t &attackValue, int &attackRangeX, int &attackRangeY, uint32_t &cooldown, int &combatPoint);
	FiniteTimeAction*	createAnimation(CCArray* ationArray, uint8_t fps, bool isLoop, bool isReturnToIdle);
	FiniteTimeAction*	createAnimation(CCArray* arr, const ActionConstant::AnimationInfo &info) { return createAnimation(arr, info.fps, info.isLoop, info.isReturnToIdle); }
	FiniteTimeAction*	createAnimIdle(CCArray* arr) { return createAnimation(arr, ActionConstant::Idle); }
	FiniteTimeAction*	createAnimKnockdown(CCArray* arr) { return createAnimation(arr, ActionConstant::Knockdown); }
	FiniteTimeAction*	createAnimRegular(CCArray* arr) { return createAnimation(arr, ActionConstant::Regular); }
	FiniteTimeAction*	createAnimSkill(CCArray* arr) { return createAnimation(arr, ActionConstant::Skill); }

	void				setSound(const string &file);
	void				setDSound(const string &file);
	void				setRandomSound(const string &files);
	void				setMove(int moveLength);
	void				setCharge(int moveLength);
	void				setChargeB(int moveLength);
	void				setSlideL(const string &param);
	void				getCollider();
	void				getSticker(float dt);
	void				stopMove(float dt);
	void				stopJump(int stopTime);
	void				setCharFlip();
	void				setAttackBox(const string &effectType);
	inline void			setDamage(CharacterBase* attacker);
	void				setDamage(CharacterBase *attacker, const string &effectType, int attackValue, bool isFlipped);
	void				setDamgeDisplay(int value, const char* font);

	void				setSkillEffect(const string &type);
	// void				setItemEffect(const string &type);
	void				setDamgeEffect(const string &type);
	void				setMonAttack(int skillNum);
	virtual void		setTransform();
	void				setOugis();

	virtual Hero*		createClone(int cloneTime);
	// setClone/setSpawn hook: the summon already copied the caster's HP/level/defense; a class
	// may scale it here (runs before the summon's HP bar is built).
	virtual void		initSummon(Hero *summon) {}
	void				setClone(int cloneTime);
	void				setSpawnHero(const string &spec);
	// One live summon per unit name and caster: kills the previous one before a recast.
	void				replaceSummon(const string &name);
	void				setMon(const string &monName);
	void				setMonPer(float dt);
	void				setBullet(const string &bulletName);
	void				setBulletGroup(float dt);
	void				setTrap(const string &trapName);

	void				removeAllClones();

	void				setBuff(int buffValue);
	void				setCommand(const string &cmd);
	void				setBuffEffect(const string &type);
	void				removeBuffEffect(const string &type);

	void				disableBuff(float dt);
	void				healBuff(float dt);
	void				dehealBuff(float dt);
	void				applyBurn(CharacterBase *attacker, uint32_t dps, float durationSec);

	void				upsertActiveBuff(const std::string &key, const std::string &iconFrame, float duration, bool timed = true,
										 const std::string &shortTag = "", const std::string &detail = "",
										 BuffCategory category = BuffCategory::Special);
	void				removeActiveBuff(const std::string &key);
	void				clearActiveBuffs();
	std::string			resolveBuffIconFrame(int skillSlot = 0) const;
	const std::vector<ActiveBuff> &getActiveBuffs() const { return _activeBuffs; }
	void				cancelActionFinishCheck() { unschedule(schedule_selector(CharacterBase::checkActionFinish)); }

protected:
	// Gear05 takes 5 s off skills 1-3; unsigned cooldown must not wrap below 1 s.
	static inline uint32_t gearReducedCD(uint32_t cd) { return cd > 5 ? cd - 5 : 1; }
	void				removeClone(float dt);
	void				removeSelf(float dt);
	void				setJump(bool jumpDirection);

	CCRect				setHalfBox();
	CCRect				setHitBox();

	void				checkActionFinish(float dt);

	void				setRestore(float dt);


	bool				findEnemy(Role role, int searchRange, bool masterRange = false);
	bool				findEnemy2(Role role);
	bool				findTargetEnemy(Role role, bool isTowerDected);
	template <typename T>
	typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
	findEnemyBy(const vector<T *> &list, int searchRange, bool masterRange = false);
	template <typename T>
	typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
	findEnemy2By(const vector<T *> &list);
	template <typename T>
	typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
	findTargetEnemyBy(const vector<T *> &list, bool isTowerDected);
	bool				checkBase();

	bool				stepBack();
	bool				stepBack2();
	bool				checkRetri();
	void				stepOn();
	void				changeSide(Vec2 sp);

	inline void			autoFlip(CharacterBase* attacker);

	void				removeDamageDisplay(CCNode *damageDisplay);

public:
	using Sprite::setPosition;
	void setPosition(const Vec2 &pos) override;
	bool hasTempAttackValue1() { return getTempAttackValue1() > 0; }
	virtual float getAttackExtentHalfWidth() { return getContentSize().width / 2; }
	// x reach of the current attack box on the front (facing) or back side of the unit
	virtual float getAttackReach(bool front) { return _attackRangeX + getAttackExtentHalfWidth(); }
	// Reach measured from the drawn part of the current frame instead of its canvas: imported
	// skill frames often sit on a wide canvas (500-700 px) with the effect on one side only, so
	// half the canvas width made the box reach far behind the unit. For classes that opt in.
	float getDrawnAttackReach(bool front)
	{
		auto frame = displayFrame();
		if (!frame)
			return _attackRangeX + getAttackExtentHalfWidth();
		const float halfW = frame->getRect().size.width / 2;
		const float offX = frame->getOffset().x;
		const float extent = front ? offX + halfW : halfW - offX;
		return _attackRangeX + MAX(0.0f, extent);
	}
	void addMonEntry(CharacterBase *m) { _monsterArray.push_back(m); }
	size_t getMonCount() const { return _monsterArray.size(); }
	CharacterBase *getMonMaster() const { return _master; }
	// A transient Mon/Bullet can free itself (setDetonation 0) while its children are still alive,
	// so it must never be stored as another entity's master/secMaster. Walk up to the real owner.
	CharacterBase *getPersistentOwner();
	// The hero that controls this unit: the persistent owner, climbed through clones, summons and
	// kugutsu to their master (max 8 steps). Used to decide whose screen a skill visual belongs to.
	CharacterBase *getControllingHero();
	// True when getControllingHero() is this device's player (GameLayer::currentPlayer).
	bool isOwnedByLocalPlayer();
	// Null every raw pointer in the battle that still points at `deadUnit` (called from dealloc()).
	static void clearDanglingRefs(CharacterBase *deadUnit);
	// UI
	void updateHpBar();
	virtual float getHpBarHeightOffset() const { return 0.0f; }
	float getHpBarPositionY() { return getHeight() + getHpBarHeightOffset(); }
	void updateDataByLVOnly();
	virtual bool canCancelNAttackOnRelease() const { return true; }

	void lockSkill4Button() {
		if (isPlayer())
			getGameLayer()->getHudLayer()->skill4Button->setLock();
	}
	void unlockSkill4Button() {
		if (isPlayer())
			getGameLayer()->getHudLayer()->skill4Button->unLock();
	}
	void lockSkill5Button() {
		if (isPlayer() && getGameLayer()->getHudLayer()->skill5Button)
			getGameLayer()->getHudLayer()->skill5Button->setLock();
	}
	void unlockSkill5Button() {
		if (isPlayer() && getGameLayer()->getHudLayer()->skill5Button)
			getGameLayer()->getHudLayer()->skill5Button->unLock();
	}
	void lockOugisButtons() {
		if (isPlayer()) {
			if (getGameLayer()->getHudLayer()->skill4Button)
				getGameLayer()->getHudLayer()->skill4Button->setLock();
			if (getGameLayer()->getHudLayer()->skill5Button)
				getGameLayer()->getHudLayer()->skill5Button->setLock();
		}
	}
	void unlockOugisButtons() {
		if (isPlayer()) {
			if (getGameLayer()->getHudLayer()->skill4Button)
				getGameLayer()->getHudLayer()->skill4Button->unLock();
			if (getGameLayer()->getHudLayer()->skill5Button)
				getGameLayer()->getHudLayer()->skill5Button->unLock();
		}
	}
	void lockAllSkillButtons() {
		if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer()) {
			auto *hud = getGameLayer()->getHudLayer();
			for (auto *btn : {hud->skill1Button, hud->skill2Button, hud->skill3Button, hud->skill4Button, hud->skill5Button}) {
				if (btn)
					btn->setLock();
			}
		}
	}
	void unlockAllSkillButtons() {
		if (isPlayer() && getGameLayer() && getGameLayer()->getHudLayer()) {
			auto *hud = getGameLayer()->getHudLayer();
			for (auto *btn : {hud->skill1Button, hud->skill2Button, hud->skill3Button, hud->skill4Button, hud->skill5Button}) {
				if (btn)
					btn->unLock();
			}
		}
	}
	// character extensions
	void setHPValue(uint32_t var, bool isUpdateHpBar = true) {
		setHP(var);
		if (isUpdateHpBar)
			updateHpBar();
	}
	void setMaxHPValue(uint32_t var, bool isUpdateHpBar = true) {
		setMaxHP(var);
		if (isUpdateHpBar)
			updateHpBar();
	}
	void resetDefenseValue(int def) {
		if (_defense > 0 && _defense > def)
			_defense -= def;
		else
			_defense = 0;
	}
	bool isGuardian() { return _name == GuardianEnum::Han || _name == GuardianEnum::Roshi; }
	bool isNotGuardian() { return !isGuardian(); }
	// role extensions
	bool isCom() { return _role == Role::Com; }
	bool isPlayer() { return _role == Role::Player; }
	bool isHudDriven();
	bool isRemotePlayer() const { return _isRemotePlayer; }
	bool isHumanPlayer() const { return _role == Role::Player || _isRemotePlayer; }
	bool isOnlineClientPuppet() const;
	bool isOnlineBattleHost() const;
	bool isPlayerOrCom() { return isPlayer() || isCom(); }
	bool isFlog() { return _role == Role::Flog; }
	bool isTower() { return _role == Role::Tower; }
	bool isBullet() { return _role == Role::Bullet; }
	bool isClone() { return _role == Role::Clone; }
	bool isKugutsu() { return _role == Role::Kugutsu; }
	bool isMon() { return _role == Role::Mon; }
	bool isSummon() { return _role == Role::Summon; }
	bool isNotCom() { return _role != Role::Com; }
	bool isNotPlayer() { return _role != Role::Player; }
	bool isNotFlog() { return _role != Role::Flog; }
	bool isNotTower() { return _role != Role::Tower; }
	bool isNotBullet() { return _role != Role::Bullet; }
	bool isNotClone() { return _role != Role::Clone; }
	bool isNotKugutsu() { return _role != Role::Kugutsu; }
	bool isNotMon() { return _role != Role::Mon; }
	bool isNotSummon() { return _role != Role::Summon; }
	// group extensions
	bool isKonohaGroup() { return _group == Group::Konoha; }
	bool isAkatsukiGroup() { return _group == Group::Akatsuki; }
	// monster extensions
	bool hasMonsterArrayAny() { return !_monsterArray.empty(); }
	void removeMon(CharacterBase *mo) {
		if (hasMonsterArrayAny())
			std::erase(_monsterArray, mo);
	}
	void removeAllMonAndCleanup(const string &name) {
		if (hasMonsterArrayAny()) {
			// Collect first: erasing inside a range-for invalidates the iterator.
			vector<CharacterBase *> matched;
			for (auto mo : _monsterArray)
			{
				if (mo->getName() == name)
					matched.push_back(mo);
			}
			for (auto mo : matched)
			{
				std::erase(_monsterArray, mo);
				// a removed node must not stay registered as a notification observer
				CCNotificationCenter::sharedNotificationCenter()->removeAllObservers(mo);
				mo->removeFromParent();
			}
		}
	}
	// State extensions

	// State is IDLE, WALK or NATTACK
	bool isFreeState() {
		return _state == State::IDLE || _state == State::WALK || _state == State::NATTACK;
	}
	// Action extensions
	bool hasAction(ActionFlag action) {
		return (_actionFlag & action) != ActionFlag::None;
	}
	// Utilities
	void increaseAllCkrs(uint32_t value, bool enableLv2 = true, bool enableLv4 = true);
	void increaseHpAndUpdateUI(uint32_t value);
protected:
	// find enemy extensions
	bool findHero(int searchRange, bool masterRange = false) { return findEnemy(Role::Hero, searchRange, masterRange); }
	bool findFlog(int searchRange, bool masterRange = false) { return findEnemy(Role::Flog, searchRange, masterRange); }
	bool findTower(int searchRange, bool masterRange = false) { return findEnemy(Role::Tower, searchRange, masterRange); }
	bool notFindHero(int searchRange, bool masterRange = false) { return !findEnemy(Role::Hero, searchRange, masterRange); }
	bool notFindFlog(int searchRange, bool masterRange = false) { return !findEnemy(Role::Flog, searchRange, masterRange); }
	bool notFindTower(int searchRange, bool masterRange = false) { return !findEnemy(Role::Tower, searchRange, masterRange); }
	bool findHeroHalf() { return findEnemy2(Role::Hero); }
	bool findFlogHalf() { return findEnemy2(Role::Flog); }
	bool findTowerHalf() { return findEnemy2(Role::Tower); }
	bool notFindHeroHalf() { return !findEnemy2(Role::Hero); }
	bool notFindFlogHalf() { return !findEnemy2(Role::Flog); }
	bool notFindTowerHalf() { return !findEnemy2(Role::Tower); }
	// AI extensions
	void tryBuyGear(GearType gear1, GearType gear2, GearType gear3) {
		if (getCoin() >= 500 && getGearArray().size() < 3 && !_isControlled && getGameLayer()->_enableGear)
		{
			if (getGearArray().size() == 0)
				setGear(gear1);
			else if (getGearArray().size() == 1)
				setGear(gear2);
			else if (getGearArray().size() == 2)
				setGear(gear3);
		}
	}
	void tryUseGear6();
	int countNearbyEnemyHeroes(float radiusX = 180.0f);
	bool isThreatenedByEnemyOugi(float radiusX = 240.0f);
	bool hasAlliedFlogNearPoint(const Vec2 &pos, float radius = 180.0f);
	bool isUnderEnemyTower(const Vec2 &pos, float rangeX = 140.0f, bool *outHasAlliedMinion = nullptr);
	bool shouldAvoidEnemyTower(CharacterBase *target);
	bool retreatIfAloneUnderEnemyTower();
	static bool isTargetSafeForOugi(CharacterBase *target);
	bool hasFollowUpOpportunity(CharacterBase *target);
	bool tryFollowUpTarget(CharacterBase *target, float chaseRange = 260.0f);
	virtual bool aiCanCast(int skill) { return true; }
	bool isTrainingMode() const;
	bool isInBaseXRange(float konohaTiles, float akatsukiTiles)
	{
		if (GameLayer::isSingleScreenMode())
			return false;
		auto layer = getGameLayer();
		if (!layer || !layer->currentMap)
			return false;
		float tileW = layer->currentMap->getTileSize().width;
		float mapW = layer->currentMap->getMapSize().width * tileW;
		if (isKonohaGroup())
			return getPositionX() <= tileW * konohaTiles;
		return getPositionX() >= mapW - tileW * akatsukiTiles;
	}
	// Cover friendly spawn points and Center Tower fountain (Konoha <= 368, Akatsuki >= mapW - 400).
	bool isInBaseHealZone() { return isInBaseXRange(11.5f, 12.5f); }
	bool isInBaseHealCore() { return isInBaseXRange(9.5f, 9.5f); }
	// COM: whether to back away from a stronger group of enemy heroes (enemyCombatPoint, filled by
	// findEnemy2By). It used to fire whenever the enemy side was 3000 points ahead, which in practice
	// is "always" against a levelled player: the COM walked away for the whole fight, froze once it
	// reached the map edge and only fought again right after respawning. Now it only gives ground
	// when that is sensible; otherwise it stands and fights.
	bool aiShouldBackOff()
	{
		if (_isHealing || _isControlled || GameLayer::isSingleScreenMode())
			return false;
		if (enemyCombatPoint <= friendCombatPoint + 3000)
			return false;
		const float hp = getHpPercent();
		if (hp >= 0.5f)
			return false; // healthy: trade blows
		if (_mainTarget && _mainTarget->isNotFlog() && _mainTarget->getHpPercent() <= hp + 0.1f)
			return false; // the target is as hurt as we are: go for the kill
		if (isCorneredForRetreat())
			return false; // nowhere left to go
		return true;
	}
	// Retreat goes towards the own base; within 4 tiles of the own map edge there is no room left.
	bool isCorneredForRetreat()
	{
		auto layer = getGameLayer();
		if (!layer || !layer->currentMap)
			return false;
		const float tileW = layer->currentMap->getTileSize().width;
		const float mapW = layer->currentMap->getMapSize().width * tileW;
		if (isKonohaGroup())
			return getPositionX() <= tileW * 4;
		return getPositionX() >= mapW - tileW * 4;
	}
	bool needBackToTowerToRestoreHP(bool isNeedBack = true)
	{
		if (GameLayer::isSingleScreenMode())
			return false;
		if (_isControlled || _state == State::DEAD || !isNeedBack)
		{
			if (_aiHealState != AIHealState::Normal)
			{
				_aiHealState = AIHealState::Normal;
				_isHealing = false;
			}
			return false;
		}

		// Urgent defense: when our last tower is actively under attack, stop healing/retreating
		// regardless of current HP (and pop Ramen if critical) so bots defend the core immediately.
		auto *gl = getGameLayer();
		if (gl && gl->isLastTowerUnderAttack(getGroup()))
		{
			if (getHpPercent() < 0.25f && _isCanItem1 && getCoin() >= 50 && !_isArmored)
				setItem(Item1);
			if (_aiHealState != AIHealState::Normal)
			{
				CCLOG("[NARSEN_HEAL] %s (%s) %s -> Normal (last tower under attack) at x=%.0f hp=%u/%u",
					  getName().c_str(), isKonohaGroup() ? "Konoha" : "Akatsuki",
					  _aiHealState == AIHealState::Healing ? "Healing" : "Retreating",
					  getPositionX(), getHP(), getMaxHP());
				_aiHealState = AIHealState::Normal;
				_isHealing = false;
				if (_isCanGear00 && !_isArmored)
					useGear(GearType::Gear00);
			}
			return false;
		}

		if (_aiHealState == AIHealState::Healing)
		{
				if (getHpPercent() >= 1.0f)
			{
				CCLOG("[NARSEN_HEAL] %s (%s) Healing -> Normal (full HP) at x=%.0f",
					  getName().c_str(), isKonohaGroup() ? "Konoha" : "Akatsuki", getPositionX());
				_aiHealState = AIHealState::Normal;
				_isHealing = false;
				if (_isCanGear00 && !_isArmored)
					useGear(GearType::Gear00);
				stepOn();
				return true;
			}
			if (!isInBaseHealZone())
			{
				_aiHealState = AIHealState::Retreating;
			}
			else
			{
				// Allow defending the core only if base is actively under siege and HP is healthy enough.
				if (isBaseDanger && getHpPercent() >= 0.45f && checkBase())
				{
					_aiHealState = AIHealState::Normal;
					_isHealing = false;
					return false;
				}
				_isHealing = true;
				if (isFreeState())
					idle();
				return true;
			}
		}

		if (_aiHealState == AIHealState::Retreating)
		{
			// Recovered well above critical HP (e.g. via Ramen) while outside Base.
			if (getHpPercent() >= 0.80f && !isInBaseHealZone())
			{
				_aiHealState = AIHealState::Normal;
				return false;
			}
			if (isInBaseHealCore())
			{
				CCLOG("[NARSEN_HEAL] %s (%s) Retreating -> Healing at x=%.0f hp=%u/%u",
					  getName().c_str(), isKonohaGroup() ? "Konoha" : "Akatsuki",
					  getPositionX(), getHP(), getMaxHP());
				_aiHealState = AIHealState::Healing;
				_isHealing = true;
				if (isFreeState())
					idle();
				return true;
			}
			checkRetri();
			if (_isCanGear00 && !_isArmored)
				useGear(GearType::Gear00);
			if (_mainTarget ? stepBack2() : stepBack())
				return true;

			if (isInBaseHealZone())
			{
				_aiHealState = AIHealState::Healing;
				_isHealing = true;
				if (isFreeState())
					idle();
				return true;
			}
			_aiHealState = AIHealState::Normal;
			return false;
		}

		// low HP against a clearly stronger group: fall back instead of standing still in the
		// "outmatched" branch of aiEngageHero (allies idled there until they were hit)
		const bool outmatched = aiShouldBackOff();
		if (checkRetri() || outmatched)
		{
			if (isInBaseHealZone())
			{
				CCLOG("[NARSEN_HEAL] %s (%s) Normal -> Healing in zone at x=%.0f hp=%u/%u",
					  getName().c_str(), isKonohaGroup() ? "Konoha" : "Akatsuki",
					  getPositionX(), getHP(), getMaxHP());
				_aiHealState = AIHealState::Healing;
				_isHealing = true;
				if (isFreeState())
					idle();
				return true;
			}
			CCLOG("[NARSEN_HEAL] %s (%s) Normal -> Retreating at x=%.0f hp=%u/%u",
				  getName().c_str(), isKonohaGroup() ? "Konoha" : "Akatsuki",
				  getPositionX(), getHP(), getMaxHP());
			_aiHealState = AIHealState::Retreating;
			if (_isCanGear00 && !_isArmored)
				useGear(GearType::Gear00);
			if (_mainTarget ? stepBack2() : stepBack())
				return true;
		}
		return false;
	}
	bool needBackToDefendTower(bool isNeedBack = true) {
		if (GameLayer::isSingleScreenMode())
			return false;
		auto *gl = getGameLayer();
		bool urgentLastTower = gl && gl->isLastTowerUnderAttack(getGroup());
		bool baseInvaded = isBaseDanger && checkBase();
		if ((urgentLastTower || baseInvaded) && !_isControlled && isNeedBack)
		{
			bool needBack = false;
			float towerX = (urgentLastTower && !baseInvaded) ? gl->getFrontTowerX(getGroup()) : -1;
			if (towerX >= 0)
			{
				// Defend at the last tower, not at the fountain line behind it: only come back when
				// pushed too far ahead of it, otherwise stay and fight the attackers there.
				constexpr float kDefendLeash = 160;
				needBack = isAkatsukiGroup() ? getPositionX() < towerX - kDefendLeash
											 : getPositionX() > towerX + kDefendLeash;
			}
			else if (isAkatsukiGroup())
			{
				if (getPositionX() < 85 * 32)
					needBack = true;
			}
			else
			{
				if (getPositionX() > 11 * 32)
					needBack = true;
			}

			if (needBack)
			{
				if (_isCanGear00)
					useGear(GearType::Gear00);

				if (stepBack2())
					return true;
			}
		}
		return false;
	}
	bool checkMove(float x = 32, float y = 32) {
		auto sp = getDistanceToTarget();
		if (abs(sp.x) > x || abs(sp.y) > y)
		{
			auto moveDirection = sp.getNormalized();
			walk(moveDirection);
			return true;
		}
		return false;
	}
	void checkHealingState() {
		if (_isHealing && getHpPercent() < 1.0f && isInBaseHealZone())
		{
			_aiHealState = AIHealState::Healing;
			if (isFreeState())
				idle();
		}
		else
		{
			_aiHealState = AIHealState::Normal;
			if (_isCanGear00 && !_isArmored)
				useGear(GearType::Gear00);

			stepOn();
		}
	}
	Vec2 getDirByMoveTo(CharacterBase *target) {
		return (target->getPosition() - getPosition()).getNormalized();
	}
	Vec2 getDistanceToTarget() {
		return _mainTarget->_originY
			? Vec2(_mainTarget->getPositionX(), _mainTarget->_originY) - getPosition()
			: _mainTarget->getPosition() - getPosition();
	}
	Vec2 getDistanceToTargetAndIgnoreOriginY() {
		return _mainTarget->getPosition() - getPosition();
	}

/**
 * Callbacks
 */
protected:
	virtual bool onAcceptAttack(CharacterBase *attacker) { return true; }
	// Returns true will call CharacterBase::setDamage(attacker), false otherwise.
	virtual bool onHit(CharacterBase *attacker) { return true; }
	// Returns true will call CharacterBase::setDamage(attacker), false otherwise.
	virtual bool onBulletHit(CharacterBase *attacker) { return true; }

	virtual void onSetTrap(const string &trapType) { }

	void clearActionData() {
		_actionFlag = ActionFlag::None;
		_actionMap.clear();
	}

	// Unit XML is consumed by position: heroes need >= 13 actions
	// (Idle..skill05), Mon/Projectile need >= 8 (Idle..nAttack).
	static constexpr uint32_t kMinHeroActions = 13;
	static constexpr uint32_t kMinEntityActions = 8;

	// Makes a parsed unit XML safe for positional access: every action gets
	// [data, frames] and missing actions are padded with empty ones, so bad
	// imported XML degrades to "no animation" + a NARSEN_ERR log instead of
	// an out-of-bounds crash. `./narsen check` reports the same problems offline.
	static void normalizeActionArray(const string &name, CCArray *animationArray, uint32_t minActions)
	{
		for (uint32_t i = 0; i < animationArray->count(); ++i)
		{
			auto action = (CCArray *)animationArray->objectAtIndex(i);
			while (action->count() < 2)
				action->addObject(CCArray::create());
		}
		if (animationArray->count() < minActions)
		{
			auto msg = format("XML has {} actions, engine needs at least {}; padding with empty actions",
							  animationArray->count(), minActions);
			Diagnostics::logUnitError(name.c_str(), msg.c_str());
			while (animationArray->count() < minActions)
			{
				auto action = CCArray::create();
				action->addObject(CCArray::create());
				action->addObject(CCArray::create());
				animationArray->addObject(action);
			}
		}
	}

	// Retains the new action array and releases the previous one, so
	// re-running setID (transforms) does not leak the old arrays.
	static void retainActionArray(CCArray *&slot, CCArray *value)
	{
		CC_SAFE_RETAIN(value);
		CC_SAFE_RELEASE(slot);
		slot = value;
	}

private:
	ActionFlag	_actionFlag;
	ActionMap	_actionMap;

	bool _affectedByTower;
};
