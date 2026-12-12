#pragma once
#include "MonCommon.hpp"
#include "HiraishinMark.hpp"
#include "ItachiSusano.hpp"
#include "SasukeSusano.hpp"
#include "ShindenSusano.hpp"
#include "Kage.hpp"
#include "Kage2.hpp"
#include "KageFeng.hpp"
#include "KageHand.hpp"
#include "KageHands.hpp"
#include "KageBom.hpp"
#include "MokutonPrison.hpp"
#include "IbikiKage2.hpp"
#include "Shenwei.hpp"
#include "Sabaku.hpp"
#include "SandBall.hpp"
#include "SandBox.hpp"
#include "SandHand.hpp"
#include "SandWave.hpp"
#include "Mouse.hpp"
#include "FinalNarutoFinalMon.hpp"
#include "InkBird.hpp"
#include "InkDragon.hpp"
#include "Snake.hpp"
#include "Tiger.hpp"
#include "SmallSlug.hpp"
#include "Gudodama.hpp"
#include "ScreenBackdrop.hpp"
#include "AmenotejikaraEye.hpp"
#include "NarutoHokageFudonSRK.hpp"
#include "NarutoSageFudonSRK.hpp"

/**
 * MonProvider — resolves a Monster subclass by unit file name or <p type="behaviour">.
 */
class MonProvider
{
public:
	static Monster *createByKey(const string &key)
	{
		if (key == SkillEnum::HiraishinMark) return HiraishinMark::create();
		if (key == "ItachiSusano") return ItachiSusano::create();
		if (key == "Gudodama") return Gudodama::create();
		if (key == "ScreenBackdrop") return ScreenBackdrop::create();
		if (key == "ScreenOverlay") return ScreenOverlay::create();
		if (key == "AmenotejikaraEye") return AmenotejikaraEye::create();
		if (key == "NarutoHokageFudonSRK") return NarutoHokageFudonSRK::create();
		if (key == "NarutoSageFudonSRK") return NarutoSageFudonSRK::create();
		if (key == "ShindenSusano") return ShindenSusano::create();
		if (key == "SasukeSusano") return SasukeSusano::create();
		if (key == SkillEnum::Kage) return Kage::create();
		if (key == "Kage2") return Kage2::create();
		if (key == "KageFeng") return KageFeng::create();
		if (key == SkillEnum::KageHand) return KageHand::create();
		if (key == "KageHands") return KageHands::create();
		if (key == SkillEnum::KageBom) return KageBom::create();
		if (key == "MokutonPrison") return MokutonPrison::create();
		if (key == "IbikiKage2") return IbikiKage2::create();
		if (key == "Shenwei") return Shenwei::create();
		if (key == SkillEnum::Sabaku) return Sabaku::create();
		if (key == SkillEnum::SandBall) return SandBall::create();
		if (key == "SandBox") return SandBox::create();
		if (key == SkillEnum::SandHand) return SandHand::create();
		if (key == SkillEnum::SandWave) return SandWave::create();
		if (key == SkillEnum::Mouse) return Mouse::create();
		if (key == "FinalNarutoFinalMon") return FinalNarutoFinalMon::create();
		if (key == SkillEnum::InkBird) return InkBird::create();
		if (key == SkillEnum::InkDragon) return InkDragon::create();
		if (key == SkillEnum::Snake) return Snake::create();
		if (key == SkillEnum::Tiger) return Tiger::create();
		if (key == SummonEnum::SmallSlug) return SmallSlug::create();
		return nullptr;
	}

	static Monster *create(const string &monFile)
	{
		// Exact unit overrides first (e.g. ShindenSusano uses its own offset subclass over SasukeSusano)
		if (monFile == "ShindenSusano")
			return ShindenSusano::create();
		const string behaviour = Monster::peekBehaviour(monFile);
		if (auto *mon = createByKey(behaviour))
			return mon;
		return Monster::create();
	}
};
