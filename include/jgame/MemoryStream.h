/*
 * MemoryStream.h
 *
 * A block of memory as a Stream. Its size is fixed: what is written past the end is
 * left out.
 */
#pragma once

#include <jgame/Stream.h>
#include <jgame/SupportDefs.h>

namespace jgame {

class MemoryStream : public Stream {
public:
	// On `data`, without copying it: it must last as long as the stream, which frees
	// it with delete[] if `owns`
	MemoryStream(const uint8 *data, size_t size, bool owns = false);
	// On a new block of memory, not set to anything
	MemoryStream(size_t size);
	virtual ~MemoryStream();
	
	virtual ssize_t Read(void *dst, size_t size);
	virtual ssize_t ReadAt(off_t pos, void *dst, size_t size);
	virtual ssize_t WriteAt(off_t pos, const void *src, size_t size);
	
	virtual off_t Seek(off_t where, int whence);
	virtual off_t Position() const;
	
	virtual size_t Size() const;
	
	virtual void *Data() const;
	
	virtual MemoryStream* Clone() const;
	virtual MemoryStream* Adopt();

private:
	uint8 *fData;
	size_t fSize;
	off_t fPosition;
	bool fOwnsBuffer;

	MemoryStream(const MemoryStream& other) = delete;
	MemoryStream& operator=(const MemoryStream& other) = delete;
};

} // namespace jgame
