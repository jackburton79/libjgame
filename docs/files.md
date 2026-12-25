# Files and data

- [Where to write](#where-to-write)
- [Streams](#streams): read files and memory in the same way
- [Bytes](#bytes): save files
- [ZLibDecompressor](#zlibdecompressor)

## Where to write

`Platform::UserDataDirectory()` is the folder for saved games and options. It is
the right one on each system, phones too, and it is created if it doesn't exist:

```cpp
std::string folder = Platform::UserDataDirectory("", "mygame");
std::string saveName = folder + "save1.dat";        // it already ends with a '/'
```

To save, use `FileStream::WriteAtomic()`. If something goes wrong while writing,
the old file is still there:

```cpp
if (!FileStream::WriteAtomic(saveName.c_str(), data.data(), data.size()))
	ShowError("Can't save the game");
```

## Streams

A `Stream` is a sequence of bytes. The same code can read a file or a block of
memory:

| | |
|---|---|
| `FileStream` | a file |
| `MemoryStream` | a block of memory |
| `StringStream` | a string |
| `EncryptedStream` | another stream, decrypted with a key |

```cpp
FileStream file("level1.dat");          // throws std::runtime_error if it can't be opened
uint16 width = file.ReadWordLE();       // LE: little-endian, BE: big-endian
uint16 height = file.ReadWordLE();
std::vector<uint8> tiles(width * height);
if (file.Read(tiles.data(), tiles.size()) != (ssize_t)tiles.size())
	throw std::runtime_error("level1.dat is too short");
```

`Read()` returns how many bytes it read, which can be less than you asked.
`ReadByte()`, `ReadWordLE()` and the other methods that return a value throw at
the end of the file instead.

`Seek()` moves to another position. `ReadAt()` reads from a position without
moving.

To read a text, a line at a time:

```cpp
char line[256];
while (file.ReadLine(line, sizeof(line)) != nullptr)
	Parse(line);
```

Things to know:

- `FileStream::WRITE_ONLY` empties the file, `READ_WRITE` doesn't.
- With `FileStream::IGNORE_CASE` the file is found even if its name is `LEVEL1.DAT`:
  useful for the files of old games, on Linux.
- `MemoryStream` and `StringStream` don't copy the data, except when you give a
  `std::string`: the data must last as long as the stream.
- `SubStream()` gives a part of a stream, for example a file inside an archive.
  Delete it before the stream it comes from.

## Bytes

Writes numbers in a buffer, to make a save file that is the same on every
machine. The last argument is the number of bytes:

```cpp
std::vector<uint8_t> data;
Bytes::Put(data, level, 1);
Bytes::Put(data, score, 4);
Bytes::Put(data, Bytes::Checksum(data.data(), data.size()), 4);
```

Reading it back:

```cpp
level = Bytes::Get(&data[0], 1);
score = Bytes::Get(&data[1], 4);
```

`Checksum()` helps to find out if a file is damaged. It doesn't stop
someone from changing it on purpose. `Get()` doesn't know how long the buffer is: check its
size before.

## ZLibDecompressor

Decompresses data made with zlib. You must know how big the result is:

```cpp
std::vector<uint8> output(expectedSize);
size_t size = output.size();
if (ZLibDecompressor::DecompressBuffer(input.data(), input.size(), output.data(), size) != 0)
	throw std::runtime_error("damaged data");
```
