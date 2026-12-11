#pragma once
#include "BGLayer.h"
#include "GameLayer.h"
#include "HudLayer.h"

class CharacterBase;
class Hero;

class LoadLayer : public Layer
{
public:
	LoadLayer();

	bool init();

	int loadNum;

	PROP_PTR(GameLayer, _gameLayer, GameLayer);
	PROP_PTR(BGLayer, _bgLayer, BGLayer);
	PROP_PTR(HudLayer, _hudLayer, HudLayer);

	bool _isHardCoreMode;
	bool _enableGear;

	void preloadAudio();
	void preloadIMG();
	// Hero voices / ougi clips decoded lazily on first use played late or not at all: preload each
	// match hero's sound closure (Audio/preload/<Hero>.txt, tools/compress_hero_audio.py --manifest).
	// Budget split evenly between heroes; mirrors compress_hero_audio.MATCH_AUDIO_BUDGET and stays
	// below Cocos2dxSound.MAX_LOADED_SOUNDS (256) so lazily loaded hits do not evict them.
	static constexpr int kMatchAudioBudget = 192;
	// Also called on a mid-match hero swap ({newName}): only the cache room left is used.
	static void preloadMatchAudio(const std::vector<std::string> &heroes);
	static void unloadMatchAudio();
	// start_music.ogg is 4.6 s: the battle (and its "Battle Start" voice) begins after it
	static constexpr float kStartJingleDelay = 0.3f;
	static constexpr float kLoadingSeconds = 5.2f;
	void playStartJingle(float dt);
	void onLoadFinish(float dt);

	CREATE_FUNC(LoadLayer);
	static void perloadCharIMG(const string &name);
	static void unloadCharIMG(CharacterBase *player);
	static void unloadAllCharsIMG(const vector<Hero *> &players);

private:
	void setLoadingAnimation(const char *player, int index);

	vector<string> loadVector;
};
