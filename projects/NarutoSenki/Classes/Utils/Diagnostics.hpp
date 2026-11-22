#pragma once
#include "cocos2d.h"
#include <string>

// Structured runtime diagnostic logging for asset and engine errors.
namespace Diagnostics
{
	inline void logMissingFrame(const char *unitName, const char *frameName)
	{
		CCLOGERROR("[NARSEN_ERR] Missing frame '%s' requested by unit '%s'",
				   frameName ? frameName : "null",
				   unitName ? unitName : "unknown");
	}

	inline void logMissingAudio(const char *unitName, const char *audioPath)
	{
		CCLOGWARN("[NARSEN_WARN] Missing audio '%s' for unit '%s'",
				  audioPath ? audioPath : "null",
				  unitName ? unitName : "unknown");
	}

	inline void logMissingTexture(const char *context, const char *texturePath)
	{
		CCLOGWARN("[NARSEN_WARN] [%s] Failed to load texture '%s'",
				  context ? context : "Texture",
				  texturePath ? texturePath : "null");
	}

	inline void logXmlError(const char *filePath, int line, const char *description)
	{
		CCLOGERROR("[NARSEN_ERR] XML error in '%s' (line %d): %s",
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
}
