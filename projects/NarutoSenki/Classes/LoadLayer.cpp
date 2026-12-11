#include "LoadLayer.h"
#include "Online/OnlineService.h"
#include "GameMode/GameModeImpl.h"
#include "UI/OugisCutInTemplate.h"
#include "UI/NswosTheme.hpp"
#include "UI/NswosOptions.hpp"
#include "Utils/FormSheets.hpp"
#include "Enums/Audio.hpp"
#include "Data/CharacterRegistry.h"
#include <algorithm>
#include <map>
#include <set>

LoadLayer::LoadLayer()
{
	loadNum = 0;
	_hudLayer = nullptr;
	_bgLayer = nullptr;
	_hudLayer = nullptr;
	_isHardCoreMode = true;
	_enableGear = true;
}

bool LoadLayer::init()
{
	if (!Layer::init())
		return false;

	const auto &gd = getGameModeHandler()->getGameData();
	_enableGear = gd.enableGear;
	_isHardCoreMode = gd.isHardCore;

	return true;
}

void LoadLayer::preloadIMG()
{
	registerCustomHeroUISprites();
	formsheets::reset();
	auto herosDataVector = getGameModeHandler()->getHerosArray();
	int count = herosDataVector.size();
	if (s_GameMode == GameMode::OneVsOne || s_GameMode == GameMode::Training)
		count = 0;
	else if (s_GameMode == GameMode::Deathmatch) // 2v2
		count = 2;
	else if (s_GameMode == GameMode::Boss)
		count = 3;
	else if (count == 6) // 3v3
		count = 3;
	else if (count == 8) // 4v4
		count = 4;

	int i = 0;
	for (const auto &data : herosDataVector)
	{
		auto name = data.name;
		if (std::find(loadVector.begin(), loadVector.end(), name) == loadVector.end())
		{
			perloadCharIMG(name.c_str());
			loadVector.push_back(name);
		}

		(void)count; // the loading screen has no team walk animation
		i++;
	}

	auto *modeHandler = getGameModeHandler();
	extern GameMode s_GameMode;
	bool guardianPreload = false;
	if (s_GameMode == GameMode::Online)
	{
		online::GoBattle gb;
		guardianPreload = online::OnlineService::get()->goBattle(gb) && (gb.enemyGuardian || gb.teamGuardian);
	}
	else
	{
		guardianPreload = nswos::options::isEnemyGuardianEnabled() || nswos::options::isTeamGuardianEnabled();
	}
	if (modeHandler && modeHandler->hasAnyTowers() && guardianPreload)
	{
		addSprites(kGuardian_Han);
		addSprites(kGuardian_Roshi);
		KTools::prepareFileOGG(GuardianEnum::Han);
		KTools::prepareFileOGG(GuardianEnum::Roshi);
	}
	addSprites(kFlog_Kotetsu);
	addSprites(kFlog_FemalePain);

	addSprites(kFlog_Izumo);
	addSprites(kFlog_Kakashi);

	addSprites(kFlog_Pain);
	addSprites(kFlog_Obito);

	KTools::prepareFileOGG("Effect");
	KTools::prepareFileOGG("Ougis");
	SimpleAudioEngine::sharedEngine()->preloadEffect(START_MUSIC);
	SimpleAudioEngine::sharedEngine()->preloadEffect(BATTLE_START_SOUND);
	SimpleAudioEngine::sharedEngine()->preloadEffect(BATTLE_START1_SOUND);
	SimpleAudioEngine::sharedEngine()->preloadEffect(KILL1_SOUND);
	preloadMatchAudio(loadVector);

	// Loading screen (reference SelectLayer:onTips): a random cinematic tips image
	// zooms in from 1.365 to 0.465 (full screen), an English tip at the bottom, the Tomoe
	// spinner bottom-right.
	setRand();
	const int tipIdx = rand() % 11 + 1; // load/tips_1..11 (7..11: 736x414 art, own ratio)
	auto tipsImage = nswos::sprite(format("load/tips_{}", tipIdx), 1.365f);
	tipsImage->setPosition(Vec2(winSize.width / 2, winSize.height / 2));
	tipsImage->runAction(ScaleTo::create(1.6f, nswos::scale(format("load/tips_{}", tipIdx), 0.465f)));
	addChild(tipsImage);

	static const char *kTips[] = {
		"Tips : Team up with a powerful ninja!",
		"Tips : Kill flog to get more money",
		"Tips : Don't forget to use gear",
		"Tips : Destroy all enemy towers to win the match",
		"Tips : Choose your best ninja, to defeat very strong enemies",
		"Tips : Don't fight alone, wait for your teammates and beat it together",
		"Tips : Time your special attacks carefully for maximum impact.",
		"Tips : Don't get hit by enemy attacks too often to preserve your life",
		"Tips : Use combo moves for stronger attacks",
		"Tips : Keep an eye on the mini-map to stay aware of enemy movements",
		"Tips : Fill your chakra bar to unleash a powerful Ougi",
		"Tips : Retreat to your base to restore health when you are low",
		"Tips : Some ninja can transform into a stronger form, use it wisely",
		"Tips : Turn on AUTO to let your ninja fight on its own",
		"Tips : Practice your combos in Training before a real battle",
	};
	auto tip = CCLabelBMFont::create(kTips[rand() % (sizeof(kTips) / sizeof(kTips[0]))], nswos::kFont);
	tip->setScale(0.335f * nswos::K);
	tip->setPosition(Vec2(winSize.width / 2, winSize.height / 2 - nswos::u(166)));
	tip->setOpacity(0);
	tip->runAction(newSequence(DelayTime::create(1.6f), FadeIn::create(0.5f)));
	addChild(tip, 2);

	const Vec2 spin(winSize.width - nswos::u(34), nswos::u(60));
	auto ring1 = nswos::sprite("menu/loading_1", 0.13f);
	ring1->setPosition(spin);
	addChild(ring1, 2);
	auto ring2 = nswos::sprite("menu/loading_2", 0.13f);
	ring2->setPosition(spin);
	ring2->runAction(RepeatForever::create(RotateBy::create(2.0f, 196)));
	addChild(ring2, 2);
	auto tomoe = nswos::sprite("menu/loading_3", 0.11f);
	tomoe->setPosition(spin);
	tomoe->runAction(RepeatForever::create(RotateBy::create(2.0f, -196)));
	addChild(tomoe, 2);

	// NSWOS: the start jingle plays as the loading art appears (the fade reveals it after
	// ~0.3 s), the loading screen has no music, and the battle starts after the jingle ends so
	// it never covers the "Battle Start" voice.
	scheduleOnce(schedule_selector(LoadLayer::playStartJingle), kStartJingleDelay);
	scheduleOnce(schedule_selector(LoadLayer::onLoadFinish), kLoadingSeconds);
}

