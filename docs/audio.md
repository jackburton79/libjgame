# Audio

- [SoundEngine](#soundengine): plays sounds and music
- [Synth](#synth): makes sound effects without files
- [AudioStream](#audiostream): the source of the music

## SoundEngine

Start it once, then use `Get()`:

```cpp
SoundEngine::Initialize();
SoundEngine* sound = SoundEngine::Get();        // null if it could not start
```

Call `SoundEngine::Destroy()` before leaving `main()`.

A computer may have no sound card. If you check that `sound` isn't null, the game
can go on in silence.

### Sound effects

`PlaySample()` plays samples that are in memory. libjgame doesn't read WAV or
other audio files: load them yourself, or make the sounds with [`Synth`](#synth).

```cpp
sound->PlaySample(samples, 1, 22050);               // mono, 22050 Hz
sound->PlaySample(samples, 1, 22050, 0.5f);         // at half volume
```

Up to 8 sounds can play together. After that, the oldest is stopped.

To stop a sound before its end, keep the number that `PlaySample()` returns:

```cpp
uint32 alarm = sound->PlaySample(samples, 1, 22050);
...
sound->StopSample(alarm);
```

### Music

The music comes from an [`AudioStream`](#audiostream), read a little at a time.
Only one plays at a time: a new one replaces it.

```cpp
sound->PlayStream(new MyMusic("theme.raw"), 0.7f, 2000);    // fades in, for 2 seconds
...
sound->StopStream(1000);                                    // fades out
```

The engine deletes the stream: don't do it yourself.

`IsStreamPlaying()` becomes false when the music ends. To repeat it, write a stream
that goes back to the beginning by itself.

### Raw buffer

`InitBuffers()` and `Buffer()` play samples as you add them. They are meant for the
sound of a movie, that comes together with its frames. For anything else use the
methods above.

## Synth

Makes a sound from a line of text:

```cpp
Synth::Samples coin;
std::string error;
if (!Synth::Render("square 988 988 0.05 0.12 0.5 ; square 1318 1318 0.12 0.12", coin, error))
	std::cerr << error << std::endl;

sound->PlaySample(coin, 1, Synth::kDefaultSampleRate);
```

The text is a list of notes:

```
<wave> <from Hz> <to Hz> <seconds> <volume> [decay]
```

- The wave is `square`, `saw`, `triangle` or `noise`.
- The note slides from the first frequency to the second.
- The volume is from 0 to 1.
- With a higher decay the note fades out faster. It is 1.5 if you leave it out.

Notes joined by `;` play one after the other, notes joined by `+` play together.
Some examples to start from:

| | |
|---|---|
| jump | `square 200 600 0.15 0.2` |
| shot | `noise 2000 300 0.2 0.3 + square 800 100 0.1 0.2` |
| explosion | `noise 400 40 0.8 0.5` |

Make the samples once, when the game starts, and keep them.

## AudioStream

Derive from it to play music in a format of your own. `Read()` fills a buffer with
16 bit samples and returns how many bytes it wrote; 0 ends the music:

```cpp
class MyMusic : public AudioStream {
public:
	explicit MyMusic(const char* fileName) : fFile(fileName) {}

	uint16 Channels() const override { return 2; }
	uint32 SampleRate() const override { return 44100; }

	size_t Read(uint8* buffer, size_t bytes) override
	{
		ssize_t read = fFile.Read(buffer, bytes);
		return read > 0 ? read : 0;
	}

private:
	FileStream fFile;
};
```

`Read()` is called from another thread. It must be quick, and it must not use the
data of the game.
