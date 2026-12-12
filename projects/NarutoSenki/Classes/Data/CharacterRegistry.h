#pragma once
#include "Enums/HeroEnum.h"
#include <string>
#include <vector>

// Centralized hero metadata, transformations, and UI configuration.
class CharacterRegistry
{
public:
	struct GameOverOffset
	{
		float x;
		float y;
		bool flipX;
	};

	struct CustomHeroUI
	{
		const char *name;
		bool hasSelectMenu;
	};

	static const char *getTransformTarget(const std::string &currentName)
	{
		if (currentName == HeroEnum::NarutoKuramaLink)
			return HeroEnum::FinalNaruto;
		if (currentName == HeroEnum::FinalNaruto)
			return HeroEnum::NarutoRikudou;
		if (currentName == HeroEnum::Naruto)
			return HeroEnum::SageNaruto;
		if (currentName == HeroEnum::SageNaruto)
			return HeroEnum::RikudoNaruto;
		if (currentName == HeroEnum::Jiraiya)
			return HeroEnum::SageJiraiya;
		if (currentName == HeroEnum::ImmortalSasuke || currentName == "SasukeImmortal")
			return HeroEnum::SasukeRinnegan;
		if (currentName == HeroEnum::Lee)
			return HeroEnum::RockLee;
		if (currentName == HeroEnum::RockLee)
			return HeroEnum::Lee;
		if (currentName == HeroEnum::Pain)
			return HeroEnum::PainBreakArmor;
		if (currentName == HeroEnum::MadaraEMS)
			return HeroEnum::MadaraUchiha;
		if (currentName == HeroEnum::MadaraUchiha)
			return HeroEnum::MadaraSixPaths;
		if (currentName == HeroEnum::MinatoHokage || currentName == HeroEnum::HokageMinato)
			return HeroEnum::MinatoEdoKcm;
		if (currentName == HeroEnum::Hashirama)
			return HeroEnum::SageHashirama;
		if (currentName == HeroEnum::Danzo)
			return HeroEnum::DanzoAwakened;
		if (currentName == HeroEnum::ObitoRikudou)
			return HeroEnum::ObitoZetsu;
		if (currentName == HeroEnum::ObitoWar)
			return HeroEnum::ObitoUnmask;
		if (currentName == HeroEnum::NarutoHokage)
			return HeroEnum::NarutoBaryon;
		if (currentName == HeroEnum::Momoshiki)
			return HeroEnum::MomoshikiImmortal;
		if (currentName == HeroEnum::Borushiki)
			return HeroEnum::BorutoTBV;
		if (currentName == HeroEnum::Kawaki)
			return HeroEnum::KawakiAdult;
		if (currentName == HeroEnum::Kabuto)
			return HeroEnum::KabutoSageMode;
		if (currentName == HeroEnum::Sarada)
			return HeroEnum::SaradaAdult;
		if (currentName == HeroEnum::Mitsuki)
			return HeroEnum::MitsukiTBV;
		if (currentName == HeroEnum::Menma)
			return HeroEnum::MenmaUnmasked;
		if (currentName == HeroEnum::LeeBruceLee)
			return HeroEnum::RockLeeBruceLee;
		return nullptr;
	}

