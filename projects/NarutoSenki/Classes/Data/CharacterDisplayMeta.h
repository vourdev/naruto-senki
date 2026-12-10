#pragma once
#include "Data/CharacterRegistry.h"
#include <cctype>
#include <string>
#include <unordered_map>

/**
 * Centralized base-character display name metadata shared across HUD notifications
 * (Has Slain) and UI previews. Resolves transform forms/clones/aliases to their
 * canonical base character name (e.g. ShindenSasuke -> ImmortalSasuke -> UCHIHA SASUKE).
 */
class CharacterDisplayMeta
{
public:
	static std::string resolveCanonicalBase(const std::string &unitId)
	{
		if (unitId.empty())
			return "";

		// Handle aliases/clones not explicitly listed in CharacterRegistry::getBaseCharacter
		static const std::unordered_map<std::string, const char *> kExtraAliases = {
			{"NarutoSage", "Naruto"},
			{"NarutoRikudo", "Naruto"},
			{"NarutoHarem", "Naruto"},
			{"NarutoClone", "Naruto"},
			{"SageNarutoClone", "Naruto"},
			{"RikudoNarutoClone", "Naruto"},
			{"JiraiyaSage", "Jiraiya"},
			{"ETMadara", "MadaraUchiha"},
			{"Anko3", "Anko"},
			{"Jugo2", "Jugo"},
			{"Kimimaro2", "Kimimaro"},
			{"Dummy1", "Dummy"},
			{"Dummy2", "Dummy"},
			// summons without own portrait art: Has Slain shows the master
			{"OugaYatsumeDog", "OugaYatsume"},
			// PainChikusudo skill05 cameo: the stock Naraka Path re-imported under its own namespace
			{"PainChikusudoNaraka", "NarakaPath"},
		};
		auto aliasIt = kExtraAliases.find(unitId);
		if (aliasIt != kExtraAliases.end())
			return aliasIt->second;

		const char *base = CharacterRegistry::getBaseCharacter(unitId);
		return base ? std::string(base) : unitId;
	}

