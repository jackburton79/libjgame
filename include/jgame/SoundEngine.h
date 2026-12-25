/*
 * SoundEngine.h
 *
 *  Created on: 07/giu/2012
 *      Author: JackBurton
 */

#pragma once

#include <jgame/AudioStream.h>
#include <jgame/SupportDefs.h>

#include <vector>

namespace jgame {

// One slot of SoundEngine's one-shot sound-effect pool - see PlaySample().
// The sound is converted when it is queued, so `data` is always interleaved
// stereo 16 bit at the mixer's rate and the audio callback only has to add it.
struct OneShotSound {
	std::vector<int16> data;
	uint32 position = 0;		// in samples (a stereo frame is two)
	uint32 id = 0;				// what PlaySample() returned
	bool active = false;
};


// The engine's music slot: one AudioStream, with a volume and a fade (see
// SoundEngine::PlayStream()). `converter` turns the stream's PCM into the
// mixer's format (really an SDL_AudioStream*; void* keeps SDL.h out of here).
struct StreamSlot {
	AudioStream* stream = nullptr;
	void* converter = nullptr;
	bool sourceEnded = false;	// the stream has nothing more to give
	float volume = 1.0f;		// the bus volume
	float gain = 1.0f;		// the fade's current level, 0-1
	float gainStep = 0.0f;		// per sample frame; 0 = no fade running
	float gainTarget = 1.0f;
	bool stopAtTarget = false;	// a fade out ends the stream
	bool finished = true;		// nothing (left) to play
	uint64 framesPlayed = 0;	// at the mixer's rate
};


class SoundBuffer {
public:
	SoundBuffer(bool stereo, bool bit16, uint16 sampleRate, uint32 bufferLen);
	~SoundBuffer();

	bool IsStereo() const;
	bool Is16Bit() const;
	uint16 SampleRate() const;
	uint8* Data();

	uint16 ConsumeSamples(uint8* destBuffer, uint16 numSamples);
	void AddSample(sint16 sample);

	uint32 AvailableData() const;

	// deleted
	SoundBuffer(const SoundBuffer&) = delete;
	SoundBuffer& operator=(const SoundBuffer&) = delete;

private:
	bool fStereo;
	bool f16Bit;
	uint16 fSampleRate;
	uint8* fData;
	uint32 fBufferLength;
	uint32 fBufferPos;
	uint32 fConsumedPos;
};


// Plays sound effects, music and a raw buffer (for movies), all together
class SoundEngine {
public:
	static const uint32 kMixSampleRate = 44100;

	static bool Initialize();
	static void Destroy();

	static SoundEngine* Get();

	bool InitBuffers(bool stereo, bool bit16, uint16 sampleRate, uint32 bufferLen);
	void DestroyBuffers();
	// Call Lock() before adding samples to it, and Unlock() after
	SoundBuffer* Buffer();

	bool Lock();
	void Unlock();

	void StartStopAudio();
	bool IsPlaying();

	// Plays a sound effect, 8 or 16 bit PCM. `volume` is from 0 to 1. Up to 8 sounds
	// can play together: after that, the oldest is stopped. Returns an id for
	// StopSample(), or 0 if it fails.
	uint32 PlaySample(const uint8* data, uint32 dataSize, uint16 channels,
		uint16 bitsPerSample, uint32 sampleRate, float volume = 1.0f);
	// For 16 bit samples, like the ones Synth makes
	uint32 PlaySample(const std::vector<int16>& samples, uint16 channels,
		uint32 sampleRate, float volume = 1.0f);
	void StopSample(uint32 id);

	// Plays `stream` as the music, in place of the current one. The engine deletes it
	// when it is done. `volume` is from 0 to 1.
	bool PlayStream(AudioStream* stream, float volume = 1.0f, uint32 fadeInMs = 0);
	void StopStream(uint32 fadeOutMs = 0);
	void SetStreamVolume(float volume);
	bool IsStreamPlaying() const;
	// The current stream, or the last one played. The engine owns it.
	AudioStream* Stream() const;
	// How long it has been playing
	uint32 StreamPositionMs() const;
	float StreamVolume() const;

	// deleted
	SoundEngine(const SoundEngine&) = delete;
	SoundEngine& operator=(const SoundEngine&) = delete;

private:
	SoundBuffer* fBuffer;
	void* fBufferConverter;		// the raw buffer's PCM to the mixer's format
	bool fBufferActive;
	uint32 fDevice;				// the SDL_AudioDeviceID, 0 until opened

	static const uint8 kMaxOneShots = 8;
	OneShotSound fOneShots[kMaxOneShots];
	uint32 fLastSampleId = 0;
	StreamSlot fMusic;
	std::vector<int32> fMixScratch;		// preallocated: the callback must not allocate
	std::vector<float> fGainScratch;

	bool _EnsureDevice();
	void _LockDevice() const;
	void _UnlockDevice() const;

	void _Mix(int16* out, uint32 frames);
	void _MixStream(int32* mix, uint32 frames);
	void _MixBuffer(int32* mix, uint32 frames);

	SoundEngine();
	~SoundEngine();

	static void MixCallback(void* userData, uint8* stream, int len);
};

} // namespace jgame