// Manifest clips preloaded for the current match; released by unloadMatchAudio at match end.
static std::set<std::string> s_matchClips;
// Clips each preloaded hero holds (loaded for it or already loaded by another hero): a mid-match
// swap releases the outgoing hero's clips no other hero holds, so the budget room comes back.
static std::map<std::string, std::set<std::string>> s_heroClips;

void LoadLayer::preloadMatchAudio(const std::vector<std::string> &heroes)
{
	auto *audio = SimpleAudioEngine::sharedEngine();
	for (const char *kill : {"kill2_1", "kill2_2", "kill2_3", "kill2_4", "kill3_1", "kill3_2", "kill3_3", "kill3_4", "kill4"})
		audio->preloadEffect(format("Audio/Menu/{}.ogg", kill).c_str());

	auto *fu = FileUtils::sharedFileUtils();
	for (size_t i = 0; i < heroes.size(); ++i)
	{
		const auto &hero = heroes[i];
		const size_t used = s_matchClips.size();
		const size_t room = used < size_t(kMatchAudioBudget) ? size_t(kMatchAudioBudget) - used : 0;
		// remaining room split between the heroes still to load: a short manifest leaves its share to the next
		const size_t share = room / (heroes.size() - i);
		const auto path = format("Audio/preload/{}.txt", hero);
		unsigned long size = 0;
		unsigned char *data = fu->isFileExist(path) ? fu->getFileData(path.c_str(), "r", &size) : nullptr;
		if (!data)
		{
			Diagnostics::logMissingAudio(hero.c_str(), path.c_str());
			continue;
		}
		const std::string text(reinterpret_cast<const char *>(data), size);
		delete[] data;
		size_t added = 0, pos = 0;
		while (pos < text.size() && added < share)
		{
			size_t end = text.find('\n', pos);
			if (end == std::string::npos)
				end = text.size();
			std::string clip = text.substr(pos, end - pos);
			pos = end + 1;
			if (!clip.empty() && clip.back() == '\r')
				clip.pop_back();
			if (clip.empty())
				continue;
			if (s_matchClips.insert(clip).second)
			{
				audio->preloadEffect(clip.c_str());
				++added;
			}
			if (s_matchClips.count(clip))
				s_heroClips[hero].insert(clip);
		}
	}
}

static bool heroStillInMatch(const std::string &key, const std::vector<std::string> &remaining)
{
	for (const auto &name : remaining)
		if (name == key || CharacterRegistry::getBaseCharacter(name) == key)
			return true;
	return false;
}

