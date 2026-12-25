/*
 * FileStream.h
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
		// Empties the file
		WRITE_ONLY	=	1 << 1,
		// Keeps the contents of the file
		READ_WRITE	=	READ_ONLY | WRITE_ONLY,

		// Not needed: the modes above create the file
		CREATE		=	1 << 3,
		// Finds the file whatever the case of its name
		IGNORE_CASE =	1 << 5
	};


	// Throws std::runtime_error if it fails
	FileStream(const char *filename,
				int mode = READ_ONLY);
	FileStream();

	virtual ~FileStream();

	// Opens another file. Returns 0 or errno.
	int SetTo(const char *filename,
				int mode = READ_ONLY);
	bool IsValid() const;

	virtual off_t Seek(off_t where, int whence);
	virtual off_t Position() const;
	virtual FileStream* Adopt();

	size_t Size() const;
	// True after reading past the end. Eof() is true as soon as the end is reached.
	bool EoF();

	virtual ssize_t ReadAt(off_t pos, void *dst, size_t count);
	virtual ssize_t Read(void *dst, size_t count);

	virtual ssize_t Write(const void *src, size_t count);

	// Writes a whole file. If it fails, the old file is not touched.
	static bool WriteAtomic(const char *filename, const void *data, size_t size);

private:
	FILE *fFileHandle;
};

} // namespace jgame
