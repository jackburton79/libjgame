/*
 * AudioStream.h
 *
 * Derive from it to stream music with SoundEngine::PlayStream().
 */

#pragma once

#include <jgame/SupportDefs.h>

#include <cstddef>

namespace jgame {

class AudioStream {
public:
	virtual ~AudioStream() {}

	virtual uint16 Channels() const = 0;
	virtual uint32 SampleRate() const = 0;

	// Writes up to `bytes` of 16 bit samples, and returns how many bytes it wrote:
	// 0 ends the stream. It is called from the audio thread, so it must be quick and
	// must not use the data of the game.
	virtual size_t Read(uint8* buffer, size_t bytes) = 0;
};

} // namespace jgame
