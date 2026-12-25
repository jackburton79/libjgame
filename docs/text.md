# Text

- [Font](#font): draws text on a canvas
- [Your own font](#your-own-font)
- [FontLoader](#fontloader): loads fonts by name

## Font

`Font::Builtin()` is a tiny font, 3 by 5 pixels, that needs no files. It has upper
case letters, digits and some punctuation:

```cpp
const Font& font = Font::Builtin();
const uint32 white = canvas.Target()->MapRGBColor(255, 255, 255);

font.DrawText(canvas, 10, 10, "SCORE 120", white);
font.DrawText(canvas, 10, 20, "GAME OVER", white, 3);       // three times bigger
font.DrawCentered(canvas, 160, 90, "PRESS SPACE", white, 2);
```

`DrawText()` starts from the top left corner of the text. `DrawCentered()` centres
it on an x coordinate, and adds a dark shadow.

`TextWidth()` and `Height()` give the size of a text. `Height()` doesn't know
about the scale: multiply it yourself.

```cpp
int x = 310 - font.TextWidth("SCORE 120", 2);               // right aligned
```

### More than one line

`TruncateString()` takes from a string the first line that fits in a width, and
leaves the rest:

```cpp
std::string text = "THE DOOR IS LOCKED. MAYBE THERE IS A KEY SOMEWHERE.";
int y = 40;
while (!text.empty()) {
	std::string line = font.TruncateString(text, 100);
	font.DrawText(canvas, 10, y, line, white);
	y += font.Height() + 2;
}
```

## Your own font

Derive from `Font`, and say how big each character is and how to draw it. This one
takes the characters from a bitmap, where they are all in a row, 8 by 8 pixels,
starting from the space:

```cpp
class SheetFont : public Font {
public:
	explicit SheetFont(Bitmap* sheet) : fSheet(sheet) {}

	int Height() const override { return 8; }
	int Advance(uint8 ch) const override { return Has(ch) ? 8 : 0; }
	int GlyphWidth(uint8 ch) const override { return Has(ch) ? 8 : 0; }

	void DrawGlyph(Canvas& canvas, int x, int y, uint8 ch, uint32 color,
		int scale) const override
	{
		if (!Has(ch))
			return;
		canvas.BlitScaled(fSheet, GFX::rect((ch - ' ') * 8, 0, 8, 8),
			GFX::rect(x, y, 8 * scale, 8 * scale));
	}

private:
	bool Has(uint8 ch) const { return ch >= ' ' && (ch - ' ') * 8 < fSheet->Width(); }

	Bitmap* fSheet;
};
```

`Advance()` is how much space a character takes, `GlyphWidth()` is the width of
the drawing alone. All the other methods work without writing anything else.

This font ignores `color`, because the characters have the colours of the bitmap.

Every byte of a string is a character. For UTF-8, override `TextWidth()` and
`DrawText()` too.

## FontLoader

Useful if the code that draws shouldn't know where the fonts come from. Derive
from it, and return a font for each name you know:

```cpp
class MyFontLoader : public FontLoader {
public:
	std::unique_ptr<Font> Load(const std::string& name) override
	{
		if (name == "small")
			return std::make_unique<BuiltinFont>();
		return nullptr;
	}
};
```
