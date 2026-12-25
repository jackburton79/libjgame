/*
 * EncryptedStream.h
 *
 *  Created on: 23/ago/2013
 *      Author: stefano
 *
 * Decrypts another stream (XOR with a key). Read only.
 */

#pragma once

#include <jgame/Stream.h>

namespace jgame {

class EncryptedStream : public Stream {
public:
	// Adopts `stream` (see Stream::Adopt()). Doesn't copy `key`. Throws
	// std::runtime_error if it fails.
	EncryptedStream(Stream* stream, const uint8* key, size_t keyLength);
	virtual ~EncryptedStream();

	virtual ssize_t ReadAt(off_t pos, void *dst, size_t size);

	virtual off_t Seek(off_t where, int whence);
	virtual off_t Position() const;

	virtual size_t Size() const;

private:
	static const size_t kHeaderSize = 2;

	Stream* fEncryptedStream;
	const uint8* fKey;
	size_t fKeySize;
};

} // namespace jgame
