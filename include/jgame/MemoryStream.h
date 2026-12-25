/*
 * MemoryStream.h
 *
 * A stream on a block of memory of a fixed size.
 */
#pragma once

#include <jgame/Stream.h>
#include <jgame/SupportDefs.h>

namespace jgame {

class MemoryStream : public Stream {
public:
	// Doesn't copy `data`. If `owns` is true it frees it with delete[].
	MemoryStream(const uint8 *data, size_t size, bool owns = false);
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
