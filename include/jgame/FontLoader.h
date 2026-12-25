/*
 * FontLoader.h
 *
 * Loads fonts by name. Derive from it to load your own fonts.
 */
#pragma once

#include <jgame/Font.h>

#include <memory>
#include <string>

namespace jgame {

class FontLoader {
public:
	virtual ~FontLoader() {}

	// Null if there is no such font
	virtual std::unique_ptr<Font> Load(const std::string& name) = 0;
};


// Only has the built-in font, called "builtin"
class BuiltinFontLoader final : public FontLoader {
public:
	virtual std::unique_ptr<Font> Load(const std::string& name) override;
};

} // namespace jgame
