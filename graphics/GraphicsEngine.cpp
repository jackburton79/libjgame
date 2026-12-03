#include <algorithm>
#include <iostream>
#include <stdexcept>

#include <jgame/Bitmap.h>
#include <jgame/GraphicsEngine.h>
#include <jgame/Log.h>

#include <SDL.h>

namespace jgame {

struct GraphicsEngine::RenderContext {
	RenderContext();
	~RenderContext();

	RenderContext(const RenderContext&) = delete;

	SDL_Window *SDLWindow;
	SDL_Renderer *SDLRenderer;
	SDL_Texture* SDLTexture;
};

GraphicsEngine::RenderContext::RenderContext()
	:
	SDLWindow(nullptr),
	SDLRenderer(nullptr),
	SDLTexture(nullptr)
{
}


GraphicsEngine::RenderContext::~RenderContext()
{
	if (SDLTexture != nullptr)
		SDL_DestroyTexture(SDLTexture);
	if (SDLRenderer != nullptr)
		SDL_DestroyRenderer(SDLRenderer);
	if (SDLWindow != nullptr)
		SDL_DestroyWindow(SDLWindow);
}


static GraphicsEngine *sGraphicsEngine = nullptr;

GraphicsEngine::GraphicsEngine()
	:
	fRenderContext(nullptr),
	fScreen(nullptr),
	fFlags(0),
	fFade(255),
	fOldDepth(0),
	fOldFlags(0)
{
	fRenderingOffset.x = fRenderingOffset.y = 0;
	fOldRect.w = fOldRect.h = fOldRect.x = fOldRect.y = 0;
	// Android: the Back key comes to the game as a key (Keyboard's Escape)
	// instead of closing the program
	SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
	if (SDL_Init(SDL_INIT_VIDEO) != 0)
		throw std::runtime_error("GraphicsEngine: SDL Error");
	SDL_ShowCursor(0);

	fRenderContext = new GraphicsEngine::RenderContext();
}


GraphicsEngine::~GraphicsEngine()
{
	if (fScreen != nullptr)
		fScreen->Release();
	delete fRenderContext;
	SDL_Quit();
}


/* static */
GraphicsEngine*
GraphicsEngine::Get()
{
	return sGraphicsEngine;
}


/* static */
bool
GraphicsEngine::Initialize()
{
	try {
		sGraphicsEngine = new GraphicsEngine();
	} catch (...) {
		sGraphicsEngine = nullptr;
		return false;
	}

	if (!GFX::InitializeGlobalPalettes()) {
		return false;
	}

	return true;
}


/* static */
void
GraphicsEngine::Destroy()
{
	delete sGraphicsEngine;
	sGraphicsEngine = nullptr;
	GFX::DestroyGlobalPalettes();
}


void
GraphicsEngine::SetClipping(const GFX::rect* rect)
{
	if (fScreen == nullptr)
		return;
	if (rect != nullptr) {
		SDL_Rect sdlRect;
		GFXRectToSDLRect(rect, &sdlRect);
		SDL_SetClipRect(fScreen->Surface(), &sdlRect);
	} else
		SDL_SetClipRect(fScreen->Surface(), nullptr);
}


bool
GraphicsEngine::BlitToScreen(const Bitmap* sourceBitmap,
					  const GFX::point& position)
{
	if (fScreen == nullptr)
		return false;
	SDL_Rect sdlDestRect = {
		position.x,
		position.y,
		sourceBitmap->Width(),
		sourceBitmap->Height()
	};
	return SDL_BlitSurface(sourceBitmap->Surface(), nullptr,
					fScreen->Surface(), &sdlDestRect) == 0;
}


bool
GraphicsEngine::BlitToScreen(const Bitmap* source, GFX::rect *sourceRect,
		GFX::rect *destRect)
{
	if (fScreen == nullptr)
		return false;
	SDL_Rect sdlSourceRect;
	SDL_Rect sdlDestRect;
	SDL_Rect* sdlSourceRectPtr = nullptr;
	SDL_Rect* sdlDestRectPtr = nullptr;
	if (sourceRect != nullptr) {
		GFXRectToSDLRect(sourceRect, &sdlSourceRect);
		sdlSourceRectPtr = &sdlSourceRect;
	}
	if (destRect != nullptr) {
		GFXRectToSDLRect(destRect, &sdlDestRect);
		sdlDestRectPtr = &sdlDestRect;
	}

	int result = SDL_BlitSurface(source->Surface(), sdlSourceRectPtr,
					fScreen->Surface(), sdlDestRectPtr);

	if (destRect != nullptr)
		SDLRectToGFXRect(&sdlDestRect, destRect);

	return result == 0;
}


bool
GraphicsEngine::BlitToScreenScaled(const Bitmap* source, GFX::rect *sourceRect,
		GFX::rect *destRect)
{
	if (fScreen == nullptr)
		return false;
	SDL_Rect sdlSourceRect;
	SDL_Rect sdlDestRect;
	SDL_Rect* sdlSourceRectPtr = nullptr;
	SDL_Rect* sdlDestRectPtr = nullptr;
	if (sourceRect != NULL) {
		GFXRectToSDLRect(sourceRect, &sdlSourceRect);
		sdlSourceRectPtr = &sdlSourceRect;
	}
	if (destRect != nullptr) {
		GFXRectToSDLRect(destRect, &sdlDestRect);
		sdlDestRectPtr = &sdlDestRect;
	}

	int result = SDL_BlitScaled(source->Surface(), sdlSourceRectPtr,
					fScreen->Surface(), sdlDestRectPtr);

	if (destRect != nullptr)
		SDLRectToGFXRect(&sdlDestRect, destRect);

	return result == 0;
}


/*static*/
bool
GraphicsEngine::BlitBitmap(const Bitmap* source, GFX::rect *sourceRect,
		Bitmap *dest, GFX::rect *destRect)
{
	SDL_Rect sdlSourceRect;
	SDL_Rect sdlDestRect;
	SDL_Rect* sdlSourceRectPtr = nullptr;
	SDL_Rect* sdlDestRectPtr = nullptr;
	if (sourceRect != nullptr) {
		GFXRectToSDLRect(sourceRect, &sdlSourceRect);
		sdlSourceRectPtr = &sdlSourceRect;
	}
	if (destRect != nullptr) {
		GFXRectToSDLRect(destRect, &sdlDestRect);
		sdlDestRectPtr = &sdlDestRect;
	}

	int result = SDL_BlitSurface(source->Surface(), sdlSourceRectPtr,
					dest->Surface(), sdlDestRectPtr);

	if (destRect != nullptr)
		SDLRectToGFXRect(&sdlDestRect, destRect);

	return result == 0;
}


/*static*/
bool
GraphicsEngine::BlitBitmapWithMask(const Bitmap* bitmap,
		GFX::rect *source, Bitmap *destBitmap, GFX::rect *dest,
		const Bitmap* mask, GFX::rect *maskRect)
{
	if (dest == nullptr || maskRect == nullptr || mask->BitsPerPixel() != 8)
		return false;

	// The part of the sprite left of or above the destination is skipped.
	// (the caller's rect is left alone)
	const int destX = std::max<int>(dest->x, 0);
	const int destY = std::max<int>(dest->y, 0);
	const int xStart = destX - dest->x;
	const int yStart = destY - dest->y;

	if (!mask->Lock())
		return false;

	const uint8* const maskBase = reinterpret_cast<const uint8*>(mask->Pixels());
	const int maskPitch = mask->Pitch();
	const int maskWidth = mask->Width();
	const int maskHeight = mask->Height();
	const int width = bitmap->Width();
	const int height = bitmap->Height();

	bool success = true;
	for (int y = yStart; y < height; y++) {
		// maskRect's corner goes with the sprite's, in both directions. The
		// mask coordinates can fall outside the mask bitmap, e.g. when an
		// actor is positioned near or beyond the area boundary: whatever is
		// outside counts as fully masked.
		const int maskY = maskRect->y + y;
		const bool maskRowValid = maskY >= 0 && maskY < maskHeight;
		const uint8* maskPixels = maskRowValid
			? maskBase + maskY * maskPitch : nullptr;
		auto valueAt = [&](int x) -> uint8 {
			const int maskX = maskRect->x + x;
			return maskRowValid && maskX >= 0 && maskX < maskWidth
				? maskPixels[maskX] : (uint8)MASK_COMPLETELY;
		};
		auto isPlain = [&](int x) {
			const uint8 value = valueAt(x);
			return value != MASK_COMPLETELY && value != MASK_SHADE;
		};

		for (int x = xStart; x < width;) {
			const uint8 value = valueAt(x);
			if (value == MASK_COMPLETELY
				|| (value == MASK_SHADE && (y % 2 != 0 || x % 2 != 0))) {
				x++;
				continue;
			}
			// Pixels that are simply drawn go in one blit per run
			int end = x + 1;
			if (value != MASK_SHADE) {
				while (end < width && isPlain(end))
					end++;
			}
			SDL_Rect sourceRect = { x, y, end - x, 1 };
			SDL_Rect destRect = { x - xStart + destX, y - yStart + destY, end - x, 1 };
			if (SDL_BlitSurface(bitmap->Surface(), &sourceRect,
					destBitmap->Surface(), &destRect) != 0)
				success = false;
			x = end;
		}
	}
	mask->Unlock();

	return success;
}


/* static */
bool
GraphicsEngine::BlitBitmapScaled(const Bitmap* bitmap, GFX::rect* sourceRect,
							Bitmap* surface, GFX::rect* destRect)
{
	SDL_Rect sdlSourceRect;
	SDL_Rect sdlDestRect;
	SDL_Rect* sdlSourceRectPtr = nullptr;
	SDL_Rect* sdlDestRectPtr = nullptr;
	if (sourceRect != nullptr) {
		GFXRectToSDLRect(sourceRect, &sdlSourceRect);
		sdlSourceRectPtr = &sdlSourceRect;
	}
	if (destRect != nullptr) {
		GFXRectToSDLRect(destRect, &sdlDestRect);
		sdlDestRectPtr = &sdlDestRect;
	}
	return SDL_SoftStretch(bitmap->Surface(), sdlSourceRectPtr,
			surface->Surface(), sdlDestRectPtr) == 0;
}


void
GraphicsEngine::SetVideoMode(uint16 width, uint16 height, uint16 depth,
		uint16 flags)
{
	if (fRenderContext->SDLWindow == nullptr) {
		// Phones and tablets: the screen turns only between the orientations
		// that suit the mode, so that a wide game is never shown on a screen
		// held upright (a game can say otherwise by setting the hint first)
		if (SDL_GetHint(SDL_HINT_ORIENTATIONS) == nullptr) {
			SDL_SetHint(SDL_HINT_ORIENTATIONS, width >= height
				? "LandscapeLeft LandscapeRight" : "Portrait PortraitUpsideDown");
		}
		int SDLWindowFlags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE;
		if (flags & VIDEOMODE_FULLSCREEN)
			SDLWindowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
		if (SDL_CreateWindowAndRenderer(width, height, SDLWindowFlags,
										&fRenderContext->SDLWindow,
										&fRenderContext->SDLRenderer) != 0) {
			throw std::runtime_error("Cannot Create Window");
		}
	}

	if (fRenderContext->SDLTexture != nullptr) {
		SDL_DestroyTexture(fRenderContext->SDLTexture);
		fRenderContext->SDLTexture = nullptr;
	}

	// Read when the texture is created: smooth scaling, unless asked otherwise
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,
		(flags & VIDEOMODE_PIXELATED) ? "nearest" : "linear");
	SDL_RenderSetLogicalSize(fRenderContext->SDLRenderer, width, height);

