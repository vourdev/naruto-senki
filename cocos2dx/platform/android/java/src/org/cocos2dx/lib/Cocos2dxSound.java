/****************************************************************************
Copyright (c) 2010-2011 cocos2d-x.org

http://www.cocos2d-x.org

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
 ****************************************************************************/
package org.cocos2dx.lib;

import android.content.Context;
import android.media.AudioManager;
import android.media.SoundPool;
import android.util.Log;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.Map.Entry;
import java.util.concurrent.Semaphore;

public class Cocos2dxSound {
	// ===========================================================
	// Constants
	// ===========================================================
	// Team fights start many short hit sounds at once; with 24 streams SoundPool stole the
	// streams of hero voices and ougi clips, so they were cut off or never heard.
	public static final int MAX_SIMULTANEOUS_STREAMS_DEFAULT = 32;
	public static final int MAX_SIMULTANEOUS_STREAMS_I9100 = 16;
	// A full 8-hero match preloads hero voices + Effect + Ougis + Menu, so the old cap of 48
	// evicted hero skill voices before the battle even started.
	public static final int MAX_LOADED_SOUNDS = 256;
	// Intro voices are one-shot menu clips; they are the first to go when the cache is full.
	private static final String INTRO_PATH_MARKER = "Audio/Intro/";
	// SoundPool steals the lowest-priority stream when every stream is busy, so the shared hit
	// sounds (Audio/Effect) rank below hero voices, and ougi/menu clips rank highest.
	private static final String EFFECT_PATH_MARKER = "Audio/Effect/";
	private static final String OUGIS_PATH_MARKER = "Audio/Ougis/";
	private static final String MENU_PATH_MARKER = "Audio/Menu/";
	private static final int PRIORITY_HIT = 1;
	private static final int PRIORITY_VOICE = 2;
	private static final int PRIORITY_CUE = 3;
	// Effects play at full volume over the 0.5 background music; at 0.5 the voices and ougi
	// clips were drowned by the battle BGM.
	public static final float DEFAULT_EFFECTS_VOLUME = 1.0f;

	private static final String TAG = "Cocos2dxSound";

	// Sounds requested before SoundPool finished decoding them wait here. Cue clips
	// (Audio/Menu/, Audio/Ougis/) are never dropped, even past this cap.
	private static final int MAX_QUEUED_EFFECTS = 128;

	// ===========================================================
	// Fields
	// ===========================================================

	private final Context mContext;
	private SoundPool mSoundPool;
	private float mLeftVolume;
	private float mRightVolume;

	// sound path and stream ids map
	// a file may be played many times at the same time
	// so there is an array map to a file path
	private final HashMap<String, ArrayList<Integer>> mPathStreamIDsMap = new HashMap<String, ArrayList<Integer>>();

	private final LinkedHashMap<String, Integer> mPathSoundIDMap = new LinkedHashMap<String, Integer>(64, 0.75f, true);
	private final HashSet<Integer> mLoadedSoundIDs = new HashSet<Integer>();
	private final Object mSoundLock = new Object();

	private final ArrayList<SoundInfoForLoadedCompleted> mEffecToPlayWhenLoadedArray = new ArrayList<SoundInfoForLoadedCompleted>();
	
	private int mStreamIdSyn;
	private Semaphore mSemaphore;
	private int simultaneousStreams;

	private static final float SOUND_RATE = 1.0f;
	private static final int SOUND_QUALITY = 0;

	private final static int INVALID_SOUND_ID = -1;
	private final static int INVALID_STREAM_ID = -1;

	// ===========================================================
	// Constructors
	// ===========================================================

	public Cocos2dxSound(final Context pContext, final int simultaneousStreams) {
		this.mContext = pContext;
		this.initData(simultaneousStreams);
	}

	private void initData(final int simultaneousStreams) {
		this.mSoundPool = new SoundPool(simultaneousStreams, AudioManager.STREAM_MUSIC, Cocos2dxSound.SOUND_QUALITY);
        this.mSoundPool.setOnLoadCompleteListener(new OnLoadCompletedListener());
		
		this.mLeftVolume = Cocos2dxSound.DEFAULT_EFFECTS_VOLUME;
		this.simultaneousStreams = simultaneousStreams;
		this.mRightVolume = Cocos2dxSound.DEFAULT_EFFECTS_VOLUME;
		
		this.mSemaphore = new Semaphore(0, true);
	}

	// ===========================================================
	// Getter & Setter
	// ===========================================================

