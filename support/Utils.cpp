#include <jgame/Utils.h>


#include <algorithm> 
#include <assert.h>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <string>
#include <strings.h>

namespace jgame {


// Source - https://stackoverflow.com/a/217605
// Posted by Evan Teran, modified by community. See post 'Timeline' for change history
// Retrieved 2026-09-16, License - CC BY-SA 4.0


// Trim from the start (in place)
inline void ltrim(std::string &s) {
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch) {
        return !std::isspace(ch);
    }));
}

// Trim from the end (in place)
inline void rtrim(std::string &s) {
    s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch) {
        return !std::isspace(ch);
    }).base(), s.end());
}

// Source - https://stackoverflow.com/a/217605
// Posted by Evan Teran, modified by community. See post 'Timeline' for change history
// Retrieved 2026-09-16, License - CC BY-SA 4.0

// Trim from both ends (in place)
char*
trim(char* string)
{
	char* newStringStart = string;
	while (isspace((unsigned char)*newStringStart))
		newStringStart++;
 
	// One past the last character: stopping at newStringStart keeps an
	// empty or all-blank string from walking off the front of the buffer
	char* endOfString = newStringStart + ::strlen(newStringStart);
	while (endOfString > newStringStart && isspace((unsigned char)*(endOfString - 1)))
		endOfString--;

	*endOfString  = '\0';

	return newStringStart;
}


// Trim from the start (copying)
std::string
ltrimmed(std::string string)
{
    ltrim(string);
    return string;
}


// Trim from the end (copying)
std::string
rtrimmed(std::string string)
{
    rtrim(string);
    return string;
}


// Trim from both ends (copying)
std::string
trimmed(const char *string)
{
	std::string copiedString(string);
    ltrim(copiedString);
	rtrim(copiedString);
    return copiedString;
}


void
path_dos_to_unix(char* path)
{
	char* c;
	while ((c = ::strchr(path, '\\')) != NULL)
		*c = '/';
}


// The entry of `directory` called `name`: that very one if there is one, or
// else the first that differs only in case. Empty if there is none.
static std::string
find_entry(const std::string& directory, const std::string& name)
{
	std::string found;
	DIR* dir = ::opendir(directory.c_str());
	if (dir == NULL)
		return found;
	dirent* entry = NULL;
	while ((entry = ::readdir(dir)) != NULL) {
		if (name == entry->d_name) {
			found = name;
			break;
		}
		if (found.empty() && ::strcasecmp(entry->d_name, name.c_str()) == 0)
			found = entry->d_name;
	}
	::closedir(dir);
	return found;
}


FILE*
fopen_case(const char* filename, const char* flags)
{
	assert(filename != NULL);

	// Walk the path one component at a time, from the root or from the
	// current directory
	const std::string path(filename);
	std::string resolved = !path.empty() && path[0] == '/' ? "/" : "";
	const bool mayCreate = ::strpbrk(flags, "wa") != NULL;
	size_t start = 0;
	while (start < path.size()) {
		size_t end = path.find('/', start);
		if (end == std::string::npos)
			end = path.size();
		std::string leaf = path.substr(start, end - start);
		const bool last = end == path.size();
		start = end + 1;
		if (leaf.empty())
			continue;
		if (leaf != "." && leaf != "..") {
			const std::string found = find_entry(resolved.empty() ? "." : resolved, leaf);
			if (!found.empty())
				leaf = found;
			else if (!last || !mayCreate) {
				errno = ENOENT;
				return NULL;
			}
		}
		if (!resolved.empty() && resolved.back() != '/')
			resolved += '/';
		resolved += leaf;
	}

	if (resolved.empty()) {
		errno = ENOENT;
		return NULL;
	}
	return ::fopen(resolved.c_str(), flags);
}


const char*
extension(const char* path)
{
	if (path == NULL)
		return NULL;

	const char* point = ::strrchr(path, '.');
	if (point == NULL)
		return NULL;

	return point + 1;
}


size_t
get_unquoted_string(char* dest, char* source, size_t size)
{
	char* end = source;
	while (end < source + size && *end != '\0')
		end++;
	// (the closing quote may be the character at `size` itself)
	if (end == source + size && *end == '"')
		end++;

	char* name = source;
	while (name < end && *name == '"')
		name++;

	// The last quote; with none after the opening ones, all that is left
	char* nameEnd = end;
	while (nameEnd > name && *(nameEnd - 1) != '"')
		nameEnd--;
	if (nameEnd > name)
		nameEnd--;
	else if (name < end)
		nameEnd = end;
	else if (name > source) {
		// nothing but quotes
		name = nameEnd = end - 1;
	}

	const size_t length = nameEnd - name;
	*nameEnd = '\0';
	::strncpy(dest, name, length < size ? length + 1 : size);

	return nameEnd - source;
}


bool
is_bit_set(uint32 value, int bitPos)
{
	return value & (1 << bitPos);
}


void
set_bit(uint32& value, int bitPos)
{
	value |= (1 << bitPos);
}


void
clear_bit(uint32& value, int bitPos)
{
	value &= ~(1 << bitPos);
}


void
assert_size(size_t size, size_t controlValue)
{
	if (size != controlValue) {
		printf("size is %zu\n", size);
		assert(size == controlValue);
	}
}

} // namespace jgame
