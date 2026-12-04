// Bugs that were in the streams, the utilities, Synth and Reference: each check
// failed (or crashed) before its fix.
#include <jgame/EncryptedStream.h>
#include <jgame/FileStream.h>
#include <jgame/MemoryStream.h>
#include <jgame/Reference.h>
#include <jgame/Referenceable.h>
#include <jgame/StringStream.h>
#include <jgame/Synth.h>
#include <jgame/Utils.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include <unistd.h>

using namespace jgame;

static int sFailures = 0;

#define CHECK(cond, msg) \
	do { \
		if (!(cond)) { \
			std::printf("FAIL: %s\n", msg); \
			sFailures++; \
		} \
	} while (0)


static std::string
Unquoted(const char* text)
{
	// (buffers of just the size needed, for the sanitizers to watch)
	const size_t length = std::strlen(text);
	char* source = new char[length + 1];
	char* dest = new char[length + 1]();
	std::memcpy(source, text, length + 1);
	get_unquoted_string(dest, source, length);
	std::string result(dest);
	delete[] source;
	delete[] dest;
	return result;
}


static void
TestUnquoted()
{
	CHECK(Unquoted("\"abc\"") == "abc", "quoted string");
	CHECK(Unquoted("abc") == "abc", "no quotes");
	CHECK(Unquoted("abc\"") == "abc", "closing quote only");
	CHECK(Unquoted("\"abc") == "abc", "opening quote only");
	CHECK(Unquoted("\"\"") == "", "empty quotes");
	CHECK(Unquoted("") == "", "empty string");
}


static void
TestFiles()
{
	char directory[] = "/tmp/jgameXXXXXX";
	CHECK(::mkdtemp(directory) != NULL, "mkdtemp");
	CHECK(::chdir(directory) == 0, "chdir");
	CHECK(FileStream::WriteAtomic("File.TXT", "hello", 5), "write");

	const char* names[] = { "File.TXT", "file.txt", "./FILE.txt" };
	for (const char* name : names) {
		FILE* file = fopen_case(name, "rb");
		CHECK(file != NULL, name);
		if (file != NULL)
			std::fclose(file);
	}
	const std::string absolute = std::string(directory) + "/file.TXT";
	FILE* file = fopen_case(absolute.c_str(), "rb");
	CHECK(file != NULL, "absolute path");
	if (file != NULL)
		std::fclose(file);
	errno = 0;
	CHECK(fopen_case("no/such.file", "rb") == NULL && errno == ENOENT, "missing file");

	{
		FileStream stream("file.txt", FileStream::READ_WRITE | FileStream::IGNORE_CASE);
		CHECK(stream.Size() == 5, "READ_WRITE keeps the contents");
	}
	{
		FileStream stream("new.bin", FileStream::READ_WRITE);
		CHECK(stream.Size() == 0, "READ_WRITE creates a missing file");
	}
	std::remove("File.TXT");
	std::remove("new.bin");
	CHECK(::chdir("/") == 0, "chdir");
	::rmdir(directory);
}


static void
TestStreams()
{
	StringStream string(std::string("hi"));
	CHECK(string.Position() == 0, "a StringStream starts at the beginning");
	CHECK(static_cast<const char*>(string.Data())[2] == '\0', "terminated");

	const uint8 key[1] = { 0 };
	const uint8 data[8] = { '.', '.', 'A', 'B', 'C', 'D', 'E', 'F' };
	MemoryStream source(8);
	std::memcpy(source.Data(), data, sizeof(data));
	EncryptedStream encrypted(&source, key, 1);
	CHECK(encrypted.Size() == 6, "size without the header");
	CHECK(encrypted.Seek(0, SEEK_SET) == 0, "seek to the start");
	CHECK(encrypted.ReadByte() == 'A', "first byte after the header");
	CHECK(encrypted.Seek(-1, SEEK_END) == 5, "seek from the end");
	char tail[4] = {};
	CHECK(encrypted.ReadAt((off_t)4, tail, 4) == 2, "short read at the end");
	CHECK(encrypted.Seek(-100, SEEK_CUR) == 0, "never into the header");

	MemoryStream tiny(1);
	bool thrown = false;
	try {
		EncryptedStream broken(&tiny, key, 1);
	} catch (std::exception&) {
		thrown = true;
	}
	CHECK(thrown, "a stream shorter than the header is refused");

	const uint8 numbers[4] = { 0x01, 0x02, 0x03, 0x84 };
	MemoryStream little(numbers, 4);
	CHECK(little.ReadDWordLE() == 0x84030201u, "ReadDWordLE");
	CHECK(little.ReadWordLEAt(2) == 0x8403, "ReadWordLEAt");
}


static void
TestSynth()
{
	Synth::Samples samples;
	std::string error;
	CHECK(!Synth::Render("square 100 100 nan 1", samples, error), "nan length");
	CHECK(!Synth::Render("square 100 100 0.1 nan", samples, error), "nan volume");
	CHECK(!Synth::Render("square nan 100 0.1 1", samples, error), "nan frequency");
}


class Counted : public Referenceable {
public:
	int value = 7;
	virtual ~Counted() {}
};


static void
TestReference()
{
	Counted counted;
	Reference<Counted> reference(&counted);
	CHECK((*reference).value == 7, "operator*");
}


int
main()
{
	TestUnquoted();
	TestFiles();
	TestStreams();
	TestSynth();
	TestReference();
	if (sFailures == 0)
		std::printf("SupportRegressionTest: all good\n");
	return sFailures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