void LoadLayer::releaseMatchHeroAudio(const std::string &outgoing, const std::vector<std::string> &remaining)
{
	auto *audio = SimpleAudioEngine::sharedEngine();
	// a transformed hero swaps out under its form name; its manifest was loaded under the base name
	for (const std::string key : {outgoing, std::string(CharacterRegistry::getBaseCharacter(outgoing))})
	{
		auto it = s_heroClips.find(key);
		if (it == s_heroClips.end() || heroStillInMatch(key, remaining))
			continue;
		const std::set<std::string> clips = std::move(it->second);
		s_heroClips.erase(it);
		for (const auto &clip : clips)
		{
			const bool shared = std::any_of(s_heroClips.begin(), s_heroClips.end(),
											[&clip](const auto &held) { return held.second.count(clip) > 0; });
			if (shared)
				continue;
			audio->unloadEffect(clip.c_str());
			s_matchClips.erase(clip);
		}
	}
}

void LoadLayer::swapMatchAudio(const std::string &outgoing, const std::string &incoming,
							   const std::vector<std::string> &remaining)
{
	if (outgoing != incoming)
		releaseMatchHeroAudio(outgoing, remaining);
	preloadMatchAudio({incoming});
}

void LoadLayer::unloadMatchAudio()
{
	// Menu kill/battle cues stay loaded: they are never in a manifest.
	auto *audio = SimpleAudioEngine::sharedEngine();
	for (const auto &clip : s_matchClips)
		audio->unloadEffect(clip.c_str());
	s_matchClips.clear();
	s_heroClips.clear();
}

static void toggleAtlasShards(const string &heroName, const string &suffix, bool unload, const string &subFolder = "")
{
	auto fu = FileUtils::sharedFileUtils();
	auto folder = subFolder.empty() ? heroName : subFolder;
	for (int i = 2; i <= 60; ++i)
	{
		auto path = format("Unit/Ninja/{}/{}{}_{}.plist", folder, heroName, suffix, i);
		if (!fu->isFileExist(path))
			break;
		if (unload)
			removeSprites(path);
		else
			addSprites(path);
	}
}

static void toggleSkillAtlasShards(const string &heroName, bool unload)
{
	toggleAtlasShards(heroName, "_Skill", unload);
}

// Optional second skill sheet ({Hero}_Skill2.plist / {Hero}_Skill_2.plist) and its shards ({Hero}_Skill2_N.plist).
static void toggleSkill2Atlas(const string &heroName, bool unload)
{
	auto fu = FileUtils::sharedFileUtils();
	for (const auto &suffix : {"_Skill2.plist", "_Skill_2.plist"})
	{
		auto path = format("Unit/Ninja/{}/{}{}", heroName, heroName, suffix);
		if (fu->isFileExist(path))
		{
			if (unload)
				removeSprites(path);
			else
				addSprites(path);
		}
	}
	toggleAtlasShards(heroName, "_Skill2", unload);
	toggleAtlasShards(heroName, "_Skill_2", unload);
}

// Every sheet that belongs to a ninja: main, _Skill, _Skill2 and all their shards.
// Used for transform forms that must be resident before the transform happens mid-battle.
static void toggleCharSheets(const string &heroName, bool unload)
{
	formsheets::forEachCharSheet(heroName, [unload](const string &path) {
		if (unload)
			removeSprites(path);
		else
			addSprites(path);
	});
	if (unload)
		formsheets::unmark(heroName);
}

static void loadFormOnSelectOrDefer(const string &formName)
{
	extern GameMode s_GameMode;
	if (s_GameMode == GameMode::Online)
		toggleCharSheets(formName, false);
	else
		formsheets::defer(formName);
	KTools::prepareFileOGG(formName);
}

