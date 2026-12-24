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
	static bool Initialize();
	static void Destroy();

	enum MASK_VALUES {
		MASK_NO_MASK = 0,
		MASK_SHADE = 1,
		MASK_COMPLETELY = 255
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

	void SetClipping(const GFX::rect* rect);

	enum VIDEOMODE_FLAGS {
		VIDEOMODE_WINDOWED = 0,
		VIDEOMODE_FULLSCREEN = 1,
		// Scale the screen to the window without smoothing (for pixel art)
		VIDEOMODE_PIXELATED = 2
	};
	void SetVideoMode(uint16 x, uint16 y, uint16 depth, uint16 flags);
	// The window can have a size of its own: the screen is scaled to fit it,
	// keeping its proportions. A game can then draw at a low resolution and
	// show it bigger. Call it after SetVideoMode(). Where the window is always
	// the whole screen (Android, iOS) it does nothing.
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
	void SaveCurrentMode();
	void RestorePreviousMode();

	GFX::rect ScreenFrame() const;
	void SetRenderingOffset(const GFX::point& point);

	void SetWindowCaption(const char* caption);

	Bitmap* ScreenBitmap();
	void Update();

	bool SaveScreenshot(const char* path);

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