	// ===========================================================
	// Methods for/from SuperClass/Interfaces
	// ===========================================================

	// ===========================================================
	// Methods
	// ===========================================================

	public int preloadEffect(final String pPath) {
		final String normalizedPath = pPath.replace('\\', '/');
		synchronized (this.mSoundLock) {
			Integer soundID = this.mPathSoundIDMap.get(normalizedPath);

			if (soundID == null) {
				while (this.mPathSoundIDMap.size() >= Cocos2dxSound.MAX_LOADED_SOUNDS) {
					final String victim = this.pickEvictionCandidate();
					if (victim == null) {
						break;
					}
					this.unloadEffect(victim);
				}
				soundID = this.createSoundIDFromAsset(normalizedPath);
				if (soundID != Cocos2dxSound.INVALID_SOUND_ID) {
					this.mPathSoundIDMap.put(normalizedPath, soundID);
				}
			}

			return soundID;
		}
	}

	// Evict an intro voice first, then the least-recently-used battle clip that is neither a cue
	// (Audio/Ougis, Audio/Menu) nor waiting in the play queue. Only when every loaded sound is one
	// of those is the eldest evicted anyway (logged). mPathSoundIDMap is access-ordered (LRU first).
	// Caller holds mSoundLock.
	private String pickEvictionCandidate() {
		String eldest = null;
		String spare = null;
		for (final String key : this.mPathSoundIDMap.keySet()) {
			if (eldest == null) {
				eldest = key;
			}
			if (key.contains(Cocos2dxSound.INTRO_PATH_MARKER)) {
				return key;
			}
			if (spare == null && !Cocos2dxSound.isCue(key) && !this.isQueued(key)) {
				spare = key;
			}
		}
		if (spare == null && eldest != null) {
			Log.w(Cocos2dxSound.TAG, "NARSEN_WARN sound cache full, forced eviction: " + eldest);
		}
		return spare != null ? spare : eldest;
	}

	private boolean isQueued(final String pPath) {
		for (final SoundInfoForLoadedCompleted info : this.mEffecToPlayWhenLoadedArray) {
			if (pPath.equals(info.path)) {
				return true;
			}
		}
		return false;
	}

	public void unloadEffect(final String pPath) {
		final String normalizedPath = pPath.replace('\\', '/');
		synchronized (this.mSoundLock) {
			// stop effects
			final ArrayList<Integer> streamIDs = this.mPathStreamIDsMap.remove(normalizedPath);
			if (streamIDs != null) {
				for (final Integer pStreamID : streamIDs) {
					this.mSoundPool.stop(pStreamID);
				}
			}

			// unload effect
			final Integer soundID = this.mPathSoundIDMap.remove(normalizedPath);
			if (soundID != null) {
				this.mLoadedSoundIDs.remove(soundID);
				for (int i = this.mEffecToPlayWhenLoadedArray.size() - 1; i >= 0; --i) {
					if (this.mEffecToPlayWhenLoadedArray.get(i).soundID == soundID) {
						this.mEffecToPlayWhenLoadedArray.remove(i);
					}
				}
				this.mSoundPool.unload(soundID);
			}
		}
	}

	public int playEffect(final String pPath, final boolean pLoop) {
		final String normalizedPath = pPath.replace('\\', '/');
		int streamID = Cocos2dxSound.INVALID_STREAM_ID;

		synchronized (this.mSoundLock) {
			Integer soundID = this.mPathSoundIDMap.get(normalizedPath);
			if (soundID == null) {
				soundID = this.preloadEffect(normalizedPath);
				if (soundID == Cocos2dxSound.INVALID_SOUND_ID) {
					return Cocos2dxSound.INVALID_SOUND_ID;
				}
			}

			if (this.mLoadedSoundIDs.contains(soundID)) {
				streamID = this.doPlayEffect(normalizedPath, soundID.intValue(), pLoop);
			} else {
				// Queue non-blockingly so GLThread never stalls waiting on SoundPool decode
				this.enqueueWhenLoaded(normalizedPath, soundID.intValue(), pLoop);
			}
		}

		return streamID;
	}

