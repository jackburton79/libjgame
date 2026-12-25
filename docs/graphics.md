# Graphics

- [GraphicsEngine](#graphicsengine): the window and the screen
- [Bitmap](#bitmap): an image in memory
- [Canvas](#canvas): draws on a bitmap
- [Pattern](#pattern): fills with a pattern
- [Points, rects and colours](#points-rects-and-colours)
- [8 bit bitmaps](#8-bit-bitmaps)

## GraphicsEngine

Opens the window, and shows in it what you draw. There is only one:

```cpp
if (!GraphicsEngine::Initialize("My game", 320, 200, 3))
	return 1;
GraphicsEngine* gfx = GraphicsEngine::Get();
```

The screen here is 320 by 200 pixels and the window is three times bigger. You
always draw in the pixels of the screen: if the user resizes the window, the
picture is scaled to fit. For pixel art add
`GraphicsEngine::VIDEOMODE_PIXELATED`, or the pixels will be smoothed.

The screen is a bitmap, `ScreenBitmap()`. Draw on it, then call `Update()` once
per frame:

```cpp
Canvas canvas(gfx->ScreenBitmap());
canvas.Clear();
canvas.Blit(hero, position);
gfx->Update();
```

What you drew stays there in the next frame, so clear the screen or draw over
all of it.

While the game runs you can change:

| | |
|---|---|
| `SetFullscreen(on)` | full screen or window |
| `SetWindowSize(width, height)` | the size of the window |
| `SetVideoMode(width, height, 32, flags)` | the resolution of the screen |
| `SetFade(value)` | the brightness, from 0 (black) to 255 |
| `SetRenderingOffset(point)` | moves the whole picture, for example to shake it |

`SetVideoMode()` makes a new screen bitmap: don't keep the old pointer, or a
canvas on it.

Call `GraphicsEngine::Destroy()` before leaving `main()`.

## Bitmap

An image in memory: a sprite, a background, or the screen. Make an empty one, or
load it from a BMP file:

```cpp
Bitmap* panel = new Bitmap(100, 50, 32);        // 32 bits per pixel
Bitmap* sprite = Bitmap::Load("hero.bmp");      // null if it can't be read
```

When you don't need it any more, call `Release()`, not `delete`:

```cpp
sprite->Release();
```

If the pixels come from a file format of your own, copy them with
`ImportData()`. The rows must follow each other, without any space between them:

```cpp
Bitmap* tile = new Bitmap(64, 64, 8);
tile->ImportData(pixels, 64, 64);
```

### Transparency

`SetColorKey()` chooses a colour that is not drawn. `SetAlpha()` makes the whole
bitmap see-through, from 0 (invisible) to 255 (opaque):

```cpp
sprite->SetColorKey(GFX::Color(255, 0, 255));   // magenta is transparent
sprite->SetAlpha(128);                          // half see-through
```

Both only matter when the bitmap is drawn on another one.

### Mirroring

`Mirror()` and `Flip()` change the bitmap itself. To keep the original, use a
copy:

```cpp
Bitmap* facingLeft = facingRight->Clone();
facingLeft->Mirror();
```

`Mirror()` also moves the position of the bitmap, if you set one with
`SetPosition()`.

## Canvas

All the drawing is done with a canvas, on the screen or on any other bitmap. It
costs nothing to make: use a local variable, and don't keep it.

```cpp
Canvas canvas(gfx->ScreenBitmap());
canvas.FillRect(GFX::rect(10, 10, 50, 20), GFX::Color(200, 0, 0));
canvas.StrokeLine(GFX::point(0, 0), GFX::point(50, 50), GFX::Color(255, 255, 255));
canvas.FillCircle(GFX::point(100, 100), 20, GFX::Color(0, 0, 200));
```

`Fill...()` paints the inside of a shape, `Stroke...()` only its outline.

### Images

| | |
|---|---|
| `Blit(sprite, point)` | draws a bitmap at that point |
| `Blit(sprite, rect, point)` | draws a part of it, for example a frame of a sprite sheet |
| `BlitScaled(sprite, rect)` | stretches it to fill the rect |
| `BlitScaled(sprite, sourceRect, rect)` | stretches a part of it |
| `BlitMasked(sprite, point, mask, maskOrigin)` | draws it through a mask |

A frame of a sheet with 32 by 32 frames:

```cpp
canvas.Blit(sheet, GFX::rect(frame * 32, 0, 32, 32), position);
```

`BlitScaled()` is slower than `Blit()`. If a sprite always has the same size,
scale it once on another bitmap, and draw that one.

The mask of `BlitMasked()` is an 8 bit bitmap that says which pixels are drawn,
for example to hide a character behind a wall: 0 draws the pixel, 1 draws one in
four, 255 doesn't draw it.

### Origin and clipping

To draw a panel, move the origin to its corner and set a clipping. Then the
coordinates are relative to the panel, and nothing goes out of it:

```cpp
Canvas canvas(gfx->ScreenBitmap());
canvas.SetOrigin(panel.LeftTop());
canvas.SetClipping(GFX::rect(0, 0, panel.w, panel.h));
canvas.Blit(icon, GFX::point(4, 4));
```

Set the origin first: the clipping doesn't follow it afterwards.

Origin and clipping belong to the canvas, not to the bitmap. There is nothing to
restore at the end.

### Single pixels

`PutPixel()` is fine for a few pixels. To copy a whole image use
`Bitmap::ImportData()`. To compute an image pixel by pixel, write in its memory:

```cpp
bitmap->Lock();
uint8* pixels = static_cast<uint8*>(bitmap->Pixels());
for (int y = 0; y < bitmap->Height(); y++) {
	uint32* row = reinterpret_cast<uint32*>(pixels + y * bitmap->Pitch());
	for (int x = 0; x < bitmap->Width(); x++)
		row[x] = bitmap->MapRGBColor(x, y, 0);
}
bitmap->Unlock();
```

(This is for 32 bits per pixel: with 8 bits each pixel is a `uint8`.)

## Pattern

The `Fill...()` methods can paint only some of the pixels, and leave the others as
they are. It is a cheap way to darken what is behind a menu:

```cpp
canvas.FillRect(area, GFX::Color(0, 0, 0), Pattern::Dither());      // half of them
canvas.FillRect(area, GFX::Color(0, 0, 0), Pattern::Dither(4));     // 4 out of 16
```

You can also make your own, 8 by 8 pixels, with a byte for each row:

```cpp
const uint8 stripes[8] = { 0xff, 0, 0, 0, 0xff, 0, 0, 0 };
canvas.FillRect(area, GFX::Color(255, 255, 0), Pattern(stripes));
```

## Points, rects and colours

- `GFX::point(x, y)`
- `GFX::rect(x, y, width, height)`, with `Contains()` to know if a point is
  inside, `Intersects()` for two rects and `CenterIn()` to centre it in another
- `GFX::Color(red, green, blue)`

Coordinates are 16 bit numbers. If the world of your game is larger than that,
subtract the position of the camera before making a point.

The drawing methods also take a colour as a number, in the format of the bitmap.
`Bitmap::MapRGBColor()` makes one:

```cpp
const uint32 white = bitmap->MapRGBColor(255, 255, 255);
```

`Tinted()`, `Blended()` and `Darkened()` make a colour from another one.

## 8 bit bitmaps

In these bitmaps a pixel is the index of a colour in a palette of 256. The old
games work this way, and so do many of their files:

```cpp
GFX::Palette palette;
for (int i = 0; i < 256; i++)
	palette.colors[i] = GFX::Color(i, i, i);        // shades of grey
tile->SetPalette(palette);
tile->SetColorKey(0);                               // index 0 is transparent
```

- Colours given as a number are indices.
- To draw the same sprite in different colours, change its palette.
- Between two 8 bit bitmaps, use the same palette in both. Otherwise the colours
  are replaced with the nearest ones.
