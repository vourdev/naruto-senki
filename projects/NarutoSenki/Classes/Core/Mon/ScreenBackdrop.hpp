#pragma once
#include "MonCommon.hpp"

/**
 * ScreenBackdrop — full-screen "other dimension" backdrop played by a Mon (ObitoZetsu ougi:
 * Mon ObitoZetsuJibaku, Dimension_Op curtain + Elemental_Dimension landscapes).
 *
 * The packed art is a fixed-size panorama placed relative to the spawning bullet, so on wide
 * screens it never covered the whole view (map visible at the top-left and along the bottom).
 * This Mon follows the camera instead: every frame it is scaled so the last frame of its
 * nAttack animation (the panorama that stays) covers the visible game area, and positioned so
 * that panorama is centred on the screen. The other frames (the opening curtain) keep their
 * placement relative to it. Drawn just above the map, behind every unit. No hitboxes.
 *
 * Art whose edges fade to transparent (OugaYatsume dimension, Mon OugaYatsumeDogOugaDm1 /
 * OugaYatsumeOugaDm2) declares the faded band in its Idle data,
 *   <p type="backdropInset">left,right,top,bottom</p>   (px of the reference frame's rect)
 * and only the opaque core inside it is scaled to cover the view.
 *
 * Towers share the units' depth (-y), so they would sit in front of the backdrop. While any
 * backdrop is on screen the towers drop to kMapOrder + 1 (above the map, below the backdrop at
 * kMapOrder + 2); heroes, minions and effects stay in front. The last backdrop to leave puts
 * the towers back at -y.
 */
class ScreenBackdrop : public CustomSpawnMonster
{
public:
	CREATE_FUNC(ScreenBackdrop);

	void onSpawn(CharacterBase *caster) override
	{
		// Backdrops are drawn only on the screen of the player who owns the skill. Elsewhere the Mon
		// stays alive (hitboxes and timing unchanged) but invisible and never moves the towers.
		const bool local = caster->isOwnedByLocalPlayer();
		if (!local)
		{
			setVisible(false);
		}
		caster->addMonEntry(this);
		pickReference();
		follow(0);
		attack(NAttack); // setDetonation at the end removes it
		getGameLayer()->addChild(this, isForeground() ? 100 : kMapOrder + 2);
		if (local && !isForeground())
		{
			if (s_active++ == 0)
				setTowersBehind(true);
			_counted = true;
		}
		schedule(schedule_selector(ScreenBackdrop::follow), 0.0f);
	}

protected:
	virtual bool isForeground() const { return false; }

public:

	void onExit() override
	{
		if (_counted)
		{
			_counted = false;
			if (--s_active == 0)
				setTowersBehind(false);
		}
		CustomSpawnMonster::onExit();
	}

private:
	static void setTowersBehind(bool behind)
	{
		auto layer = getGameLayer();
		if (!layer)
			return;
		for (auto tower : layer->_TowerArray)
		{
			if (tower && tower->getParent() == layer)
				layer->reorderChild(tower, behind ? kMapOrder + 1 : (int)-tower->getPositionY());
		}
	}

	static inline int s_active = 0;
	bool _counted = false;

	// drawn-rect centre of a frame relative to the sprite's anchor point (0.5, 0), unscaled
	static Vec2 drawnCentre(SpriteFrame *f)
	{
		const CCSize box = f->getOriginalSize();
		const Vec2 off = f->getOffset();
		return Vec2(off.x, box.height / 2 + off.y);
	}

	// reference = the last frame of the nAttack animation: the panorama that stays on screen
	// (earlier frames such as the opening curtain are transitions and may be much wider)
	void pickReference()
	{
		Ref *obj;
		CCARRAY_FOREACH(nattackArray, obj)
		{
			auto dic = (CCDictionary *)obj;
			auto name = dic->valueForKey("f");
			if (!name || name->length() == 0)
				continue;
			if (auto frame = getSpriteFrame(name->getCString()))
			{
				_refSize = frame->getRect().size;
				_refCentre = drawnCentre(frame);
			}
		}

		float l = 0, r = 0, t = 0, b = 0;
		const string &inset = getBackdropInset();
		if (!inset.empty() && sscanf(inset.c_str(), "%f,%f,%f,%f", &l, &r, &t, &b) == 4 &&
			l + r < _refSize.width && t + b < _refSize.height)
		{
			// opaque core: smaller box, centre moved by half the difference of the insets (y up)
			_refSize = CCSize(_refSize.width - l - r, _refSize.height - t - b);
			_refCentre = _refCentre + Vec2((l - r) * 0.5f, (b - t) * 0.5f);
		}
	}

	void follow(float)
	{
		if (_refSize.width <= 0 || _refSize.height <= 0)
			return;
		auto layer = getGameLayer();
		const Vec2 bl = layer->convertToNodeSpace(Vec2(0, 0));
		const Vec2 tr = layer->convertToNodeSpace(Vec2(winSize.width, winSize.height));
		const float viewW = tr.x - bl.x;
		const float viewH = tr.y - bl.y;
		const float s = MAX(viewW / _refSize.width, viewH / _refSize.height) * 1.04f;
		setScale(s);
		const Vec2 centre = (bl + tr) * 0.5f;
		const float cx = _isFlipped ? -_refCentre.x : _refCentre.x;
		setPosition(Vec2(centre.x - cx * s, centre.y - _refCentre.y * s));
	}

	CCSize _refSize;
	Vec2 _refCentre;
};

/** Full-screen foreground camera-locked overlay (drawn above units/ground without moving towers). */
class ScreenOverlay : public ScreenBackdrop
{
public:
	CREATE_FUNC(ScreenOverlay);

protected:
	bool isForeground() const override { return true; }
};
