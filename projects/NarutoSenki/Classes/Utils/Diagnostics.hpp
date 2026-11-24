#pragma once
#include "cocos2d.h"
#include <string>

// Structured runtime diagnostic logging for asset and engine errors.
// Uses cocos2d::CCLog directly (not CCLOG/CCLOGERROR) so the lines survive
// release builds (COCOS2D_DEBUG=0). Filter with: adb logcat | grep NARSEN_
namespace Diagnostics
{
	inline void logMissingFrame(const char *unitName, const char *frameName)
	{
		cocos2d::CCLog("[NARSEN_ERR] Missing frame '%s' requested by unit '%s'",
				   frameName ? frameName : "null",
				   unitName ? unitName : "unknown");
	}

	inline void logMissingAudio(const char *unitName, const char *audioPath)
	{
		cocos2d::CCLog("[NARSEN_WARN] Missing audio '%s' for unit '%s'",
				  audioPath ? audioPath : "null",
				  unitName ? unitName : "unknown");
	}

	inline void logMissingTexture(const char *context, const char *texturePath)
	{
		cocos2d::CCLog("[NARSEN_WARN] [%s] Failed to load texture '%s'",
				  context ? context : "Texture",
				  texturePath ? texturePath : "null");
	}

	inline void logXmlError(const char *filePath, int line, const char *description)
	{
		cocos2d::CCLog("[NARSEN_ERR] XML error in '%s' (line %d): %s",
				   filePath ? filePath : "unknown",
				   line,
				   description ? description : "parse failure");
	}

	inline void logTransform(const char *fromHero, const char *toHero)
	{
		CCLOG("[NARSEN_INFO] Unit transformed: '%s' -> '%s'",
			  fromHero ? fromHero : "unknown",
			  toHero ? toHero : "unknown");
	}

	inline void logUnitError(const char *unitName, const char *description)
	{
		cocos2d::CCLog("[NARSEN_ERR] Unit '%s': %s",
					   unitName ? unitName : "unknown",
					   description ? description : "invalid data");
	}
}
