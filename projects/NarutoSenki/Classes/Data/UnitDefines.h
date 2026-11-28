#pragma once
#include "Enums/HeroEnum.h"

constexpr const char *kHeroList[] = {
	// Page 1: Konoha Shinobi (21)
	HeroEnum::NarutoKuramaLink,
	HeroEnum::Sakura,
	HeroEnum::Sai,
	HeroEnum::Kakashi,
	"Guy",
	HeroEnum::Asuma,
	HeroEnum::Shikamaru,
	HeroEnum::Ino,
	HeroEnum::Choji,
	HeroEnum::Kiba,
	HeroEnum::Hinata,
	HeroEnum::Shino,
	HeroEnum::Neji,
	HeroEnum::Tenten,
	HeroEnum::Lee,
	HeroEnum::Hiruzen,
	HeroEnum::Tobirama,
	HeroEnum::MinatoHokage,
	HeroEnum::Jiraiya,
	HeroEnum::Tsunade,

	// Page 2: Sand, Sound, Sannin & Akatsuki (21)
	HeroEnum::Gaara,
	HeroEnum::Kankuro,
	"Temari",
	HeroEnum::Chiyo,
	HeroEnum::Orochimaru,
	"Fuu",
	HeroEnum::Kimimaro,
	HeroEnum::ImmortalSasuke,
	HeroEnum::Karin,
	HeroEnum::Suigetsu,
	HeroEnum::Jugo,
	HeroEnum::Itachi,
	HeroEnum::Kisame,
	HeroEnum::Deidara,
	"Sasori",
	HeroEnum::Hidan,
	HeroEnum::Kakuzu,
	HeroEnum::Konan,
	HeroEnum::Pain,
	HeroEnum::ObitoRikudou,

	// Page 3: New Shinobi
	"YugitoEdo",
	"MadaraUchiha",
	HeroEnum::Yagura,
	HeroEnum::HanJinchuriki,
	HeroEnum::Toneri,

	// v1.27 server characters
	HeroEnum::Kurenai,
	HeroEnum::Kabuto,
	HeroEnum::Anko,

	// 5 Kage pack
	HeroEnum::Hashirama,
	HeroEnum::Ay,
	HeroEnum::Mei,
	HeroEnum::Onoki,

	// NSWOS pack
	HeroEnum::Utakata,
	HeroEnum::Ashura,
	HeroEnum::Mifune,
	HeroEnum::Izuna,
	HeroEnum::Kaguya,
	HeroEnum::Hagoromo,
	HeroEnum::Juzo,
	HeroEnum::Shisui,
	HeroEnum::Zabuza,
	HeroEnum::Menma,
	HeroEnum::Dankato,
	HeroEnum::Genma,

	// v1.27 official batch characters
	HeroEnum::Danzo,
	HeroEnum::Fu,
	HeroEnum::Torune,
	HeroEnum::Jirobo,
	HeroEnum::Kidomaru,
	HeroEnum::SakonUkon,
	HeroEnum::Tayuya,
	HeroEnum::Zetsu,

	// Page 4: NSWOS 2.01 batch
	HeroEnum::Cee,
	HeroEnum::Hayate,
	HeroEnum::Iruka,
	HeroEnum::Darui,
	HeroEnum::Ao,
	HeroEnum::Mizuki,
	HeroEnum::Aoba,
	HeroEnum::Chojuro,
	HeroEnum::Kushimaru,
	HeroEnum::Omoi,
	HeroEnum::Raido,
	HeroEnum::Motoi,
	HeroEnum::Ibiki,
	HeroEnum::ShindenSasuke,
	HeroEnum::NarutoHokage,
	HeroEnum::Isshiki,
};

constexpr size_t kHeroNum =  std::size(kHeroList);