	static const char *getBaseCharacter(const std::string &name)
	{
		if (name == HeroEnum::FinalNaruto || name == HeroEnum::NarutoRikudou)
			return HeroEnum::NarutoKuramaLink;
		// Skins of the Naruto card: same base hero, different kit/sprite.
		if (name == HeroEnum::NarutoSage || name == HeroEnum::NarutoKCM)
			return HeroEnum::NarutoKuramaLink;
		if (name == HeroEnum::SageNaruto || name == HeroEnum::RikudoNaruto)
			return HeroEnum::Naruto;
		if (name == HeroEnum::SageJiraiya)
			return HeroEnum::Jiraiya;
		// Base Sasuke left the roster: ImmortalSasuke is the selectable form.
		if (name == HeroEnum::SasukeRinnegan || name == HeroEnum::SasukeImmortal)
			return HeroEnum::ImmortalSasuke;
		if (name == HeroEnum::RockLee || name == HeroEnum::LeeBruceLee || name == HeroEnum::RockLeeBruceLee)
			return HeroEnum::Lee;
		if (name == HeroEnum::PainBreakArmor)
			return HeroEnum::Pain;

		if (name == HeroEnum::MadaraUchiha || name == HeroEnum::MadaraSixPaths)
			return HeroEnum::MadaraEMS;
		if (name == HeroEnum::HokageMinato || name == HeroEnum::MinatoEdoKcm)
			return HeroEnum::MinatoHokage;
		if (name == HeroEnum::SageHashirama)
			return HeroEnum::Hashirama;
		if (name == HeroEnum::DanzoAwakened)
			return HeroEnum::Danzo;
		if (name == HeroEnum::ObitoZetsu)
			return HeroEnum::ObitoRikudou;
		if (name == HeroEnum::ObitoUnmask)
			return HeroEnum::ObitoWar;
		if (name == HeroEnum::NarutoBaryon)
			return HeroEnum::NarutoHokage;
		if (name == HeroEnum::MenmaUnmasked)
			return HeroEnum::Menma;
		if (name == HeroEnum::MomoshikiImmortal)
			return HeroEnum::Momoshiki;
		if (name == HeroEnum::BorutoTBV)
			return HeroEnum::Borushiki;
		if (name == HeroEnum::KawakiAdult)
			return HeroEnum::Kawaki;
		if (name == HeroEnum::KabutoSageMode)
			return HeroEnum::Kabuto;
		if (name == HeroEnum::SaradaAdult)
			return HeroEnum::Sarada;
		if (name == HeroEnum::MitsukiTBV)
			return HeroEnum::Mitsuki;
		return name.c_str();
	}

	static GameOverOffset getGameOverOffset(const std::string &uiName, const std::string &charName)
	{
		GameOverOffset config{0.0f, 0.0f, false};

		if (charName == HeroEnum::Konan ||
			charName == HeroEnum::Karin ||
			charName == HeroEnum::Suigetsu ||
			charName == HeroEnum::Hidan ||
			charName == HeroEnum::Tobirama ||
			charName == HeroEnum::Tsunade ||
			charName == HeroEnum::Kankuro ||
			charName == HeroEnum::SageJiraiya ||
			charName == HeroEnum::MinatoHokage ||
			charName == HeroEnum::MinatoEdoKcm ||
			charName == HeroEnum::Tobi ||
			charName == HeroEnum::Lee ||
			charName == HeroEnum::RockLee ||
			charName == HeroEnum::Hinata ||
			charName == HeroEnum::Asuma ||
			charName == HeroEnum::Chiyo ||
			charName == HeroEnum::Kisame)
		{
			config.flipX = true;
		}

		if (uiName == HeroEnum::Guy)
		{
			config.x = 46.0f;
			config.y = -14.0f;
		}
		else if (uiName == HeroEnum::MadaraEMS || uiName == HeroEnum::MadaraUchiha || uiName == HeroEnum::MadaraSixPaths)
		{
			config.x = 14.0f;
			config.y = -8.0f;
		}
		else if (uiName == HeroEnum::SasukeRinnegan)
		{
			config.y = -6.0f;
		}

		return config;
	}

