/*
 * FileStream.h
 *
 * A file as a Stream. It can't do WriteAt(), Clone() nor Data().
 */
#pragma once

#include <cstdio>
#include <cstdlib>

#include <jgame/Stream.h>

namespace jgame {

class FileStream : public Stream {
public:
	enum openmode {
		READ_ONLY	=	1 << 0,
		// Empties the file, or creates it
		WRITE_ONLY	=	1 << 1,
		// Keeps what the file has, or creates it
		READ_WRITE	=	READ_ONLY | WRITE_ONLY,

		// Does nothing: the two above create the file anyway
		CREATE		=	1 << 3,
		// Finds the file, and the folders on its way, whatever their case
		IGNORE_CASE =	1 << 5
	};


	// Throws std::runtime_error if the file can't be opened
	FileStream(const char *filename,
				int mode = READ_ONLY);
	// With no file, until SetTo()
	FileStream();

	virtual ~FileStream();

	// Closes the file there was and opens another. 0, or the errno.
	int SetTo(const char *filename,
				int mode = READ_ONLY);
	bool IsValid() const;

	virtual off_t Seek(off_t where, int whence);
	virtual off_t Position() const;
	// A new stream that takes over the open file; this one is left closed
	virtual FileStream* Adopt();

	size_t Size() const;
	// Whether a read has already tried to go past the end, unlike Eof(), which is
	// true as soon as there is nothing left
	bool EoF();

	virtual ssize_t ReadAt(off_t pos, void *dst, size_t count);
	virtual ssize_t Read(void *dst, size_t count);

	virtual ssize_t Write(const void *src, size_t count);

	// Writes a whole file so that it is never left half written: the data
	// goes to "<filename>.tmp", which then takes the file's place. False (and
	// the old file, if any, untouched) if it can't be written.
	static bool WriteAtomic(const char *filename, const void *data, size_t size);

private:
	FILE *fFileHandle;
};

} // namespace jgame
