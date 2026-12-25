# Support

- [Reference](#reference): releases a bitmap by itself
- [Rng](#rng): random numbers
- [Platform](#platform)
- [Log](#log)
- [Utils](#utils)

## Reference

Bitmaps are reference counted: `Acquire()` adds a reference, `Release()` removes
one, and the last one deletes the bitmap. `Reference` does it for you:

```cpp
class Player {
	Reference<Bitmap> fSprite;          // released together with the player
public:
	explicit Player(Bitmap* sprite) : fSprite(sprite) {}
	void Draw(Canvas& canvas) { canvas.Blit(fSprite.Target(), GFX::point(0, 0)); }
};
```

It adds a reference of its own. If you have just made the bitmap you must still
release yours, or it is never deleted:

```cpp
Bitmap* sprite = Bitmap::Load("hero.bmp");
Player player(sprite);
sprite->Release();
```

To have your own reference counted class, derive from
`AutoDeletingReferenceable`.

## Rng

Random numbers. The same seed always gives the same numbers, on every system, so
you can generate the same dungeon again from its seed:

```cpp
Rng rng(seed);
int damage = rng.Int(1, 6);             // from 1 to 6, both included
float speed = rng.Range(0.5f, 1.5f);
if (rng.Chance(0.1f))                   // one time in ten
	DropTreasure();
```

For different numbers in each game, use the time as the seed.

## Platform

- `Platform::IsMobile()`: whether the game runs on Android or iOS
- `Platform::HasTouchScreen()`: call it after `GraphicsEngine::Initialize()`
- `Platform::UserDataDirectory()`: see [Files](files.md#where-to-write)

## Log

Colours for the messages in the terminal:

```cpp
std::cerr << Log::InRed("Can't load the map") << std::endl;
```

## Utils

Some functions, in `Utils.h`:

- `trimmed()` removes the spaces around a string.
- `fopen_case()` is an `fopen()` that ignores the case of the name.
- `path_dos_to_unix()` changes `\` into `/`.
