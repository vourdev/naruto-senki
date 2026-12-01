#pragma once
#include "CharacterBase.h"
#include "GameLayer.h"
#include "HPBar.h"

class Monster : public CharacterBase
{
public:
	Monster();
	~Monster();

	bool init() override;
	virtual void initAction();
	void setID(const string &name, Role role, Group group) override;
	void setHPbar() override;
	void changeHPbar() override;
	void setDirectMove(int length, float delay, bool isReverse);
	void setEaseIn(int length, float delay);
	void setDirectMoveBy(int length, float delay);

	virtual void onSpawn(CharacterBase *caster);
	virtual bool hasCustomSpawn() const { return false; }

	CREATE_FUNC(Monster);

	// Key used by CharacterBase::setMon to pick the spawn/positioning behaviour.
	// Defaults to the XML file name; an imported Mon renamed into a hero namespace
	// (e.g. <Hero>Tuji) declares the original one in its Idle data:
	//   <p type="behaviour">Tuji</p>     or   <p type="behaviour">Effect</p>
	const string &getBehaviour() const { return _behaviour; }
	static string peekBehaviour(const string &monFile);

	// Optional Idle data <p type="backdropInset">left,right,top,bottom</p>: px of the ScreenBackdrop
	// reference frame (its texture rect) that are faded/transparent and must stay off-screen.
	const string &getBackdropInset() const { return _backdropInset; }

private:
	string _behaviour;
	string _backdropInset;

protected:
	void dealloc() override;
	void setAI(float dt) override;
	void setResume();
	virtual bool shouldReturnAfterNAttack();
};

#include "Core/Tower/Tower.hpp"

#include "Core/Warrior/Flog.hpp"

#include "Core/Projectile/Bullet.hpp"
