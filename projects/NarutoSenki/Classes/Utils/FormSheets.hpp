#pragma once
#include "Utils/Cocos2dxHelper.hpp"
#include <functional>
#include <set>

// Sheets of a ninja (main, _Skill, _Skill2 and every shard) and on-demand loading of transform
// forms. Big transform forms (ObitoZetsu, NarutoBaryon, FinalNaruto/NarutoRikudou,
// SasukeRinnegan: 40-120 MB of RGBA8888 each) used to be preloaded with their base hero, so a
// match held both forms in VRAM even if the transform never happened. They are now "deferred":
// - the base hero's transform action prefetches the form's textures on the loader thread
//   (prefetchFormSheets, queued when the action starts, well before setTransform), and
// - Hero::setID makes them resident synchronously if the prefetch has not finished
//   (ensureFormSheets), so frames are always there when the form is set.
namespace formsheets
{
	// Calls fn(plistPath) for every sheet of `hero`, in loader order.
	inline void forEachCharSheet(const string &hero, const std::function<void(const string &)> &fn)
	{
		auto fu = FileUtils::sharedFileUtils();
		auto shards = [&](const string &suffix) {
			for (int i = 2; i <= 60; ++i)
			{
				auto path = format("Unit/Ninja/{}/{}{}_{}.plist", hero, hero, suffix, i);
				if (!fu->isFileExist(path))
					break;
				fn(path);
			}
		};
		for (const auto &path : {format("Unit/Ninja/{}/{}.plist", hero, hero),
								 format("Unit/Ninja/{}/{}_Skill.plist", hero, hero)})
		{
			if (fu->isFileExist(path))
				fn(path);
		}
		shards("");
		shards("_Skill");
		for (const auto &suffix : {"_Skill2.plist", "_Skill_2.plist"})
		{
			auto path = format("Unit/Ninja/{}/{}{}", hero, hero, suffix);
			if (fu->isFileExist(path))
				fn(path);
		}
		shards("_Skill2");
		shards("_Skill_2");
	}

	inline std::set<string> &deferred()
	{
		static std::set<string> s;
		return s;
	}

	inline std::set<string> &resident()
	{
		static std::set<string> s;
		return s;
	}

	inline std::set<string> &prefetched()
	{
		static std::set<string> s;
		return s;
	}

	// New match: forget the previous match's forms (their sheets were unloaded with the match).
	inline void reset()
	{
		deferred().clear();
		resident().clear();
		prefetched().clear();
	}

	// Register a transform form to load on demand instead of with its base hero.
	inline void defer(const string &form)
	{
		deferred().insert(form);
	}

	// Queue the form's textures on the async loader (no-op if not deferred or already loaded).
	inline void prefetch(const string &form)
	{
		if (!deferred().count(form) || resident().count(form) || prefetched().count(form))
			return;
		prefetched().insert(form);
		auto fu = FileUtils::sharedFileUtils();
		forEachCharSheet(form, [&](const string &plist) {
			auto png = plist.substr(0, plist.size() - 6) + ".png";
			if (fu->isFileExist(png))
				TextureCache::sharedTextureCache()->addImageAsync(png.c_str(), nullptr, nullptr);
		});
	}

	// Make the form's sprite frames resident now (uses prefetched textures when they are ready).
	inline void ensure(const string &form)
	{
		if (!deferred().count(form) || resident().count(form))
			return;
		resident().insert(form);
		forEachCharSheet(form, [](const string &plist) { addSprites(plist); });
		CCLOG("[NARSEN_INFO] form sheets loaded on demand: %s", form.c_str());
	}

	inline void unmark(const string &form)
	{
		resident().erase(form);
		prefetched().erase(form);
	}
} // namespace formsheets