	// TODO: We don't respect the depth parameter
	SDL_Surface* surface = SDL_CreateRGBSurface(0, width, height, 32, 0, 0, 0, 0);
	if (surface == nullptr)
		throw std::runtime_error("GraphicsEngine: cannot create the screen surface");
	fRenderContext->SDLTexture = SDL_CreateTexture(fRenderContext->SDLRenderer,
						SDL_PIXELFORMAT_RGB888,
						SDL_TEXTUREACCESS_STREAMING,
						width, height);
	if (fRenderContext->SDLTexture == nullptr) {
		SDL_FreeSurface(surface);
		throw std::runtime_error("GraphicsEngine: cannot create the screen texture");
	}
	// A new texture: the fade goes on as it was
	SDL_SetTextureColorMod(fRenderContext->SDLTexture, fFade, fFade, fFade);

	if (fScreen != nullptr)
		fScreen->Release();

	fScreen = new Bitmap(surface, true);
	fFlags = flags;

	// Center cursor in window
	SDL_WarpMouseInWindow(fRenderContext->SDLWindow,
						fScreen->Width() / 2, fScreen->Height() / 2);
}


void
GraphicsEngine::SetWindowSize(uint16 width, uint16 height)
{
	SDL_Window* window = fRenderContext->SDLWindow;
	// Where the window is always the whole screen (Android) it has no size of
	// its own: SDL would take the size as the window's all the same, and draw
	// in that much of the screen only
	if (window == nullptr || (fFlags & VIDEOMODE_FULLSCREEN) || !CanToggleFullscreen())
		return;

	SDL_SetWindowSize(window, width, height);
	SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
}


