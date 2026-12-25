/*
 * Synth.h
 *
 * Makes sound effects from a line of text, for SoundEngine::PlaySample():
 *
 *   square 988 988 0.05 0.12 0.5 ; square 1318 1318 0.12 0.12
 *
 * Each note is
 *   <wave> <from Hz> <to Hz> <seconds> <volume> [decay]
 * The waves are square, saw, triangle and noise. The volume is from 0 to 1. A higher
 * decay fades out faster (the default is 1.5).
 *
 * Notes joined by ';' play one after the other, notes joined by '+' together.
 */

#pragma once

#include <jgame/SupportDefs.h>

#include <string>
#include <vector>

namespace jgame {

namespace Synth {

const uint32 kDefaultSampleRate = 22050;
const float kDefaultDecay = 1.5f;

enum Wave {
	WAVE_SQUARE,
	WAVE_SAW,
	WAVE_TRIANGLE,
	WAVE_NOISE
};

typedef std::vector<int16> Samples;

// A single note
Samples Tone(Wave wave, float fromHz, float toHz, float seconds, float volume,
	float decay = kDefaultDecay, uint32 sampleRate = kDefaultSampleRate);

// Two sounds played together
Samples Mix(const Samples& a, const Samples& b);

// Makes the samples of a recipe. If the recipe is wrong it returns false, and `error`
// says why.
bool Render(const std::string& recipe, Samples& out, std::string& error,
	uint32 sampleRate = kDefaultSampleRate);

} // namespace Synth

} // namespace jgame
