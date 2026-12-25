#pragma once

#include <cstdio>
#include <string>

#include <jgame/SupportDefs.h>

namespace jgame {

// Remove the spaces at the beginning and at the end. trim() changes `string`.
char* trim(char* string);
std::string trimmed(const char* string);

// Replaces \ with /
void path_dos_to_unix(char* path);

// fopen(), but finds the file whatever the case of its name
FILE* fopen_case(const char* name, const char* flags);

// What follows the last dot, or null
const char* extension(const char* name);

// Copies the text between quotes, up to `maxSize` bytes. It changes `source`. If the
// text is cut, `dest` has no final 0.
size_t get_unquoted_string(char* dest, char* source, size_t maxSize);

bool is_bit_set(uint32 value, int bitPos);
void set_bit(uint32& value, int bitPos);
void clear_bit(uint32& value, int bitPos);

void assert_size(size_t size, size_t controlValue);

} // namespace jgame