void LoadLayer::perloadCharIMG(const string &name)
{
	Texture2D::PVRImagesHavePremultipliedAlpha(true);
	OugisCutInTemplate::preloadForHero(name);

	auto path = format("Unit/Ninja/{}/{}_Skill.plist", name, name);
	if (FileUtils::sharedFileUtils()->isFileExist(path.c_str()))
		addSprites(path);
	// else
	// CCLOG("Not found file %s", path);

	KTools::prepareFileOGG(name);

	path = format("Unit/Ninja/{}/{}.plist", name, name);
	if (FileUtils::sharedFileUtils()->isFileExist(path.c_str()))
		addSprites(path);
	else
		Diagnostics::logMissingTexture("perloadCharIMG", path.c_str());

	toggleAtlasShards(name, "", false);
	toggleSkillAtlasShards(name, false);
	toggleSkill2Atlas(name, false);
	// Add extra sprites
	if (name == HeroEnum::Jiraiya)
	{
		addSprites(mk_ninja_plist("SageJiraiya"));
		KTools::prepareFileOGG(HeroEnum::SageJiraiya);
	}
	else if (name == HeroEnum::Kankuro)
	{
		addSprites(mk_kugutsu_plist("Karasu"));
		addSprites(mk_kugutsu_plist("Sanshouuo"));
		addSprites(mk_kugutsu_plist("Saso"));
	}
	else if (name == HeroEnum::Chiyo)
	{
		addSprites(mk_kugutsu_plist("Parents"));
	}
	else if (name == HeroEnum::Eida)
	{
		addSprites(mk_kugutsu_plist("EidaDaemon"));
		KTools::prepareFileOGG(KugutsuEnum::EidaDaemon);
	}
	else if (name == HeroEnum::Naruto)
	{
		addSprites(mk_ninja_plist("RikudoNaruto"));
		addSprites(mk_ninja_plist("SageNaruto"));
		addSprites(mk_kuchiyose_plist("Kurama"));
		KTools::prepareFileOGG(HeroEnum::SageNaruto);
		KTools::prepareFileOGG(HeroEnum::RikudoNaruto);
	}
	else if (name == HeroEnum::NarutoKuramaLink)
	{
		// big transform forms load on demand offline (eager in Online to avoid mid-battle UDP hitch)
		loadFormOnSelectOrDefer(HeroEnum::FinalNaruto);
		loadFormOnSelectOrDefer(HeroEnum::NarutoRikudou);
	}
	else if (name == HeroEnum::Lee)
	{
		addSprites(mk_ninja_plist("RockLee"));
	}
	else if (name == HeroEnum::Tsunade)
	{
		addSprites(mk_kuchiyose_plist("Slug"));
	}
	else if (name == HeroEnum::Deidara)
	{
		addSprites(mk_kuchiyose_plist("Centipede"));
	}
	else if (name == HeroEnum::PainChikusudo)
	{
		// Animal Path: skill01/02/04/05 setClone one species each and skill05 setSpawn
		// PainChikusudoNaraka + PainDevaPath, so every summon sheet must be resident up front (one sheet each).
		addSprites(mk_kuchiyose_plist("PainBanteng"));
		addSprites(mk_kuchiyose_plist("PainBadak"));
		addSprites(mk_kuchiyose_plist("PainKepiting"));
		addSprites(mk_kuchiyose_plist("PainKadal"));
		addSprites(mk_kuchiyose_plist("PainDevaPath"));
		addSprites(mk_kuchiyose_plist("PainChikusudoNaraka"));
	}
	else if (name == HeroEnum::ImmortalSasuke)
	{
		// Base Sasuke left the roster; the Susanoo/Amaterasu/tBuff frames ImmortalSasuke
		// used to borrow from Sasuke's sheets are vendored into ImmortalSasuke_2.
		// SasukeRinnegan is its transform form.
		loadFormOnSelectOrDefer(HeroEnum::SasukeRinnegan);
	}
	else if (name == HeroEnum::Kiba)
	{
		addSprites(mk_kuchiyose_plist("Akamaru"));
	}
	else if (name == HeroEnum::OugaYatsume)
	{
		addSprites(mk_kuchiyose_plist("OugaYatsumeDog"));
	}
	else if (name == HeroEnum::SumireKakei)
	{
		addSprites(mk_kuchiyose_plist("SumireKakeiNue"));
	}
	else if (name == HeroEnum::Sasori)
	{
		addSprites(mk_kugutsu_plist("ThirdKazekage"));
	}
	else if (name == HeroEnum::MinatoHokage || name == HeroEnum::HokageMinato)
	{
		// MinatoEdoKcm (Edo Tensei KCM pack) keeps every frame in its main shards.
		addSprites(mk_ninja_plist("MinatoEdoKcm"));
		toggleAtlasShards("MinatoEdoKcm", "", false);
		KTools::prepareFileOGG(HeroEnum::MinatoEdoKcm);
	}
	else if (name == HeroEnum::Guy)
	{
		addSprites("Unit/Ninja/Guy/MGRed.plist");
		toggleAtlasShards("MGRed", "", false, "Guy");
		addSprites("Unit/Ninja/Guy/MGRed_Skill.plist");
		toggleAtlasShards("MGRed_Skill", "", false, "Guy");
	}
	else if (name == HeroEnum::MadaraEMS)
	{
		KTools::prepareFileOGG(HeroEnum::MadaraUchiha);
		toggleCharSheets(HeroEnum::MadaraUchiha, false);
		toggleCharSheets(HeroEnum::MadaraSixPaths, false);
	}
	else if (name == HeroEnum::MadaraUchiha)
	{
		toggleSkillAtlasShards(HeroEnum::MadaraUchiha, false);
		addSprites(mk_ninja_plist("MadaraSixPaths"));
		addSprites("Unit/Ninja/MadaraSixPaths/MadaraSixPaths_Skill.plist");
		toggleSkillAtlasShards(HeroEnum::MadaraSixPaths, false);
	}
	else if (name == HeroEnum::Hashirama)
	{
		// Hashirama -> SageHashirama (setTransform in skill05)
		toggleCharSheets(HeroEnum::SageHashirama, false);
		KTools::prepareFileOGG(HeroEnum::SageHashirama);
	}
	else if (name == HeroEnum::Danzo)
	{
		toggleCharSheets(HeroEnum::DanzoAwakened, false);
		KTools::prepareFileOGG(HeroEnum::DanzoAwakened);
	}
	else if (name == HeroEnum::Fu)
	{
		toggleCharSheets(HeroEnum::Torune, false);
		KTools::prepareFileOGG(HeroEnum::Torune);
	}
	else if (name == HeroEnum::ObitoRikudou)
	{
		// ObitoRikudou -> ObitoZetsu (setTransform at the end of skill05)
		loadFormOnSelectOrDefer(HeroEnum::ObitoZetsu);
	}
	else if (name == HeroEnum::ObitoWar)
	{
		// ObitoWar -> ObitoUnmask (setTransform at the end of skill05); the form loads on demand
		loadFormOnSelectOrDefer(HeroEnum::ObitoUnmask);
	}
	else if (name == HeroEnum::NarutoHokage)
	{
		loadFormOnSelectOrDefer(HeroEnum::NarutoBaryon);
	}
	else if (name == HeroEnum::Borushiki)
	{
		// Borushiki -> BorutoTBV (setTransform at the end of skill05); the form loads on demand
		loadFormOnSelectOrDefer(HeroEnum::BorutoTBV);
	}
	else if (name == HeroEnum::Kawaki)
	{
		// Kawaki -> KawakiAdult (setTransform at the end of skill05); form loads on demand
		loadFormOnSelectOrDefer(HeroEnum::KawakiAdult);
	}
	else if (name == HeroEnum::Kabuto)
	{
		// Kabuto -> KabutoSageMode (setTransform at the end of skill05); form loads on demand
		loadFormOnSelectOrDefer(HeroEnum::KabutoSageMode);
	}
	else if (name == HeroEnum::Pain)
	{
		// Pain -> PainBreakArmor (setTransform at the end of skill05); form loads on demand
		loadFormOnSelectOrDefer(HeroEnum::PainBreakArmor);
	}
	else if (name == HeroEnum::Sarada)
	{
		// Sarada -> SaradaAdult (setTransform at the end of skill05); form loads on demand
		loadFormOnSelectOrDefer(HeroEnum::SaradaAdult);
	}
	else if (name == HeroEnum::Mitsuki)
	{
		// Mitsuki -> MitsukiTBV (setTransform at the end of skill05); form loads on demand
		loadFormOnSelectOrDefer(HeroEnum::MitsukiTBV);
	}
	else if (name == HeroEnum::Menma)
	{
		loadFormOnSelectOrDefer(HeroEnum::MenmaUnmasked);
	}
	else if (name == HeroEnum::LeeBruceLee)
	{
		loadFormOnSelectOrDefer(HeroEnum::RockLeeBruceLee);
	}
	else if (name == HeroEnum::Momoshiki)
	{
		toggleCharSheets(HeroEnum::MomoshikiImmortal, false);
		KTools::prepareFileOGG(HeroEnum::MomoshikiImmortal);
	}
}

