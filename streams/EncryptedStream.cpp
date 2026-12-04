/*
 * EncryptedStream.cpp
 *
 *  Created on: 23/ago/2013
 *      Author: stefano
 */

#include <jgame/EncryptedStream.h>

#include <iostream>

namespace jgame {

EncryptedStream::EncryptedStream(Stream* stream, const uint8* key, size_t keyLength)
	:
	fKey(key),
	fKeySize(keyLength)
{
	if (key == nullptr || keyLength == 0)
		throw std::runtime_error("EncryptedStream: empty key");
	if (stream->Size() < kHeaderSize)
		throw std::runtime_error("EncryptedStream: stream too short");
	fEncryptedStream = stream->Adopt();
	fEncryptedStream->Seek(kHeaderSize, SEEK_SET);
}


EncryptedStream::~EncryptedStream()
{
	delete fEncryptedStream;
}


/* virtual */
ssize_t
EncryptedStream::ReadAt(off_t pos, void *dst, size_t size)
{
	if (pos < 0)
		return -1;
	uint8* pointer = static_cast<uint8*>(dst);
	ssize_t totalSizeRead = 0;
	for (size_t i = 0; i < size; i++) {
		uint8 byteRead;
		ssize_t read = fEncryptedStream->ReadAt(pos + kHeaderSize, &byteRead,
			sizeof(byteRead));
		if (read < 0)
			return totalSizeRead > 0 ? totalSizeRead : read;

		totalSizeRead += read;
		if (size_t(read) < sizeof(byteRead))
			break;
		byteRead ^= fKey[pos % fKeySize];
		*pointer++ = byteRead;
		pos++;
	}

	return totalSizeRead;
}


off_t
EncryptedStream::Seek(off_t where, int whence)
{
	if (whence == SEEK_SET)
		where += kHeaderSize;
	off_t position = fEncryptedStream->Seek(where, whence);
	// Never into the header
	if (position < (off_t)kHeaderSize)
		position = fEncryptedStream->Seek(kHeaderSize, SEEK_SET);
	return position - kHeaderSize;
}


off_t
EncryptedStream::Position() const
{
	return fEncryptedStream->Position() - kHeaderSize;
}


size_t
EncryptedStream::Size() const
{
	return fEncryptedStream->Size() - kHeaderSize;
}

} // namespace jgame