bool
GraphicsEngine::IsFullscreen() const
{
	SDL_Window* window = fRenderContext->SDLWindow;
	if (window == nullptr)
		return false;
	// (SDL doesn't mark the window of Android as full screen, but it is)
	if (!CanToggleFullscreen())
		return true;
	return (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
}


void
GraphicsEngine::SetFullscreen(bool on)
{
	SDL_Window* window = fRenderContext->SDLWindow;
	if (window == nullptr || !CanToggleFullscreen())
		return;

	if (SDL_SetWindowFullscreen(window, on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0) != 0) {
		std::cerr << "GraphicsEngine::SetFullscreen(" << on << "): "
			<< SDL_GetError() << std::endl;
		return;
	}
	// What SetVideoMode() was given is kept true, for SetWindowSize() and
	// for the mode SaveCurrentMode() remembers
	if (on)
		fFlags |= VIDEOMODE_FULLSCREEN;
	else
		fFlags &= ~VIDEOMODE_FULLSCREEN;
}


bool
GraphicsEngine::CanToggleFullscreen() const
{
#if defined(__ANDROID__) || defined(__IPHONEOS__)
	return false;
#else
	return true;
#endif
}


SDL_Window*
GraphicsEngine::Window() const
{
	return fRenderContext->SDLWindow;
}


SDL_Renderer*
GraphicsEngine::Renderer() const
{
	return fRenderContext->SDLRenderer;
}


void
GraphicsEngine::SaveCurrentMode()
{
	if (fScreen != nullptr) {
		SDL_Surface* surface = fScreen->Surface();
		fOldRect.x = fOldRect.y = 0;
		fOldRect.w = surface->w;
		fOldRect.h = surface->h;
		fOldDepth = surface->format->BitsPerPixel;
		fOldFlags = fFlags;
	}
}


void
GraphicsEngine::RestorePreviousMode()
{
	if (fOldDepth != 0) {
		SetVideoMode(fOldRect.w, fOldRect.h, fOldDepth, fOldFlags);
		fOldDepth = 0;
	}
}


GFX::rect
GraphicsEngine::ScreenFrame() const
{
	return fScreen != nullptr ? fScreen->Frame() : GFX::rect();
}


void
GraphicsEngine::SetRenderingOffset(const GFX::point& point)
{
	fRenderingOffset = point;
}


void
GraphicsEngine::SetWindowCaption(const char* caption)
{
	if (fRenderContext != nullptr && fRenderContext->SDLWindow != nullptr)
		SDL_SetWindowTitle(fRenderContext->SDLWindow, caption);
}


Bitmap*
GraphicsEngine::ScreenBitmap()
{
	return fScreen;
}


void
GraphicsEngine::Update()
{
	if (fScreen == nullptr)
		return;
	SDL_UpdateTexture(fRenderContext->SDLTexture, nullptr,
			fScreen->Surface()->pixels,
			fScreen->Surface()->pitch);
	SDL_RenderClear(fRenderContext->SDLRenderer);
	SDL_Rect rect = { 0, 0, ScreenFrame().w, ScreenFrame().h };
	rect.x = fRenderingOffset.x;
	rect.y = fRenderingOffset.y;
	SDL_RenderCopy(fRenderContext->SDLRenderer, fRenderContext->SDLTexture, nullptr, &rect);
	SDL_RenderPresent(fRenderContext->SDLRenderer);
}


bool
GraphicsEngine::SaveScreenshot(const char* path)
{
	if (fScreen == nullptr)
		return false;
	if (SDL_SaveBMP(fScreen->Surface(), path) != 0) {
		std::cerr << "GraphicsEngine::SaveScreenshot(" << path << "): "
			<< SDL_GetError() << std::endl;
		return false;
	}
	return true;
}


void
GraphicsEngine::SetFade(uint16 value)
{
	if (value > 255)
		return;
	fFade = static_cast<uint8>(value);
	if (fRenderContext->SDLTexture != nullptr)
		SDL_SetTextureColorMod(fRenderContext->SDLTexture, fFade, fFade, fFade);
}

} // namespace jgame
