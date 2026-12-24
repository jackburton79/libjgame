/*
 * Stream.h
 *
 * Bytes to read and maybe to write, from a file (FileStream), from memory
 * (MemoryStream, StringStream) or decrypted from another stream
 * (EncryptedStream). A stream does what it can: the methods it doesn't have
 * throw std::runtime_error.
 *
 * Read() and Write() go on from Position() and move it, ReadAt() and WriteAt()
 * take a position and leave it alone. They return how many bytes it was, which
 * may be less than asked, 0 or -1 at the end. The ones that give a value
 * (ReadByte(), ReadWordLE(), operator>>...) throw if there is not enough.
 */
#pragma once

#include <cstdio>
#include <stdexcept>

#include <jgame/SupportDefs.h>

namespace jgame {

class Stream {
public:
	Stream();
	virtual ~Stream();
	
	virtual ssize_t Read(void *dst, size_t size);
	virtual ssize_t ReadAt(off_t pos, void *dst, size_t size) = 0;

	// A line, without its end, cut if it doesn't fit in `maxSize` bytes with the
	// final 0. Null at the end of the stream.
	char *ReadLine(char *buffer, size_t maxSize, char endLine = '\n');

	bool Eof() const { return (size_t)Position() >= Size(); };

	virtual ssize_t Write(const void *src, size_t size);
	virtual ssize_t WriteAt(off_t pos, const void *src, size_t size)
	{
		throw std::runtime_error("Stream is not writable!");
	};
	
	virtual off_t Seek(off_t where, int whence)
	{
		throw std::runtime_error("Seek() not supported for this stream!");
	};
	
	virtual off_t Position() const 
	{
		throw std::runtime_error("Position() not supported for this stream!");
	};
	
	virtual size_t Size() const
	{
		throw std::runtime_error("Size() not supported for this stream!");
	}
	
	virtual void *Data() const 
	{
		throw std::runtime_error("Data() not supported for this stream!");
	};
	
	virtual uint8 ReadByte();
	uint8 ReadByteAt(off_t offset);

	// Numbers in the given byte order, whatever the machine's. They are not
	// efficient: they read one byte at a time
	uint16 ReadWordLE();
	uint16 ReadWordBE();
	uint32 ReadDWordLE();
	uint32 ReadDWordBE();

	uint16 ReadWordLEAt(off_t offset);
	uint16 ReadWordBEAt(off_t offset);
	uint32 ReadDWordLEAt(off_t offset);
	uint32 ReadDWordBEAt(off_t offset);

	template<typename T>
	Stream& operator>>(T& data) {
		ssize_t read = Read(&data, sizeof(data));
		if (read < 0 || read != sizeof(data))
			throw std::runtime_error("Read() exception");
		return *this;
	};

	template<typename T>
	void Read(T& dest) {
		ssize_t read = Read(&dest, sizeof(dest));
		if (read < 0 || read != sizeof(dest))
			throw std::runtime_error("Read() exception");
	}
	
	template<typename T>
	void ReadAt(off_t pos, T &dst) {
		ssize_t read = ReadAt(pos, &dst, sizeof(dst));
		if (read < 0 || read != sizeof(dst))
			throw std::runtime_error("ReadAt() exception");
	};

	// A copy with data of its own
	virtual Stream* Clone() const;
	// A new stream that takes over what this one has: this one is left empty, to be
	// deleted
	virtual Stream* Adopt();
	// `size` bytes from `pos`, as a stream. It reads from this one, which must last
	// as long.
	Stream* SubStream(off_t pos, size_t size);

	void Dump();
	void DumpToFile(const char *fileName);
};

} // namespace jgame
