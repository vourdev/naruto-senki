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
			return HeroEnum::Nagato;
		if (currentName == HeroEnum::MadaraUchiha)
			return HeroEnum::MadaraSixPaths;
		if (currentName == HeroEnum::MinatoHokage || currentName == HeroEnum::HokageMinato)
			return HeroEnum::MinatoEdoKcm;
		if (currentName == HeroEnum::Hashirama)
			return HeroEnum::SageHashirama;
		if (currentName == HeroEnum::Danzo)
			return HeroEnum::DanzoAwakened;
		if (currentName == HeroEnum::NarutoHokage)
			return HeroEnum::NarutoBaryon;
		if (currentName == HeroEnum::ObitoRikudou)
			return HeroEnum::ObitoZetsu;
		return nullptr;
	}

	static const char *getBaseCharacter(const std::string &name)
	{
		if (name == HeroEnum::FinalNaruto || name == HeroEnum::NarutoRikudou)
			return HeroEnum::NarutoKuramaLink;
		if (name == HeroEnum::SageNaruto || name == HeroEnum::RikudoNaruto)
			return HeroEnum::Naruto;
		if (name == HeroEnum::SageJiraiya)
			return HeroEnum::Jiraiya;
		// Base Sasuke left the roster: ImmortalSasuke is the selectable form.
		if (name == HeroEnum::SasukeRinnegan || name == HeroEnum::SasukeImmortal)
			return HeroEnum::ImmortalSasuke;
		if (name == HeroEnum::RockLee)
			return HeroEnum::Lee;
		if (name == HeroEnum::Nagato)
			return HeroEnum::Pain;
		if (name == HeroEnum::MadaraSixPaths)
			return HeroEnum::MadaraUchiha;
		if (name == HeroEnum::HokageMinato || name == HeroEnum::MinatoEdoKcm)
			return HeroEnum::MinatoHokage;
		if (name == HeroEnum::SageHashirama)
			return HeroEnum::Hashirama;
		if (name == HeroEnum::DanzoAwakened)
			return HeroEnum::Danzo;
		if (name == HeroEnum::NarutoBaryon)
			return HeroEnum::NarutoHokage;
		if (name == HeroEnum::ObitoZetsu)
			return HeroEnum::ObitoRikudou;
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
		else if (uiName == HeroEnum::MadaraUchiha || uiName == HeroEnum::MadaraSixPaths)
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
			{"MadaraUchiha", true},
			{"MadaraSixPaths", false},
			{"ETMadara", false},
			{"Yagura", true},
			{"HanJinchuriki", true},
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
			// NSWOS pack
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
			{"Cee", true},
			{"Hayate", true},
			{"Iruka", true},
			{"Darui", true},
			{"Ao", true},
			{"NarutoHokage", true}, // Adult Naruto; ougi 2 ends with the Kurama transform into NarutoBaryon
			{"NarutoBaryon", false},
			{"Isshiki", true},
			{"ObitoRikudou", true},
			{"ObitoZetsu", false}, // transform form of ObitoRikudou (package "Obito Under Zetsu Control")
			{"Mizuki", true},
			{"Aoba", true},
			{"Chojuro", true},
			{"Kushimaru", true},
			{"Omoi", true},
			{"Raido", true},
			{"Motoi", true},
			{"Ibiki", true},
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
			// Naruto revamp: NarutoKuramaLink -> FinalNaruto -> NarutoRikudou
			{"NarutoKuramaLink", true},
			{"FinalNaruto", false},
			{"NarutoRikudou", false}};
		return kCustomHeroes;
	}
};