void LoadLayer::unloadCharIMG(CharacterBase *c)
{
	if (c == nullptr || c->isClone() || c->isSummon() || c->isKugutsu() || c->isGuardian())
	{
		return;
	}

	auto name = c->getName();
	auto path = format("Unit/Ninja/{}/{}.plist", name, name);
	if (FileUtils::sharedFileUtils()->isFileExist(path.c_str()))
		removeSprites(path);
	auto skillPath = format("Unit/Ninja/{}/{}_Skill.plist", name, name);
	if (FileUtils::sharedFileUtils()->isFileExist(skillPath.c_str()))
		removeSprites(skillPath);

	toggleAtlasShards(name, "", true);
	toggleSkillAtlasShards(name, true);
	toggleSkill2Atlas(name, true);

	if (c->isPlayerOrCom())
	{
		KTools::prepareFileOGG(name, true);
	}

	if (name == HeroEnum::Jiraiya || name == HeroEnum::SageJiraiya)
	{
		removeSprites(mk_ninja_plist("Jiraiya"));
		removeSprites(mk_ninja_plist("SageJiraiya"));
		KTools::prepareFileOGG(HeroEnum::Jiraiya, true);
		KTools::prepareFileOGG(HeroEnum::SageJiraiya, true);
	}
	else if (name == HeroEnum::Kankuro)
	{
		removeSprites(mk_kugutsu_plist("Karasu"));
		removeSprites(mk_kugutsu_plist("Sanshouuo"));
		removeSprites(mk_kugutsu_plist("Saso"));
	}
	else if (name == HeroEnum::Naruto || name == HeroEnum::SageNaruto || name == HeroEnum::RikudoNaruto)
	{
		removeSprites(mk_ninja_plist("Naruto"));
		removeSprites(mk_ninja_plist("SageNaruto"));
		removeSprites(mk_ninja_plist("RikudoNaruto"));
		removeSprites(mk_kuchiyose_plist("Kurama"));
		KTools::prepareFileOGG(HeroEnum::Naruto, true);
		KTools::prepareFileOGG(HeroEnum::SageNaruto, true);
		KTools::prepareFileOGG(HeroEnum::RikudoNaruto, true);
	}
	else if (name == HeroEnum::NarutoKuramaLink || name == HeroEnum::FinalNaruto || name == HeroEnum::NarutoRikudou)
	{
		KTools::prepareFileOGG(HeroEnum::NarutoKuramaLink, true);
		KTools::prepareFileOGG(HeroEnum::FinalNaruto, true);
		KTools::prepareFileOGG(HeroEnum::NarutoRikudou, true);
		toggleCharSheets(HeroEnum::NarutoKuramaLink, true);
		toggleCharSheets(HeroEnum::FinalNaruto, true);
		toggleCharSheets(HeroEnum::NarutoRikudou, true);
	}
	else if (name == HeroEnum::RockLee)
	{
		removeSprites(mk_ninja_plist("Lee"));
	}
	else if (name == HeroEnum::Lee)
	{
		removeSprites(mk_ninja_plist("RockLee"));
	}
	else if (name == HeroEnum::ImmortalSasuke || name == HeroEnum::SasukeImmortal || name == HeroEnum::SasukeRinnegan)
	{
		// The unit may still be transformed when the match ends: release both forms.
		KTools::prepareFileOGG(HeroEnum::ImmortalSasuke, true);
		KTools::prepareFileOGG(HeroEnum::SasukeRinnegan, true);
		toggleCharSheets(HeroEnum::ImmortalSasuke, true);
		toggleCharSheets(HeroEnum::SasukeRinnegan, true);
	}
	else if (name == HeroEnum::ShindenSasuke)
	{
		KTools::prepareFileOGG(HeroEnum::ShindenSasuke, true);
		toggleCharSheets(HeroEnum::ShindenSasuke, true);
	}
	else if (name == HeroEnum::Tsunade)
	{
		removeSprites(mk_kuchiyose_plist("Slug"));
	}
	else if (name == HeroEnum::Deidara)
	{
		removeSprites(mk_kuchiyose_plist("Centipede"));
	}
	else if (name == HeroEnum::Kiba)
	{
		removeSprites(mk_kuchiyose_plist("Akamaru"));
	}
	else if (name == HeroEnum::OugaYatsume)
	{
		removeSprites(mk_kuchiyose_plist("OugaYatsumeDog"));
	}
	else if (name == HeroEnum::SumireKakei)
	{
		removeSprites(mk_kuchiyose_plist("SumireKakeiNue"));
	}
	else if (name == HeroEnum::PainChikusudo)
	{
		removeSprites(mk_kuchiyose_plist("PainBanteng"));
		removeSprites(mk_kuchiyose_plist("PainBadak"));
		removeSprites(mk_kuchiyose_plist("PainKepiting"));
		removeSprites(mk_kuchiyose_plist("PainKadal"));
		removeSprites(mk_kuchiyose_plist("PainDevaPath"));
		removeSprites(mk_kuchiyose_plist("PainChikusudoNaraka"));
	}
	else if (name == HeroEnum::Sasori)
	{
		removeSprites(mk_kugutsu_plist("ThirdKazekage"));
	}
	else if (name == HeroEnum::Eida)
	{
		removeSprites(mk_kugutsu_plist("EidaDaemon"));
		KTools::prepareFileOGG(KugutsuEnum::EidaDaemon, true);
	}
	else if (name == HeroEnum::MinatoHokage || name == HeroEnum::HokageMinato || name == HeroEnum::MinatoEdoKcm)
	{
		toggleCharSheets(HeroEnum::MinatoHokage, true);
		toggleCharSheets(HeroEnum::MinatoEdoKcm, true);
		KTools::prepareFileOGG(HeroEnum::MinatoHokage, true);
		KTools::prepareFileOGG(HeroEnum::MinatoEdoKcm, true);
	}
	else if (name == HeroEnum::Guy)
	{
		removeSprites("Unit/Ninja/Guy/MGRed.plist");
		toggleAtlasShards("MGRed", "", true, "Guy");
		removeSprites("Unit/Ninja/Guy/MGRed_Skill.plist");
		toggleAtlasShards("MGRed_Skill", "", true, "Guy");
	}
	else if (name == HeroEnum::MadaraEMS || name == HeroEnum::MadaraUchiha || name == HeroEnum::MadaraSixPaths)
	{
		KTools::prepareFileOGG(HeroEnum::MadaraEMS, true);
		KTools::prepareFileOGG(HeroEnum::MadaraUchiha, true);
		toggleCharSheets(HeroEnum::MadaraEMS, true);
		toggleCharSheets(HeroEnum::MadaraUchiha, true);
		toggleCharSheets(HeroEnum::MadaraSixPaths, true);
	}
	else if (name == HeroEnum::Hashirama || name == HeroEnum::SageHashirama)
	{
		toggleCharSheets(HeroEnum::Hashirama, true);
		toggleCharSheets(HeroEnum::SageHashirama, true);
		KTools::prepareFileOGG(HeroEnum::Hashirama, true);
		KTools::prepareFileOGG(HeroEnum::SageHashirama, true);
	}
	else if (name == HeroEnum::ObitoRikudou || name == HeroEnum::ObitoZetsu)
	{
		toggleCharSheets(HeroEnum::ObitoRikudou, true);
		toggleCharSheets(HeroEnum::ObitoZetsu, true);
		KTools::prepareFileOGG(HeroEnum::ObitoRikudou, true);
		KTools::prepareFileOGG(HeroEnum::ObitoZetsu, true);
	}
	else if (name == HeroEnum::ObitoWar || name == HeroEnum::ObitoUnmask)
	{
		toggleCharSheets(HeroEnum::ObitoWar, true);
		toggleCharSheets(HeroEnum::ObitoUnmask, true);
		KTools::prepareFileOGG(HeroEnum::ObitoWar, true);
		KTools::prepareFileOGG(HeroEnum::ObitoUnmask, true);
	}
	else if (name == HeroEnum::NarutoHokage || name == HeroEnum::NarutoBaryon)
	{
		toggleCharSheets(HeroEnum::NarutoHokage, true);
		toggleCharSheets(HeroEnum::NarutoBaryon, true);
		KTools::prepareFileOGG(HeroEnum::NarutoHokage, true);
		KTools::prepareFileOGG(HeroEnum::NarutoBaryon, true);
	}
	else if (name == HeroEnum::Borushiki || name == HeroEnum::BorutoTBV)
	{
		toggleCharSheets(HeroEnum::Borushiki, true);
		toggleCharSheets(HeroEnum::BorutoTBV, true);
		KTools::prepareFileOGG(HeroEnum::Borushiki, true);
		KTools::prepareFileOGG(HeroEnum::BorutoTBV, true);
	}
	else if (name == HeroEnum::Kawaki || name == HeroEnum::KawakiAdult)
	{
		toggleCharSheets(HeroEnum::Kawaki, true);
		toggleCharSheets(HeroEnum::KawakiAdult, true);
		KTools::prepareFileOGG(HeroEnum::Kawaki, true);
		KTools::prepareFileOGG(HeroEnum::KawakiAdult, true);
	}
	else if (name == HeroEnum::Kabuto || name == HeroEnum::KabutoSageMode)
	{
		toggleCharSheets(HeroEnum::Kabuto, true);
		toggleCharSheets(HeroEnum::KabutoSageMode, true);
		KTools::prepareFileOGG(HeroEnum::Kabuto, true);
		KTools::prepareFileOGG(HeroEnum::KabutoSageMode, true);
	}
	else if (name == HeroEnum::Momoshiki || name == HeroEnum::MomoshikiImmortal)
	{
		toggleCharSheets(HeroEnum::Momoshiki, true);
		toggleCharSheets(HeroEnum::MomoshikiImmortal, true);
		KTools::prepareFileOGG(HeroEnum::Momoshiki, true);
		KTools::prepareFileOGG(HeroEnum::MomoshikiImmortal, true);
	}
	else if (name == HeroEnum::Danzo || name == HeroEnum::DanzoAwakened)
	{
		toggleCharSheets(HeroEnum::Danzo, true);
		toggleCharSheets(HeroEnum::DanzoAwakened, true);
		KTools::prepareFileOGG(HeroEnum::Danzo, true);
		KTools::prepareFileOGG(HeroEnum::DanzoAwakened, true);
	}
	else if (name == HeroEnum::Pain || name == HeroEnum::PainBreakArmor)
	{
		toggleCharSheets(HeroEnum::Pain, true);
		toggleCharSheets(HeroEnum::PainBreakArmor, true);
		KTools::prepareFileOGG(HeroEnum::Pain, true);
		KTools::prepareFileOGG(HeroEnum::PainBreakArmor, true);
	}
	else if (name == HeroEnum::Sarada || name == HeroEnum::SaradaAdult)
	{
		toggleCharSheets(HeroEnum::Sarada, true);
		toggleCharSheets(HeroEnum::SaradaAdult, true);
		KTools::prepareFileOGG(HeroEnum::Sarada, true);
		KTools::prepareFileOGG(HeroEnum::SaradaAdult, true);
	}
	else if (name == HeroEnum::Mitsuki || name == HeroEnum::MitsukiTBV)
	{
		toggleCharSheets(HeroEnum::Mitsuki, true);
		toggleCharSheets(HeroEnum::MitsukiTBV, true);
		KTools::prepareFileOGG(HeroEnum::Mitsuki, true);
		KTools::prepareFileOGG(HeroEnum::MitsukiTBV, true);
	}
	else if (name == HeroEnum::Fu || name == HeroEnum::Torune)
	{
		toggleCharSheets(HeroEnum::Fu, true);
		toggleCharSheets(HeroEnum::Torune, true);
		KTools::prepareFileOGG(HeroEnum::Fu, true);
		KTools::prepareFileOGG(HeroEnum::Torune, true);
	}
	else if (name == HeroEnum::Menma || name == HeroEnum::MenmaUnmasked)
	{
		toggleCharSheets(HeroEnum::Menma, true);
		toggleCharSheets(HeroEnum::MenmaUnmasked, true);
		KTools::prepareFileOGG(HeroEnum::Menma, true);
		KTools::prepareFileOGG(HeroEnum::MenmaUnmasked, true);
	}
	else if (name == HeroEnum::LeeBruceLee || name == HeroEnum::RockLeeBruceLee)
	{
		toggleCharSheets(HeroEnum::LeeBruceLee, true);
		toggleCharSheets(HeroEnum::RockLeeBruceLee, true);
		KTools::prepareFileOGG(HeroEnum::LeeBruceLee, true);
		KTools::prepareFileOGG(HeroEnum::RockLeeBruceLee, true);
	}
}

