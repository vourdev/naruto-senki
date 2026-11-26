#pragma once
#include "Defines.h"
#include <functional>
#include <string>

/**
 * NSWOS-style Has Slain / Tower Destroy notification banner:
 * soft-feathered dark backdrop, circular metallic hero badges clipped via rp_mask,
 * "Defeated" / "has destroyed the tower." graphics, and animated crimson slash on victim.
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
		float portraitSize = 44.0f;     // 138px NSWOS ring scaled cleanly for 320pt HUD
		float itemGap = 6.0f;
		float bgScaleX = 0.56f;         // 317px -> ~178pt wide behind hero vs hero banner
		float bgScaleY = 0.52f;         // 84px -> ~44pt tall
		float destroyBgScaleX = 0.68f;  // 317px -> ~215pt wide behind tower destroy text
		float defeatScale = 0.42f;      // 162x40 -> ~68x17pt
		float destroyScale = 0.35f;     // 436x38 -> ~153x13pt
		float slashScale = 0.18f;       // 208x208 -> ~37x37pt, inside the 44pt victim badge

		float maxTotalWidth = 250.0f;   // Clamps clear of top-left HUD & top-right minimap
		float posYOffsetFromTop = 72.0f;

		float popInDuration = 0.16f;
		float popStartScale = 1.12f;
		float slashDelay = 0.08f;
		float slashDuration = 0.12f;
		float holdDuration = 1.85f;
	};

	static const StyleConfig &getStyle();
	static HasSlainTemplate *create(const EventData &data);

	void playNotification(const std::function<void()> &onComplete);

private:
	Sprite *_victimSlash = nullptr;

	bool initWithEvent(const EventData &data);
	static SpriteFrame *resolvePortraitFrame(const std::string &unitId, const std::string &fallbackUnit, bool &isAvatar);
	static Node *createCircularPortrait(const std::string &unitId, const std::string &fallbackUnit, float targetSize);
};
