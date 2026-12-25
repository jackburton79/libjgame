# From libjgame 3.x to 4.0

Drawing is now done with a `Canvas`. The old methods still work, but they are
deprecated and will be removed. If your game is built with `-Werror`, add
`-Wno-error=deprecated-declarations` until you have replaced them all.

| 3.x | 4.0 |
|-----|-----|
| `sprite->BlitTo(target, point)`, `gfx->BlitToScreen()`, `GraphicsEngine::BlitBitmap()` | `canvas.Blit()` |
| `gfx->BlitToScreenScaled()`, `GraphicsEngine::BlitBitmapScaled()` | `canvas.BlitScaled()` |
| `GraphicsEngine::BlitBitmapWithMask()` | `canvas.BlitMasked()` |
| `bitmap->Clear()` | `canvas.Clear()` |
| `bitmap->FillRect()`, `StrokeLine()`, `PutPixel()`... | the same on `canvas`, with a `GFX::point` instead of two numbers |
| `bitmap->StrokeRect()` | `canvas.StrokeRect()`: a pixel smaller, add 1 to the width and the height for the same picture |
| `bitmap->FillCircle()` | `canvas.FillCircle()`: a pixel larger, take 1 from the radius for the same picture |
| `bitmap->FillRectDithered(rect, color, level)` | `canvas.FillRect(rect, color, Pattern::Dither(level))` |
| `font.DrawText(bitmap, ...)`, `DrawCentered()`, `TouchControls::Draw(bitmap)` | the same with a `canvas` |
| `bitmap->SetAlpha(255, false)` | `bitmap->SetAlpha(255)`: 255 is opaque |
| `bitmap->SetColorKey(r, g, b)`, `SetColorKey(key, true)` | `bitmap->SetColorKey(GFX::Color(r, g, b))`, `SetColorKey(key)` |
| `bitmap->SetColorKey(key, false)` | `bitmap->ClearColorKey()` |
| `check_types_size()`, `ReleaseAndNil()` | not needed any more |
| `Timer::RemovePeriodicTimer()` | `Timer::RemoveTimer()`, for one shot timers too |
| `GraphicsEngine::Initialize()`, `SetVideoMode()`, `SetWindowSize()`, `SetWindowCaption()` to start | `GraphicsEngine::Initialize(caption, width, height, scale, flags)` |
| `GFX::kPaletteYellow`, `kPaletteRed`... | gone: `GFX::Palette(color, color)` makes one |
| `bitmap->GetMirrored()` | gone: `Clone()`, then `Mirror()` |

Also:

- The blits no longer change the rects you pass.
- `BlitScaled()` skips the transparent pixels.
- If you have a class derived from `Font`, override the `DrawGlyph()` that takes
  a `Canvas`. The compiler won't tell you if it still has the old one.
