#pragma once
#include "Defines.h"
#include <functional>
#include <string>

/**
 * Centralized custom template for Has Slain / Tower Destroy kill notifications (Option B:
 * classic floating layout without background container, using unified typography and
 * dynamic base-character names resolved from CharacterDisplayMeta).
 */
class HasSlainTemplate : public Node
{
public:
	struct EventData
	{
		std::string killerId;
		std::string targetId;
		bool isTowerDestroy = false;
		uint32_t killStreak = 0;
	};

	struct StyleConfig
	{
		const char *fontFamily = "Fonts/njnaruto.ttf";
		int nameFontSize = 26;          // 2x supersampled (baseScale 0.5 -> ~13pt)
		int verbFontSize = 22;          // 2x supersampled (baseScale 0.5 -> ~11pt)
		float baseScale = 0.5f;

		ccColor3B killerColor = ccc3(255, 216, 96);      // Warm gold
		ccColor3B slainVerbColor = ccc3(245, 82, 54);    // Crimson orange
		ccColor3B destroyVerbColor = ccc3(255, 168, 48); // Amber gold
		ccColor3B targetColor = ccc3(255, 255, 255);     // Crisp white
		ccColor3B outlineColor = ccc3(10, 10, 14);
		float outlinePx = 1.4f;

		float portraitSize = 26.0f;
		float itemGap = 7.0f;
		float maxTotalWidth = 310.0f;   // Clamps wide names away from corner HUD/minimap
		float posYOffsetFromTop = 80.0f;

		float popInDuration = 0.18f;
		float popStartScale = 1.15f;
		float holdDuration = 2.0f;
	};

	static const StyleConfig &getStyle();
	static HasSlainTemplate *create(const EventData &data);

	void playNotification(const std::function<void()> &onComplete);

private:
	bool initWithEvent(const EventData &data);
	static Node *createOutlinedText(const std::string &text, const char *font, int fontSize,
									float scale, const ccColor3B &fillColor,
									const ccColor3B &outlineColor, float outlinePx);
	static Sprite *createPortraitSafe(const std::string &unitId, const std::string &fallbackUnit);
};
