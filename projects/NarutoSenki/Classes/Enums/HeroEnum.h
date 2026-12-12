#pragma once
#include "Enums/Enums.hpp"
#include <string>

namespace HeroEnum
{
	// Shinobi
	mk_const(Asuma);
	mk_const(Chiyo);
	mk_const(Choji);
	mk_const(Deidara);
	mk_const(Gaara);
	mk_const(Hidan);
	mk_const(Hinata);
	mk_const(Hiruzen);
	mk_const(Ino);
	mk_const(Itachi);
	// Jiraiya
	mk_const(Jiraiya);
	mk_const(SageJiraiya);

	mk_const(Jugo);
	mk_const(Kakashi);
	mk_const(Kakuzu);
	mk_const(Kankuro);
	mk_const(Karin);
	mk_const(Kiba);
	mk_const(Kimimaro);
	mk_const(Kisame);
	mk_const(Akatsuchi);
	mk_const(Konan);
	// Lee
	mk_const(Lee);
	mk_const(RockLee);

	mk_const(Nagato);
	// Naruto
	mk_const(Naruto);
	mk_const(SageNaruto);
	mk_const(RikudoNaruto);
	mk_const(NarutoKuramaLink);
	mk_const(FinalNaruto);
	mk_const(NarutoRikudou);
	mk_const(NarutoKCM);

	mk_const(Neji);
	mk_const(Orochimaru);
	// Pain
	mk_const(Pain);
	mk_const(PainChikusudo);
	mk_const(PainNingendo);
	mk_const(NagatoKid);
	mk_const(PainShurado);

	// V8 sprite pack batch
	mk_const(Fugaku);
	mk_const(Gengetsu);
	mk_const(KinkakuGinkaku);
	mk_const(KashinKoji);
	// V9 sprite pack batch
	mk_const(RikudoSennin);
	mk_const(UzumakiAshina);
	mk_const(UzumakiMito);
	// Ninja Pixel 4 batch
	mk_const(Sarada);
	mk_const(Kushina);
	mk_const(Pakura);
	mk_const(Hanzo);
	mk_const(Haku);
	mk_const(KabutoSageMode);

	// V10 sprite pack batch
	mk_const(Deepa);
	mk_const(Inojin);
	mk_const(Jura);
	mk_const(Shibai);
	mk_const(Tsubaki);
	mk_const(Urashiki);
	mk_const(BorutoTBV);
	mk_const(HimawariTBV);

	// Pain Chikusudo summons (V7 "Chikusudo")
	mk_const(PainBanteng);
	mk_const(PainBadak);
	mk_const(PainKepiting);
	mk_const(PainKadal);
	mk_const(PainDevaPath);
	mk_const(AnimalPath);
	mk_const(AsuraPath);
	mk_const(HumanPath);
	mk_const(PertaPath);
	mk_const(NarakaPath);

	mk_const(Sai);
	mk_const(Sakura);
	// Sasuke
	mk_const(Sasuke);
	mk_const(ImmortalSasuke);
	mk_const(SasukeRinnegan);
	mk_const(ShindenSasuke);
	mk_const(Isshiki);

	mk_const(Shikamaru);
	mk_const(Shino);
	mk_const(Suigetsu);
	mk_const(Tenten);
	mk_const(Tobi);
	mk_const(Tobirama);
	mk_const(Tsunade);

	// New Shinobi from NSVK
	mk_const(Dummy);
	mk_const(Dummy1);
	mk_const(Dummy2);
	mk_const(Fuu);
	mk_const(Guy);
	mk_const(HinataWar);
	mk_const(Jirobo);
	mk_const(Jugo2);
	mk_const(Kimimaro2);
	mk_const(MinatoHokage);
	mk_const(HokageMinato);
	mk_const(NarutoHarem);
	mk_const(Sasori);
	mk_const(Shizune);
	mk_const(Tayuya);
	mk_const(Temari);