	static std::string getBaseDisplayName(const std::string &unitId)
	{
		if (unitId.empty())
			return "";

		std::string canonical = resolveCanonicalBase(unitId);

		static const std::unordered_map<std::string, const char *> kDisplayNames = {
			// Page 1: Konoha
			{"Naruto", "UZUMAKI NARUTO"},
			{"NarutoKuramaLink", "UZUMAKI NARUTO"}, // same label as lua/class/HeroDisplayConfig.lua
			{"Sakura", "HARUNO SAKURA"},
			{"Sai", "SAI"},
			{"Kakashi", "HATAKE KAKASHI"},
			{"Lee", "ROCK LEE"},
			{"Neji", "HYUGA NEJI"},
			{"Tenten", "TENTEN"},
			{"Guy", "MAITO GAI"},
			{"Shikamaru", "NARA SHIKAMARU"},
			{"Ino", "YAMANAKA INO"},
			{"Choji", "AKIMICHI CHOJI"},
			{"Asuma", "SARUTOBI ASUMA"},
			{"Kiba", "INUZUKA KIBA"},
			{"Hinata", "HYUGA HINATA"},
			{"HinataWar", "HYUGA HINATA"},
			{"Shino", "ABURAME SHINO"},
			{"Kurenai", "YUHI KURENAI"},
			{"Hashirama", "SENJU HASHIRAMA"},
			{"Tobirama", "SENJU TOBIRAMA"},
			{"Hiruzen", "SARUTOBI HIRUZEN"},
			{"MinatoHokage", "NAMIKAZE MINATO"},
			{"Jiraiya", "JIRAIYA"},
			{"Tsunade", "TSUNADE"},
			{"Orochimaru", "OROCHIMARU"},
			{"Kabuto", "YAKUSHI KABUTO"},
			// Page 2: Sand, Taka, Akatsuki & Kage
			{"Gaara", "GAARA"},
			{"Kankuro", "KANKURO"},
			{"Temari", "TEMARI"},
			{"Chiyo", "CHIYO"},
			{"ImmortalSasuke", "UCHIHA SASUKE"},
			{"Sasuke", "UCHIHA SASUKE"},
			{"Suigetsu", "HOZUKI SUIGETSU"},
			{"Karin", "KARIN"},
			{"Jugo", "JUGO"},
			{"Itachi", "UCHIHA ITACHI"},
			{"Kisame", "HOSHIGAKI KISAME"},
			{"Deidara", "DEIDARA"},
			{"Sasori", "SASORI"},
			{"Kakuzu", "KAKUZU"},
			{"Hidan", "HIDAN"},
			{"Konan", "KONAN"},
			{"Pain", "PAIN TENDO"},
			{"Nagato", "NAGATO EDO TENSEI"},
			{"PainChikusudo", "PAIN CHIKUSUDO"},
			{"PainNingendo", "PAIN NINGENDO"},
			{"NagatoKid", "NAGATO KID"},
			{"PainShurado", "PAIN SHURADO"},
			// V8 sprite pack batch
			{"Fugaku", "UCHIHA FUGAKU"},
			{"Gengetsu", "HOZUKI GENGETSU"},
			{"KinkakuGinkaku", "KINKAKU & GINKAKU"},
			{"KashinKoji", "KASHIN KOJI"},
			{"ObitoRikudou", "UCHIHA OBITO"},
			{"ObitoZetsu", "UCHIHA OBITO"},
			{"Tobi", "TOBI"},
			{"Kimimaro", "KIMIMARO"},
			{"Fuu", "FUU"},
			{"Anko", "MITARASHI ANKO"},
			{"Ay", "RAIKAGE A"},
			{"Mei", "TERUMI MEI"},
			{"Onoki", "ONOKI"},
			// Page 3: Edo, Otsutsuki & Sound Four
			{"MadaraEMS", "UCHIHA MADARA"},
			{"MadaraUchiha", "UCHIHA MADARA"},
			{"YugitoEdo", "NII YUGITO"},
			{"Yagura", "KARATACHI YAGURA"},
			{"HanJinchuriki", "HAN"},
			{"RoshiEdo", "ROSHI"},
			{"Toneri", "OTSUTSUKI TONERI"},
			{"Utakata", "UTAKATA"},
			{"Mifune", "MIFUNE"},
			{"Izuna", "UCHIHA IZUNA"},
			{"Ashura", "OTSUTSUKI ASHURA"},
			{"Hagoromo", "OTSUTSUKI HAGOROMO"},
			{"Kaguya", "OTSUTSUKI KAGUYA"},
			{"Isshiki", "OTSUTSUKI ISSHIKI"},
			{"Juzo", "BIWA JUZO"},
			{"Shisui", "UCHIHA SHISUI"},
			{"Zabuza", "MOMOCHI ZABUZA"},
			{"Menma", "UZUMAKI MENMA"},
			{"Dankato", "KATO DAN"},
			{"Genma", "SHIRANUI GENMA"},
			{"Danzo", "SHIMURA DANZO"},
			{"Fu", "YAMANAKA FU"},
			{"Torune", "ABURAME TORUNE"},
			{"Jirobo", "JIROBO"},
			{"Kidomaru", "KIDOMARU"},
			{"Sakon&Ukon", "SAKON & UKON"},
			{"Tayuya", "TAYUYA"},
			{"Zetsu", "ZETSU"},
			// Page 4: 2.01 & Extra
			{"Muu", "MUU"},
			{"Hayate", "GEKKO HAYATE"},
			{"Iruka", "UMINO IRUKA"},
			{"Darui", "DARUI"},
			{"Ao", "AO"},
			{"Chojuro", "CHOJURO"},
			{"Kushimaru", "KURIARARE KUSHIMARU"},
			{"Omoi", "OMOI"},
			{"Ibiki", "MORINO IBIKI"},
			{"Yamato", "YAMATO"},
			{"Mangetsu", "HOZUKI MANGETSU"},
			{"NarutoHokage", "UZUMAKI NARUTO"},
			{"Hamura", "OTSUTSUKI HAMURA"},
			{"Momoshiki", "OTSUTSUKI MOMOSHIKI"},
			{"Borushiki", "UZUMAKI BORUTO"},
			{"KonohamaruAdult", "SARUTOBI KONOHAMARU"},
			{"KillerBee", "KILLER BEE"},
			{"Kawaki", "KAWAKI"}, // KawakiAdult -> Kawaki via CharacterRegistry::getBaseCharacter
			{"Mitsuki", "MITSUKI"},
			{"OugaYatsume", "OUGA YATSUME"},
			{"Matsuri", "MATSURI"},
			{"RikudoSennin", "RIKUDO SENNIN"},
			{"UzumakiAshina", "UZUMAKI ASHINA"},
			{"UzumakiMito", "UZUMAKI MITO"},
			{"Sarada", "UCHIHA SARADA"},
			{"Kushina", "UZUMAKI KUSHINA"},
			{"Pakura", "PAKURA"},
			{"MetalLee", "METAL LEE"},
			{"SumireKakei", "SUMIRE KAKEI"},
			{"Akatsuchi", "AKATSUCHI"},
			{"Hanzo", "HANZO"},
			{"Haku", "HAKU"},
			{"Deepa", "DEEPA"},
			{"Inojin", "YAMANAKA INOJIN"},
			{"Jura", "JURA"},
			{"Shibai", "OTSUTSUKI SHIBAI"},
			{"Tsubaki", "KUROGANE TSUBAKI"},
			{"Urashiki", "OTSUTSUKI URASHIKI"},
			{"BorutoTBV", "UZUMAKI BORUTO"},
			{"HimawariTBV", "UZUMAKI HIMAWARI"},
			{"Code", "CODE"},
			{"Cee", "CEE"},
			{"Mizuki", "MIZUKI"},
			{"Aoba", "YAMASHIRO AOBA"},
			{"Raido", "NAMIASHI RAIDO"},
			{"Motoi", "MOTOI"},
			{"PainRoninSamurai", "PAIN RONIN SAMURAI"},
			{"TobiramaRoninSamurai", "TOBIRAMA RONIN SAMURAI"},
			{"Rin", "NOHARA RIN"},
			{"Raikage3", "THIRD RAIKAGE"},
			{"Rasa", "RASA"},
			{"ObitoWar", "OBITO (WAR MASK)"},
			{"ObitoUnmask", "OBITO (UNMASKED)"},
			{"ShinjuRyu", "SHINJU RYU"},
			{"KabutoSageMode", "KABUTO SAGE MODE"},
			{"TobiExtermination", "TOBI EXTERMINATION"},
			{"Hizashi", "HYUGA HIZASHI"},
			{"Delta", "DELTA"},
			// V12 batch
			{"Eida", "EIDA"},
			{"Mamushi", "MAMUSHI"},
			{"Namida", "SUZUMENO NAMIDA"},
			{"Hiruko", "HIRUKO"},
			{"JinpachiMunashi", "JINPACHI MUNASHI"},
			// Special entities & NPCs
			{"Dummy", "DUMMY"},
			{"Tower", "TOWER"},
			{"MG", "MAITO GAI"},
		};

		auto it = kDisplayNames.find(canonical);
		if (it != kDisplayNames.end())
			return it->second;

		// Dynamic PascalCase fallback for any future character not yet added to table
		std::string out;
		for (size_t i = 0; i < canonical.size(); ++i)
		{
			char ch = canonical[i];
			if (ch == '&')
			{
				out += " & ";
				continue;
			}
			if (i > 0 && std::isupper(static_cast<unsigned char>(ch)) &&
				std::islower(static_cast<unsigned char>(canonical[i - 1])))
			{
				out += ' ';
			}
			out += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
		}
		return out;
	}
};
