#pragma once
#include "GameMode/IGameModeHandler.hpp"
#include "Online/OnlineService.h"

class ModeOnline : public IGameModeHandler
{
public:
	void init() override
	{
		CCLOG("Enter Online Battle mode.");

		gd = GameData{};
		gd.isOnline = true;
		gd.enableGear = true;
		gd.isHardCore = true; // classic lane rules + towers + flogs + gears enabled
		gd.isRandomChar = false;

		auto *svc = online::OnlineService::get();
		gd.isOnlineHost = svc->isHost();

		online::GoBattle gb;
		if (svc->goBattle(gb))
		{
			gd.onlineTeamSize = gb.teamSize;
			gd.enemyGuardian = gb.enemyGuardian;
			gd.teamGuardian = gb.teamGuardian;
			setMap(gb.mapId);
		}
		else
		{
			gd.onlineTeamSize = 3;
			setMap(1);
		}
		setTower(true, true);
		setFlog(true, true, 15.0f, -1);
		setHero(true);
	}

	void onInitHeros() override
	{
		clearHeroArray();

		auto *svc = online::OnlineService::get();
		online::GoBattle gb;
		if (!svc->goBattle(gb) || gb.lineup.empty())
		{
			CCLOG("[ModeOnline] missing GoBattle lineup, falling back to Naruto vs Sasuke");
			addHero(HeroEnum::Naruto, Role::Player, Group::Konoha);
			addHero(HeroEnum::ImmortalSasuke, Role::Com, Group::Akatsuki);
			gd.playerGroup = Group::Konoha;
			playerGroup = Group::Konoha;
			return;
		}

		const uint8_t myId = svc->myId();
		bool assignedLocal = false;
		Group localGroup = Group::Konoha;

		for (const auto &slot : gb.lineup)
		{
			const Group grp = (slot.group == 0) ? Group::Konoha : Group::Akatsuki;
			const bool isHuman = (slot.playerId != online::kNoPlayer);
			const bool isLocal = isHuman && (slot.playerId == myId);
			const Role role = isLocal ? Role::Player : Role::Com;

			HeroData hd;
			hd.name = slot.hero.empty() ? string(HeroEnum::NarutoKuramaLink) : slot.hero;
			hd.role = role;
			hd.group = grp;
			hd.onlineSlot = slot.slotIndex;
			hd.isRemoteHuman = isHuman && !isLocal;

			if (isLocal)
			{
				assignedLocal = true;
				localGroup = grp;
			}
			heroDataVector.push_back(std::move(hd));
			heroVector.push_back(heroDataVector.back().name);
		}

		if (!assignedLocal && !heroDataVector.empty())
		{
			heroDataVector[0].role = Role::Player;
			heroDataVector[0].isRemoteHuman = false;
			localGroup = heroDataVector[0].group;
		}

		gd.playerGroup = localGroup;
		playerGroup = localGroup;
	}

	void onGameStart() override {}
	void onGameOver() override {}
	void onCharacterInit(CharacterBase *c) override { (void)c; }
	void onCharacterDead(CharacterBase *c) override { (void)c; }
	void onCharacterReborn(CharacterBase *c) override { (void)c; }
};
