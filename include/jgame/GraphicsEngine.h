/*
 * GraphicsEngine.h
 *
 * The window and the screen. Draw on ScreenBitmap(), then call Update() to
 * show it.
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

	static GraphicsEngine* Get();
	static void Destroy();

	// The values of the mask in Canvas::BlitMasked()
	enum MASK_VALUES {
		MASK_NO_MASK = 0,		// draw the pixel
		MASK_SHADE = 1,			// draw one pixel in four
		MASK_COMPLETELY = 255	// don't draw it
	};

	// Deprecated: use Canvas. See MIGRATING.md.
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

	// Limits all the drawing on the screen to `rect`; null removes the limit.
	// Usually Canvas::SetClipping() is enough.
	void SetClipping(const GFX::rect* rect);

	enum VIDEOMODE_FLAGS {
		VIDEOMODE_WINDOWED = 0,
		VIDEOMODE_FULLSCREEN = 1,
		// No smoothing when scaling, for pixel art
		VIDEOMODE_PIXELATED = 2
	};
	// Opens a window with a screen of `width` x `height` pixels, shown `scale` times
	// bigger. `flags` are VIDEOMODE_FLAGS. Returns false if it fails.
	static bool Initialize(const char* caption, uint16 width, uint16 height,
		uint16 scale = 1, uint16 flags = VIDEOMODE_WINDOWED);
	[[deprecated("use the one that opens the window")]]
	static bool Initialize();

	// Changes the resolution of the screen, and replaces ScreenBitmap(). `depth` is
	// ignored, and so is VIDEOMODE_FULLSCREEN: use SetFullscreen(). Throws
	// std::runtime_error if it fails.
	void SetVideoMode(uint16 width, uint16 height, uint16 depth, uint16 flags);
	// Changes the size of the window, not the resolution of the screen
	void SetWindowSize(uint16 width, uint16 height);
	// On phones and tablets it is always full screen: CanToggleFullscreen() is false
	bool IsFullscreen() const;
	void SetFullscreen(bool on);
	bool CanToggleFullscreen() const;
	SDL_Window* Window() const;
	SDL_Renderer* Renderer() const;
	// Saves the current video mode, to restore it after a SetVideoMode()
	void SaveCurrentMode();
	void RestorePreviousMode();

	GFX::rect ScreenFrame() const;
	// Shows the screen moved by `point`, for example to shake it
	void SetRenderingOffset(const GFX::point& point);

	void SetWindowCaption(const char* caption);

	// The bitmap to draw on. The engine owns it, and SetVideoMode() replaces it.
	Bitmap* ScreenBitmap();
	// Shows what was drawn
	void Update();

	// Saves the screen as a BMP
	bool SaveScreenshot(const char* path);

	// The brightness, from 0 (black) to 255 (normal)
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
