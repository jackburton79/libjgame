/*
 * ZLibDecompressor.h
 *
 *  Created on: 19/nov/2014
 *      Author: Stefano Ceccherini
 */

#pragma once

#include <jgame/SupportDefs.h>

namespace jgame {


class ZLibDecompressor {
public:
	ZLibDecompressor();
	~ZLibDecompressor();

	// Decompresses the whole input at once. `outputSize` is how big the output
	// buffer is, and gets how much of it was used. 0 if all went well, or -1.
	static status_t DecompressBuffer(const void* inputBuffer,
								const size_t& inputSize,
								void* outputBuffer,
								size_t& outputSize);
};

} // namespace jgame
