#pragma once
#include "Bullet.hpp"

class Amaterasu : public Bullet
{
public:
	CREATE_FUNC(Amaterasu);

	void setID(const string &name, Role role, Group group) override
	{
		clearActionData();
		setName(name);
		setRole(role);
		setGroup(group);

		CCArray *animationArray = CCArray::create();
		auto filePath = format("Unit/Projectile/{}.xml", name);
		KTools::readXMLToArray(filePath, animationArray);

		if (animationArray->count() == 0)
		{
			Diagnostics::logUnitError(name.c_str(), "Bullet XML not found or empty (Unit/Projectile)");
			return;
		}
		normalizeActionArray(name, animationArray, kMinEntityActions);

		CCArray *tmpAction = (CCArray *)(animationArray->objectAtIndex(0));
		idleArray = (CCArray *)(tmpAction->objectAtIndex(1));

		// init DeadFrame
		tmpAction = (CCArray *)(animationArray->objectAtIndex(6));
		deadArray = (CCArray *)(tmpAction->objectAtIndex(1));

		tmpAction = (CCArray *)(animationArray->objectAtIndex(7));
		CCArray *tmpData = (CCArray *)(tmpAction->objectAtIndex(0));
		uint32_t tmpValue = 0;
		uint32_t tmpCD = 0;
		int tmpCombatPoint = 0;
		readData(tmpData, _nAttackType, tmpValue, _nAttackRangeX, _nAttackRangeY, tmpCD, tmpCombatPoint);
		setNAttackValue(tmpValue);
		nattackArray = (CCArray *)(tmpAction->objectAtIndex(1));

		initAction();
	}

protected:
	void dealloc() override
	{
		stopAllActions();
		auto call = CallFunc::create(std::bind(&Amaterasu::removeFromParent, this));
		auto seq = newSequence(getDeadAction(), call);
		runAction(seq);
	}
};