	// Inverted name aliases
	mk_const(NarutoSage);
	mk_const(NarutoRikudo);
	mk_const(JiraiyaSage);
	mk_const(SasukeImmortal);
	mk_const(MadaraUchiha);
	mk_const(MadaraEMS);
	mk_const(MadaraSixPaths);

	// Custom Shinobi from NS PACK V2
	mk_const(YugitoEdo);
	mk_const(Yagura);
	mk_const(HanJinchuriki);
	mk_const(Toneri);
	mk_const(MinatoEdoKcm);
	mk_const(RoshiEdo);

	// v1.27 server characters
	mk_const(Anko);
	mk_const(Anko3);
	mk_const(Kabuto);
	mk_const(Kurenai);

	// 5 Kage pack
	mk_const(Hashirama);
	mk_const(SageHashirama);
	mk_const(Ay);
	mk_const(Mei);
	mk_const(Onoki);

	// Ported pack
	mk_const(Utakata);
	mk_const(Ashura);
	mk_const(Mifune);
	mk_const(Izuna);
	mk_const(Kaguya);
	mk_const(Hagoromo);
	mk_const(Juzo);
	mk_const(Shisui);
	mk_const(Zabuza);
	mk_const(Menma);
	mk_const(Dankato);
	mk_const(Genma);

	// 2.01 batch
	mk_const(Muu);
	mk_const(Hayate);
	mk_const(Iruka);
	mk_const(Darui);
	mk_const(Ao);
	mk_const(ObitoRikudou);
	mk_const(ObitoZetsu);
	mk_const(Chojuro);
	mk_const(Kushimaru);
	mk_const(Omoi);
	mk_const(Ibiki);
	mk_const(Yamato);
	mk_const(Mangetsu);
	mk_const(Hamura);
	mk_const(Momoshiki);
	mk_const(MomoshikiImmortal);
	mk_const(NarutoHokage);
	mk_const(NarutoBaryon);
	mk_const(Borushiki);
	mk_const(KonohamaruAdult);
	mk_const(Kawaki);
	mk_const(KawakiAdult);
	mk_const(Mitsuki);
	mk_const(OugaYatsume);
	mk_const(Matsuri);
	mk_const(KillerBee);
	mk_const(Code);
	mk_const(Cee);
	mk_const(Mizuki);
	mk_const(Aoba);
	mk_const(Raido);
	mk_const(Motoi);
	mk_const(PainRoninSamurai);
	mk_const(TobiramaRoninSamurai);
	mk_const(Rin);
	mk_const(Raikage3);
	mk_const(Rasa);
	mk_const(ObitoWar);

	// V11 late batch
	mk_const(MetalLee);
	mk_const(SumireKakei);
	mk_const(PainBreakArmor);
	mk_const(TobiExtermination);
	mk_const(Hizashi);
	mk_const(SaradaAdult);
	mk_const(MitsukiTBV);
	mk_const(Delta);

	// V12 batch
	mk_const(Eida);
	mk_const(Mamushi);
	mk_const(Namida);
	mk_const(Hiruko);

	// Obito War transform form (setTransform at the end of ObitoWar skill05)
	mk_const(ObitoUnmask);

	// Sprite pack additions
	mk_const(ShinjuRyu);
	mk_const(JinpachiMunashi);
	mk_const(MenmaUnmasked);
	mk_const(LeeBruceLee);
	mk_const(RockLeeBruceLee);

	inline bool isGuardianMaster(const std::string &name)
	{
		return name == Chiyo || name == Eida;
	}

	// v1.27 official batch characters
	mk_const(Danzo);
	mk_const(DanzoAwakened);
	mk_const(Fu);
	mk_const(Torune);
	mk_const(Kidomaru);
	constexpr const char *SakonUkon = "Sakon&Ukon";
	mk_const(Zetsu);

	// Bunshin
	mk_const(NarutoClone);
	mk_const(SageNarutoClone);
	mk_const(RikudoNarutoClone);

	// Guardian
	// Han, Roshi
	mk_const(Guardian);
} // namespace HeroEnum