	// Caller holds mSoundLock.
	private void enqueueWhenLoaded(final String pPath, final int soundID, final boolean pLoop) {
		for (final SoundInfoForLoadedCompleted info : this.mEffecToPlayWhenLoadedArray) {
			if (info.soundID == soundID) {
				// Already waiting: play once when loaded; a loop request upgrades it.
				info.isLoop = info.isLoop || pLoop;
				return;
			}
		}
		if (this.mEffecToPlayWhenLoadedArray.size() >= Cocos2dxSound.MAX_QUEUED_EFFECTS) {
			if (!Cocos2dxSound.isCue(pPath)) {
				Log.w(Cocos2dxSound.TAG, "NARSEN_WARN sound queue drop: " + pPath);
				return;
			}
			for (int i = 0; i < this.mEffecToPlayWhenLoadedArray.size(); ++i) {
				final SoundInfoForLoadedCompleted old = this.mEffecToPlayWhenLoadedArray.get(i);
				if (!Cocos2dxSound.isCue(old.path)) {
					this.mEffecToPlayWhenLoadedArray.remove(i);
					Log.w(Cocos2dxSound.TAG, "NARSEN_WARN sound queue drop: " + old.path);
					break;
				}
			}
		}
		this.mEffecToPlayWhenLoadedArray.add(new SoundInfoForLoadedCompleted(pPath, soundID, pLoop));
	}

	public void stopEffect(final int pStreamID) {
		synchronized (this.mSoundLock) {
			this.mSoundPool.stop(pStreamID);

			// remove record
			for (final String pPath : this.mPathStreamIDsMap.keySet()) {
				if (this.mPathStreamIDsMap.get(pPath).contains(pStreamID)) {
					this.mPathStreamIDsMap.get(pPath).remove((Integer) pStreamID);
					break;
				}
			}
		}
	}

	public void pauseEffect(final int pStreamID) {
		this.mSoundPool.pause(pStreamID);
	}

	public void resumeEffect(final int pStreamID) {
		this.mSoundPool.resume(pStreamID);
	}

	public void pauseAllEffects() {
		this.mSoundPool.autoPause();
	}

	public void resumeAllEffects() {
		// can not only invoke SoundPool.autoResume() here, because
		// it only resumes all effects paused by pauseAllEffects()
		synchronized (this.mSoundLock) {
			if (!this.mPathStreamIDsMap.isEmpty()) {
				final Iterator<Entry<String, ArrayList<Integer>>> iter = this.mPathStreamIDsMap.entrySet().iterator();
				while (iter.hasNext()) {
					final Entry<String, ArrayList<Integer>> entry = iter.next();
					for (final int pStreamID : entry.getValue()) {
						this.mSoundPool.resume(pStreamID);
					}
				}
			}
		}
	}

	@SuppressWarnings("unchecked")
	public void stopAllEffects() {
		synchronized (this.mSoundLock) {
			// stop effects
			if (!this.mPathStreamIDsMap.isEmpty()) {
				final Iterator<?> iter = this.mPathStreamIDsMap.entrySet().iterator();
				while (iter.hasNext()) {
					final Map.Entry<String, ArrayList<Integer>> entry = (Map.Entry<String, ArrayList<Integer>>) iter.next();
					for (final int pStreamID : entry.getValue()) {
						this.mSoundPool.stop(pStreamID);
					}
				}
			}

			// remove records
			this.mPathStreamIDsMap.clear();
			this.mEffecToPlayWhenLoadedArray.clear();
		}
	}

	public float getEffectsVolume() {
		return (this.mLeftVolume + this.mRightVolume) / 2;
	}

	public void setEffectsVolume(float pVolume) {
		// pVolume should be in [0, 1.0]
		if (pVolume < 0) {
			pVolume = 0;
		}
		if (pVolume > 1) {
			pVolume = 1;
		}

		synchronized (this.mSoundLock) {
			this.mLeftVolume = this.mRightVolume = pVolume;

			// change the volume of playing sounds
			if (!this.mPathStreamIDsMap.isEmpty()) {
				final Iterator<Entry<String, ArrayList<Integer>>> iter = this.mPathStreamIDsMap.entrySet().iterator();
				while (iter.hasNext()) {
					final Entry<String, ArrayList<Integer>> entry = iter.next();
					for (final int pStreamID : entry.getValue()) {
						this.mSoundPool.setVolume(pStreamID, this.mLeftVolume, this.mRightVolume);
					}
				}
			}
		}
	}

	public void end() {
		synchronized (this.mSoundLock) {
			this.mSoundPool.release();
			this.mPathStreamIDsMap.clear();
			this.mPathSoundIDMap.clear();
			this.mLoadedSoundIDs.clear();
			this.mEffecToPlayWhenLoadedArray.clear();

			this.initData(this.simultaneousStreams);
		}
	}

