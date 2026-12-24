#pragma once

#include <cstdio>
#include <string>

#include <jgame/SupportDefs.h>

namespace jgame {

// Without the spaces around it: cuts the end of `string` and returns where the
// rest starts
char* trim(char* string);

// The same in a new string
std::string trimmed(const char* string);

// Replaces each "\" with "/"
void path_dos_to_unix(char* path);

// Like fopen(), but finds the file, and the folders on its way, whatever their case.
// One with the right case comes first.
FILE* fopen_case(const char* name, const char* flags);

// What comes after the last dot of `name`, null if there is no dot
const char* extension(const char* name);

// Copies to `dest` what is between the quotes in `source`, or all of it if there
// are none. At most `maxSize` bytes: if it is cut, there is no 0 at the end. It also
// ends `source` where the closing quote was, and returns that position.
size_t get_unquoted_string(char* dest, char* source, size_t maxSize);

// bit manipulation
bool is_bit_set(uint32 value, int bitPos);
void set_bit(uint32& value, int bitPos);
void clear_bit(uint32& value, int bitPos);

// Stops the program if the two are different (only if assert() is on)
void assert_size(size_t size, size_t controlValue);

} // namespace jgame