void LoadLayer::unloadAllCharsIMG(const vector<Hero *> &players)
{
	unloadMatchAudio();
	vector<string> unloadVector(players.size());
	for (auto player : players)
	{
		auto name = player->getName();
		if (std::find(unloadVector.begin(), unloadVector.end(), name) == unloadVector.end())
		{
			unloadCharIMG(player);
			unloadVector.push_back(name);
		}
	}
}

void LoadLayer::setLoadingAnimation(const char *player, int index)
{
	Sprite *loadingAvator = nullptr;
	auto walkFrame = getSpriteFrame(format("{}_Walk_01", player));
	if (walkFrame)
		loadingAvator = Sprite::createWithSpriteFrame(walkFrame);
	else
	{
		const string slainPath = nswos::path("hero/slain/" + string(player));
		if (FileUtils::sharedFileUtils()->isFileExist(slainPath))
			loadingAvator = Sprite::create(slainPath.c_str());
		else if (FileUtils::sharedFileUtils()->isFileExist(nswos::path("hero/slain/Naruto")))
			loadingAvator = Sprite::create(nswos::path("hero/slain/Naruto").c_str());
	}
	if (!loadingAvator)
		return;

	loadingAvator->setFlipX(true);
	loadingAvator->setPosition(Vec2(winSize.width - 100 + index * 16, 30));
	loadingAvator->setAnchorPoint(Vec2(0, 0));

	ssize_t frameCount = is_same(player, HeroEnum::Konan) ? 1 : 7;
	Vector<SpriteFrame *> animeFrames;
	for (int i = 1; i < frameCount; i++)
	{
		auto frame = getSpriteFrame("{}_Walk_{:02d}", player, i);
		if (frame)
			animeFrames.pushBack(frame);
	}

	if (!animeFrames.empty())
	{
		auto tempAnimation = Animation::createWithSpriteFrames(animeFrames, 1.0f / 10.0f);
		if (tempAnimation)
		{
			auto tempAction = Animate::create(tempAnimation);
			if (tempAction)
			{
				auto animAction = RepeatForever::create(tempAction);
				loadingAvator->runAction(animAction);
			}
		}
	}

	addChild(loadingAvator);
}