	public int createSoundIDFromAsset(final String pPath) {
		int soundID = Cocos2dxSound.INVALID_SOUND_ID;

		try {
			if (pPath.startsWith("/")) {
				soundID = this.mSoundPool.load(pPath, 0);
			} else {
				soundID = this.mSoundPool.load(this.mContext.getAssets().openFd(pPath), 0);
			}
		} catch (final Exception e) {
			soundID = Cocos2dxSound.INVALID_SOUND_ID;
			Log.e(Cocos2dxSound.TAG, "error: " + e.getMessage(), e);
		}

		// mSoundPool.load returns 0 if something goes wrong, for example a file does not exist
		if (soundID == 0) {
			soundID = Cocos2dxSound.INVALID_SOUND_ID;
		}

		return soundID;
	}
	
	static boolean isCue(final String pPath) {
		return pPath.contains(Cocos2dxSound.OUGIS_PATH_MARKER) || pPath.contains(Cocos2dxSound.MENU_PATH_MARKER);
	}

	static int priorityFor(final String pPath) {
		if (Cocos2dxSound.isCue(pPath)) {
			return Cocos2dxSound.PRIORITY_CUE;
		}
		if (pPath.contains(Cocos2dxSound.EFFECT_PATH_MARKER)) {
			return Cocos2dxSound.PRIORITY_HIT;
		}
		return Cocos2dxSound.PRIORITY_VOICE;
	}

	private int doPlayEffect(final String pPath, final int soundId, final boolean pLoop) {
		// play sound
		int streamID = this.mSoundPool.play(soundId, this.mLeftVolume, this.mRightVolume, Cocos2dxSound.priorityFor(pPath), pLoop ? -1 : 0, Cocos2dxSound.SOUND_RATE);
		if (streamID == 0) {
			Log.w(Cocos2dxSound.TAG, "NARSEN_WARN sound play failed: " + pPath);
			return Cocos2dxSound.INVALID_STREAM_ID;
		}

		// record stream id (bounded to avoid unbounded stale stream growth)
		ArrayList<Integer> streamIDs = this.mPathStreamIDsMap.get(pPath);
		if (streamIDs == null) {
			streamIDs = new ArrayList<Integer>();
			this.mPathStreamIDsMap.put(pPath, streamIDs);
		}
		if (streamIDs.size() >= 8) {
			final Integer oldestStream = streamIDs.remove(0);
			if (pLoop && oldestStream != null) {
				this.mSoundPool.stop(oldestStream);
			}
		}
		streamIDs.add(streamID);
		
		return streamID;
	}

	// ===========================================================
	// Inner and Anonymous Classes
	// ===========================================================
	
	public class SoundInfoForLoadedCompleted {
		public int soundID;
	    public boolean isLoop;
	    public String path;
	    
	    public SoundInfoForLoadedCompleted(String path, int soundId, boolean isLoop) {
	    	this.path = path;
	    	this.soundID = soundId;
	    	this.isLoop = isLoop;
	    }
	}
	
	public class OnLoadCompletedListener implements SoundPool.OnLoadCompleteListener {

		@Override
		public void onLoadComplete(SoundPool soundPool, int sampleId, int status) {
			synchronized (mSoundLock) {
				if (status == 0) {
					if (mPathSoundIDMap.containsValue(sampleId)) {
						mLoadedSoundIDs.add(sampleId);
						final Iterator<SoundInfoForLoadedCompleted> iter = mEffecToPlayWhenLoadedArray.iterator();
						while (iter.hasNext()) {
							final SoundInfoForLoadedCompleted info = iter.next();
							if (sampleId == info.soundID) {
								mStreamIdSyn = doPlayEffect(info.path, info.soundID, info.isLoop);
								iter.remove();
							}
						}
					}
				} else {
					String failedPath = "?";
					for (final Map.Entry<String, Integer> entry : mPathSoundIDMap.entrySet()) {
						if (entry.getValue() == sampleId) {
							failedPath = entry.getKey();
							break;
						}
					}
					Log.w(Cocos2dxSound.TAG, "NARSEN_WARN sound load failed: " + failedPath + " (sample " + sampleId + ", status " + status + ")");
					final Iterator<SoundInfoForLoadedCompleted> iter = mEffecToPlayWhenLoadedArray.iterator();
					while (iter.hasNext()) {
						final SoundInfoForLoadedCompleted info = iter.next();
						if (sampleId == info.soundID) {
							iter.remove();
						}
					}
					mStreamIdSyn = Cocos2dxSound.INVALID_STREAM_ID;
				}
			}
			mSemaphore.release();
		}
	}
}
