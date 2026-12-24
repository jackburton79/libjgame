/*
 * GraphicsEngine.h
 *
 * The window and the screen. The screen is a Bitmap as big as Initialize() says:
 * a game draws on it with a Canvas, and Update() shows it, scaled to the window.
 * One frame is:
 *
 *   Events::Pump();
 *   Canvas canvas(gfx->ScreenBitmap());
 *   ...
 *   gfx->Update();
 */
#pragma once

#include <jgame/Bitmap.h>
#include <jgame/GraphicsDefs.h>

struct SDL_Window;
struct SDL_Renderer;

namespace jgame {
class GraphicsEngine {
public:
	struct RenderContext;

	// The only one there is: null before Initialize() and after Destroy(), which
	// stops SDL altogether
	static GraphicsEngine* Get();
	static void Destroy();

	// What a pixel of the mask does to the one drawn there, in
	// Canvas::BlitMasked(). Any other value is like MASK_NO_MASK.
	enum MASK_VALUES {
		MASK_NO_MASK = 0,		// draws it
		MASK_SHADE = 1,			// draws one in four
		MASK_COMPLETELY = 255	// leaves it out
	};

	// The blits here and below are the old ones, to be taken away: Canvas does
	// the same on any bitmap, the screen's one included. (These change the
	// destination rect, to the part that was drawn)
	[[deprecated("use Canvas::Blit()")]]
	static bool BlitBitmap(const Bitmap* sourceBitmap, GFX::rect* sourceRect,
						   Bitmap* destBitmap, GFX::rect* destRect);
	[[deprecated("use Canvas::BlitMasked()")]]
	static bool BlitBitmapWithMask(const Bitmap* sourceBitmap, GFX::rect* sourceRect,
								Bitmap* destBitmap, GFX::rect* destRect,
								const Bitmap* mask, GFX::rect* maskRect);
	[[deprecated("use Canvas::BlitScaled()")]]
	static bool BlitBitmapScaled(const Bitmap* sourceBitmap, GFX::rect* sourceRect,
							Bitmap* destBitmap, GFX::rect* destRect);

	enum BLITTING_FLAGS {
		BLITTING_NORMAL = 0,
		BLITTING_SCALED = 1
	};
	[[deprecated("use Canvas::Blit()")]]
	bool BlitToScreen(const Bitmap* sourceBitmap,
						  const GFX::point& position);
	[[deprecated("use Canvas::Blit()")]]
	bool BlitToScreen(const Bitmap* sourceBitmap,
					  GFX::rect* sourceRect,
					  GFX::rect* destRect);
	[[deprecated("use Canvas::BlitScaled()")]]
	bool BlitToScreenScaled(const Bitmap* sourceBitmap,
					  GFX::rect* sourceRect,
					  GFX::rect* destRect);

	// Nothing is drawn on the screen out of `rect`, until another one is set or it
	// is taken away with null. The canvases follow it, besides their own
	// clipping (which is usually all it takes, see Canvas::SetClipping()).
	void SetClipping(const GFX::rect* rect);

	enum VIDEOMODE_FLAGS {
		VIDEOMODE_WINDOWED = 0,
		VIDEOMODE_FULLSCREEN = 1,
		// Scale the screen to the window without smoothing (for pixel art)
		VIDEOMODE_PIXELATED = 2
	};
	// Opens a window called `caption` with a screen of `width` by `height` pixels in
	// it, shown `scale` times bigger. `flags` are VIDEOMODE_FLAGS. False if it can't.
	static bool Initialize(const char* caption, uint16 width, uint16 height,
		uint16 scale = 1, uint16 flags = VIDEOMODE_WINDOWED);
	// Without the window, which the first SetVideoMode() opens
	[[deprecated("use the one that opens the window")]]
	static bool Initialize();

	// The rest changes what there is, while the game runs.

	// Another screen, of `width` by `height` pixels, black, in the same window: the
	// ScreenBitmap() there was is released. Of the `flags` only VIDEOMODE_PIXELATED
	// counts, for full screen there is SetFullscreen(). It has always 32 bits per
	// pixel, whatever `depth` says. Throws std::runtime_error if it fails.
	void SetVideoMode(uint16 width, uint16 height, uint16 depth, uint16 flags);
	// The window can have a size of its own: the screen is scaled to fit it,
	// keeping its proportions. In full screen it is the size for when the window
	// comes back. Where the window is always the whole screen (Android, iOS) it does
	// nothing.
	void SetWindowSize(uint16 width, uint16 height);
	// Full screen on and off while the game runs (VIDEOMODE_FULLSCREEN is only
	// read when the window is made). The window keeps its own size for when
	// it comes back. Where the window is always full screen (Android, iOS) there is
	// nothing to switch: CanToggleFullscreen() is false, IsFullscreen() is true
	// and SetFullscreen() does nothing, so a game can leave the option out.
	bool IsFullscreen() const;
	void SetFullscreen(bool on);
	bool CanToggleFullscreen() const;
	// The SDL window and renderer the engine draws on (null before SetVideoMode())
	SDL_Window* Window() const;
	SDL_Renderer* Renderer() const;
	// Remembers the size and the flags of the screen, to go back to them after
	// another SetVideoMode()
	void SaveCurrentMode();
	void RestorePreviousMode();

	GFX::rect ScreenFrame() const;
	// Update() shows the screen moved by so many pixels, to shake it for example
	void SetRenderingOffset(const GFX::point& point);

	void SetWindowCaption(const char* caption);

	// The screen, to draw on. Null before SetVideoMode(), and another one after
	// each call to it: the engine owns it.
	Bitmap* ScreenBitmap();
	// Shows in the window what was drawn on the screen
	void Update();

	// The screen as a BMP file
	bool SaveScreenshot(const char* path);

	// How bright Update() shows the screen: 255 as it is, 0 black
	void SetFade(uint16 value);

private:
	RenderContext* fRenderContext;

	Bitmap* fScreen;
	uint16 fFlags;
	uint8 fFade;
	GFX::point fRenderingOffset;

	GFX::rect fOldRect;
	uint16 fOldDepth;
	uint16 fOldFlags;

	GraphicsEngine();
	~GraphicsEngine();
};

} // namespace jgame
