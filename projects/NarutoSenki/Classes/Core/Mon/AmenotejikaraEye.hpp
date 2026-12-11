#pragma once
#include "MonCommon.hpp"

/**
 * AmenotejikaraEye — Rinnegan eye shown by SasukeRinnegan skill01 (Amenotejikara). While the eye
 * lives, on the screen of the caster's owner only, the whole game world (map, units, effects) is
 * colour-inverted and the swap target is drawn as a high-contrast black/white silhouette.
 * The HUD is a sibling layer and stays untouched. Starts when the eye appears and ends
 * kInversionSeconds later, a little before the eye's own animation (~0.9 s) finishes (user E2E,
 * Dec 2026: shorter effect), or earlier in onExit (detonation, death, leaving the match).
 *
 * Inversion = a white CCLayerColor over the camera view blended with (1 - dst, 0), added to the
 * GameLayer at kInvertOrder. The target is reordered just above it so it is drawn after the
 * inversion with its own shader and is not inverted.
 */
class AmenotejikaraEye : public CustomSpawnMonster
{
public:
	CREATE_FUNC(AmenotejikaraEye);

	static constexpr int kInvertOrder = 150; // above damage effects / ScreenOverlay (100); damage numbers (200) and skill effects (300) stay above
	static constexpr float kInversionSeconds = 0.65f;

	void onSpawn(CharacterBase *caster) override
	{
		// same path as the plain Effect behaviour: tracked by the caster, plays nAttack, drawn by y
		caster->addMonEntry(this);
		attack(NAttack);
		getGameLayer()->addChild(this, -getPositionY());
		// Safety net for every eye: setDetonation ends it normally; if the animation is interrupted the
		// Monster::dealloc() path (stops actions, onExit removes the overlay) still runs, so the screen cannot stay inverted.
		runAction(newSequence(DelayTime::create(3.0f), CallFunc::create([this]() { dealloc(); })));

		if (!caster->isOwnedByLocalPlayer())
			return;

		_overlay = LayerColor::create(ccc4(255, 255, 255, 255));
		_overlay->setBlendFunc({GL_ONE_MINUS_DST_COLOR, GL_ZERO});
		follow(0);
		getGameLayer()->addChild(_overlay, kInvertOrder);
		// the eye itself stays above the inversion so it keeps its own colours
		getGameLayer()->reorderChild(this, kInvertOrder + 2);

		CharacterBase *target = caster->_mainTarget;
		if (target && target != caster && target->getState() != State::DEAD && !target->isTower() && !target->isKugutsu())
			applySilhouette(target);

		schedule(schedule_selector(AmenotejikaraEye::follow), 0.0f);
		scheduleOnce(schedule_selector(AmenotejikaraEye::endInversion), kInversionSeconds);
	}

	void onExit() override
	{
		endInversion(0);
		CustomSpawnMonster::onExit();
	}

private:
	LayerColor *_overlay = nullptr;
	CharacterBase *_target = nullptr;
	CCGLProgram *_savedProgram = nullptr;

	// Undo the inversion (timer or onExit); safe to call twice.
	void endInversion(float)
	{
		unschedule(schedule_selector(AmenotejikaraEye::follow));
		unschedule(schedule_selector(AmenotejikaraEye::endInversion));
		if (_overlay)
		{
			// onExit can run while the GameLayer iterates its children (match teardown), so the
			// overlay is never removed synchronously: hide it, and remove it on the next frame
			// only while the layer still runs (a stopped layer drops it during its own teardown).
			_overlay->setVisible(false);
			if (_overlay->getParent() && _overlay->getParent()->isRunning())
				_overlay->runAction(newSequence(DelayTime::create(0), CCRemoveSelf::create()));
			_overlay = nullptr;
		}
		if (_target)
		{
			_target->setShaderProgram(_savedProgram);
			// engine convention: units sit at -y on the ground line
			if (_target->getParent())
				_target->getParent()->reorderChild(_target, -(int)_target->getPositionY());
			CC_SAFE_RELEASE_NULL(_savedProgram);
			_target->release();
			_target = nullptr;
		}
		// back to the ground-line order for the rest of the eye animation (lazy reorder, no array mutation)
		if (getParent())
			getParent()->reorderChild(this, -(int)getPositionY());
	}

	void applySilhouette(CharacterBase *target)
	{
		auto program = new CCGLProgram();
		program->initWithVertexShaderByteArray(ccPositionTextureColor_vert, kSilhouetteFrag);
		program->addAttribute(kCCAttributeNamePosition, kCCVertexAttrib_Position);
		program->addAttribute(kCCAttributeNameColor, kCCVertexAttrib_Color);
		program->addAttribute(kCCAttributeNameTexCoord, kCCVertexAttrib_TexCoords);
		if (!program->link())
		{
			program->release();
			return;
		}
		program->updateUniforms();

		_target = target;
		_target->retain();
		_savedProgram = _target->getShaderProgram();
		CC_SAFE_RETAIN(_savedProgram);
		_target->setShaderProgram(program); // the node retains it
		program->release();

		if (_target->getParent())
			_target->getParent()->reorderChild(_target, kInvertOrder + 1);
	}

	// cover the camera view exactly (same corner mapping as ScreenBackdrop::follow)
	void follow(float)
	{
		if (!_overlay)
			return;
		auto layer = getGameLayer();
		// movement/knockback code resets the target's z to -y every frame; keep it above the overlay
		if (_target && _target->getParent() && _target->getZOrder() != kInvertOrder + 1)
			_target->getParent()->reorderChild(_target, kInvertOrder + 1);
		const Vec2 bl = layer->convertToNodeSpace(Vec2(0, 0));
		const Vec2 tr = layer->convertToNodeSpace(Vec2(winSize.width, winSize.height));
		_overlay->setContentSize(CCSize(tr.x - bl.x, tr.y - bl.y));
		_overlay->setPosition(bl);
	}

	static constexpr const char *kSilhouetteFrag =
		"#ifdef GL_ES\n"
		"precision lowp float;\n"
		"#endif\n"
		"varying vec4 v_fragmentColor;\n"
		"varying vec2 v_texCoord;\n"
		"uniform sampler2D CC_Texture0;\n"
		"void main()\n"
		"{\n"
		"	vec4 c = texture2D(CC_Texture0, v_texCoord);\n"
		"	float g = dot(c.rgb, vec3(0.299, 0.587, 0.114));\n"
		"	float v = clamp((g - 0.5) * 4.0 + 0.5, 0.0, 1.0);\n"
		"	gl_FragColor = vec4(vec3(v) * c.a, c.a) * v_fragmentColor.a;\n"
		"}\n";
};
