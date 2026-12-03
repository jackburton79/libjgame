/*
 * EncryptedStream.h
 *
 *  Created on: 23/ago/2013
 *      Author: stefano
 */

#pragma once

#include <jgame/Stream.h>

namespace jgame {

class EncryptedStream : public Stream {
public:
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
