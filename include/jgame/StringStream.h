/*
 * StringStream.h
 *
 *  Created on: 19/mag/2012
 *      Author: Stefano Ceccherini
 *
 * A string as a Stream, its final 0 included.
 */

#pragma once

#include <jgame/MemoryStream.h>

#include <string>

namespace jgame {

class StringStream: public MemoryStream {
public:
	// The first doesn't copy the string, which must last as long as the stream. The
	// second does.
	StringStream(const char* string);
	StringStream(const std::string& string);
	virtual ~StringStream();
};

} // namespace jgame