	static const std::vector<CustomHeroUI> &getCustomHeroes()
	{
		static const std::vector<CustomHeroUI> kCustomHeroes = {
			{"YugitoEdo", true},
			{"MadaraEMS", true},
			{"MadaraUchiha", false},
			{"MadaraSixPaths", false},
			{"ETMadara", false},
			{"Yagura", true},
			{"HanJinchuriki", true},
			{"RoshiEdo", true},
			{"Toneri", true},
			{"MinatoEdoKcm", false}, // transform of MinatoHokage (MinatoHokage -> MinatoEdoKcm)
			// v1.27 server characters
			{"Anko", true},
			{"Kabuto", true},
			{"Kurenai", true},
			// 5 Kage pack
			{"Hashirama", true},
			{"SageHashirama", false},
			{"Ay", true},
			{"Mei", true},
			{"Onoki", true},
			// Ported pack
			{"Utakata", true},
			{"Ashura", true},
			{"Mifune", true},
			{"Izuna", true},
			{"Kaguya", true},
			{"Hagoromo", true},
			{"Juzo", true},
			{"Shisui", true},
			{"Zabuza", true},
			{"Menma", true},
			{"Dankato", true},
			{"Genma", true},
			{"Muu", true},
			{"Hayate", true},
			{"Iruka", true},
			{"Darui", true},
			{"Ao", true},
			{"Isshiki", true},
			{"ObitoRikudou", true},
			{"ObitoZetsu", false}, // transform form of ObitoRikudou (package "Obito Under Zetsu Control")
			{"ObitoUnmask", false}, // transform form of ObitoWar ("Obito Unmask" package)
			{"ShinjuRyu", true}, // "Shinju Ryu" sprite pack (replace Shino, author Vaydra)
			{"Chojuro", true},
			{"Kushimaru", true},
			{"Omoi", true},
			{"Ibiki", true},
			{"Yamato", true},
			{"Mangetsu", true},
			{"NarutoHokage", true},
			{"NarutoBaryon", false},
			{"Hamura", true},
			{"Momoshiki", true},
			{"MomoshikiImmortal", false},
			// Borushiki is the selectable base form (base Boruto left the roster); BorutoTBV is its transform
			{"Borushiki", true},
			{"BorutoTBV", false},
			{"KonohamaruAdult", true},
			{"Kawaki", true},
			{"KawakiAdult", false},
			{"Mitsuki", true},
			{"OugaYatsume", true},
			{"Matsuri", true},
			{"KillerBee", true},
			// v1.27 official batch
			{"Danzo", true},
			{"DanzoAwakened", false},
			{"Fu", true},
			{"Torune", true},
			{"Jirobo", true},
			{"Kidomaru", true},
			{"Sakon&Ukon", true},
			{"Tayuya", true},
			{"Zetsu", true},
			{"SasukeRinnegan", false},
			{"ShindenSasuke", true},
			// Base Sasuke left the roster: ImmortalSasuke is selectable with the official SasukeImmortal art
			{"ImmortalSasuke", true},
			// V7 Pain batch: Tendo replaces the old Pain kit; the other Paths + Nagato are roster heroes
			{"Nagato", true},
			{"PainChikusudo", true},
			{"PainNingendo", true},
			{"NagatoKid", true},
			{"PainShurado", true},
			// V8 sprite pack batch (Fugaku, Gengetsu ET, Kinkaku & Ginkaku ET, Kashin Koji)
			{"Fugaku", true},
			{"Gengetsu", true},
			{"KinkakuGinkaku", true},
			{"KashinKoji", true},
			// V9 sprite pack batch (Rikudo Sennin, Uzumaki Ashina, Uzumaki Mito)
			{"RikudoSennin", true},
			{"UzumakiAshina", true},
			{"UzumakiMito", true},
			// Ninja Pixel 4 batch
			{"Sarada", true},
			{"Kushina", true},
			{"Pakura", true},
			{"Hanzo", true},
			{"Haku", true},
			// V10 sprite pack batch
			{"Deepa", true},
			{"Inojin", true},
			{"Jura", true},
			{"Shibai", true},
			{"Tsubaki", true},
			{"Urashiki", true},
			{"Code", true},
			{"Cee", true},
			{"Mizuki", true},
			{"Aoba", true},
			{"Raido", true},
			{"Motoi", true},
			{"PainRoninSamurai", true},
			{"TobiramaRoninSamurai", true},
			{"Rin", true},
			{"Raikage3", true},
			{"Rasa", true},
			{"ObitoWar", true},
			// V11 late batch
			{"MetalLee", true},
			{"SumireKakei", true},
			{"Kisame", true},
			{"Akatsuchi", true},
			{"HimawariTBV", true},
			{"KabutoSageMode", false},
			// Naruto revamp: NarutoKuramaLink -> FinalNaruto -> NarutoRikudou
			{"NarutoKuramaLink", true},
			{"FinalNaruto", false},
			{"NarutoRikudou", false},
			{"NarutoSage", false}, // skin of NarutoKuramaLink
			{"NarutoKCM", false},  // skin of NarutoKuramaLink
			{"PainBreakArmor", false},
			{"TobiExtermination", true},
			{"Hizashi", true},
			{"SaradaAdult", false},
			{"MitsukiTBV", false},
			{"Delta", true},
			// V12 batch
			{"Eida", true},
			{"Mamushi", true},
			{"Namida", true},
			{"Hiruko", true},
			{"JinpachiMunashi", true},
			{"MenmaUnmasked", false},
			{"LeeBruceLee", false},
			{"RockLeeBruceLee", false}};
		return kCustomHeroes;
	}
};
