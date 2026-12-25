/*
 * SupportDefs.h
 *
 *  Created on: 24/ott/2011
 *      Author: stefano
 */

#pragma once

#include <string>
#include <vector>

namespace jgame {

typedef int status_t;
typedef long long int64;
typedef unsigned long long uint64;
typedef int int32;
typedef unsigned int uint32;
typedef signed int sint32;
typedef short int16;
typedef unsigned short uint16;
typedef signed short sint16;
typedef char int8;
typedef unsigned char uint8;
typedef signed char sint8;

typedef std::vector<std::string> StringList;
typedef std::vector<std::string>::iterator StringListIterator;

// The file formats are read straight into these types
static_assert(sizeof(int8) == 1 && sizeof(uint8) == 1 && sizeof(sint8) == 1
	&& sizeof(int16) == 2 && sizeof(uint16) == 2 && sizeof(sint16) == 2
	&& sizeof(int32) == 4 && sizeof(uint32) == 4 && sizeof(sint32) == 4
	&& sizeof(int64) == 8 && sizeof(uint64) == 8,
	"the integer types don't have the size their name says");

[[deprecated("not needed: the sizes are checked by the compiler")]]
inline void check_types_size() {}

} // namespace jgame
