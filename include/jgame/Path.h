/*
 * Copyright 2002-2009, Haiku, Inc. All Rights Reserved.
 * Distributed under the terms of the MIT License.
 *
 * The absolute path of a file or a folder (it is Haiku's BPath). A relative one
 * starts from the current directory, and is resolved: ".", ".." and the symbolic
 * links go away, and it must exist. An absolute one is resolved, and must
 * exist, only if it has ".", "..", "//" or a "/" at the end, or if `normalize` is
 * true.
 *
 * The methods that give a status_t return 0 or an error. Each is described in
 * Path.cpp.
 */
#pragma once

#include <jgame/SupportDefs.h>

namespace jgame {

namespace Storage {

class Path {
public:
							Path();
							Path(const Path& path);
							Path(const char* dir, const char* leaf = NULL,
								bool normalize = false);

	virtual					~Path();

	// 0 if there is a path. If there isn't, String() and Leaf() are null.
			status_t		InitCheck() const;

			status_t		SetTo(const char* path, const char* leaf = NULL,
								bool normalize = false);
			void			Unset();

			status_t		Append(const char* path, bool normalize = false);

			const char*		String() const;
			const char*		Leaf() const;
			status_t		GetParent(Path* path) const;

			bool			operator==(const Path& item) const;
			bool			operator==(const char* path) const;
			bool			operator!=(const Path& item) const;
			bool			operator!=(const char* path) const;
			Path&			operator=(const Path& item);
			Path&			operator=(const char* path);

private:
			status_t		_SetPath(const char* path);
	static	bool			_MustNormalize(const char* path, status_t* _error);

			char*			fName;
			status_t		fCStatus;
};

} // namespace Storage

} // namespace jgame