void LoadLayer::playStartJingle(float dt)
{
	SimpleAudioEngine::sharedEngine()->stopBackgroundMusic();
	if (nswos::options::isVoiceEnabled())
		SimpleAudioEngine::sharedEngine()->playEffect(START_MUSIC);
}

void LoadLayer::preloadAudio()
{
	auto bg_src = _enableGear ? "blue_bg.png" : "red_bg.png";
	Sprite *bgSprite = Sprite::create(bg_src);

	FULL_SCREEN_SPRITE(bgSprite);
	bgSprite->setAnchorPoint(Vec2(0, 0));
	bgSprite->setPosition(Vec2(0, 0));
	addChild(bgSprite, -5);

	preloadIMG();
}

void LoadLayer::onLoadFinish(float dt)
{
	Scene *gameScene = Scene::create();

	_hudLayer = HudLayer::create();

	_gameLayer = GameLayer::create();
	_gameLayer->setHudLayer(_hudLayer);
	_gameLayer->setTotalKills(0);
	_gameLayer->setTotalTime(0);
	_gameLayer->initHeros();

	_bgLayer = BGLayer::create();
	_bgLayer->initBg(_gameLayer->mapId);

	_hudLayer->initHeroInterface();
	_gameLayer->invokeAllCallbacks();

	gameScene->addChild(_bgLayer, kBgOrder);
	gameScene->addChild(_gameLayer, kGameLayerOrder);
	gameScene->addChild(_hudLayer, kHudLayerOrder);

	extern GameMode s_GameMode;
	if (s_GameMode == GameMode::Online)
	{
		online::OnlineService::get()->notifyLoaded();
	}

	Director::sharedDirector()->replaceScene(TransitionFade::create(0.5f, gameScene));
}
