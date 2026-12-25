# Input

- [Events](#events): call it once per frame
- [Keyboard](#keyboard)
- [Mouse](#mouse)
- [Gamepad](#gamepad): game controllers
- [TouchControls](#touchcontrols): buttons on the screen, for phones

## Events

Call `Events::Pump()` once per frame, before reading the input. All the other
classes on this page tell what happened up to that call:

```cpp
while (!Events::QuitRequested()) {
	Events::Pump();
	if (Keyboard::WasKeyPressed(Keyboard::KEY_ESCAPE))
		Events::RequestQuit();
	...
}
```

`QuitRequested()` becomes true when the user closes the window. You can also ask
to quit yourself, with `RequestQuit()`.

If nothing moves until the user does something, as in a menu or a card game,
let `Pump()` wait, so the game doesn't use the processor for nothing:

```cpp
Events::Pump(1000);     // waits for an event, for a second at most
```

On phones, pause and save when the user leaves the game: the system may close it
without warning.

```cpp
if (Events::WentToBackground())
	SaveGame();
```

## Keyboard

There are two questions you can ask about a key:

```cpp
if (Keyboard::IsKeyDown(Keyboard::KEY_LEFT))            // is it held down?
	x--;
if (Keyboard::WasKeyPressed(Keyboard::KEY_SPACE))       // has it just been pressed?
	Jump();
```

Use the first to move, the second for things that must happen once.

Keys are places on the keyboard, not letters: `KEY_W` is always the key above
`KEY_S`, even where another letter is printed on it.

### Typed text

For the name of a player or a saved game, read the text and not the keys, so
accents and layouts work:

```cpp
Keyboard::StartTextInput();         // when the text field opens
...
name += Keyboard::TypedText();      // in each frame
if (Keyboard::WasKeyPressed(Keyboard::KEY_BACKSPACE, true) && !name.empty())
	name.pop_back();
...
Keyboard::StopTextInput();          // when it closes
```

With `true`, `WasKeyPressed()` repeats while the key is held down.

The text is in UTF-8, where an accented letter is more than one byte: if you
accept them, `pop_back()` is not enough to delete one.

## Mouse

`ButtonEvents()` lists the buttons pressed and released since the last `Pump()`,
each with its position:

```cpp
for (const Mouse::ButtonEvent& event : Mouse::ButtonEvents()) {
	if (event.button == Mouse::BUTTON_LEFT && event.pressed)
		Click(event.where);
}
```

For what follows the pointer, use the current state:

```cpp
GFX::point pointer = Mouse::Position();
bool dragging = Mouse::IsButtonDown(Mouse::BUTTON_LEFT);
```

Positions are in the pixels of the screen bitmap, even if the window is larger. On
a touch screen a finger is the left button.

## Gamepad

There is nothing to do: a controller presses the keys of the keyboard, so a game
that uses `Keyboard` already works with it.

| Controller | Key |
|---|---|
| left stick, D-pad | Up, Down, Left, Right |
| A | Space and Return |
| B, right trigger | X |
| X | E |
| Y | R |
| Start | P |
| Back | Escape |

`Gamepad::IsConnected()` tells if there is one, for example to show the right
instructions.

## TouchControls

A stick and some buttons drawn over the game, for phones and tablets. They press
keys too. Choose a layout at the start:

```cpp
TouchControls::UseDefaultLayout(320, 200);      // the size of the screen bitmap
```

and draw them in each frame, over everything else:

```cpp
TouchControls::Draw(canvas);
gfx->Update();
```

They appear when the user touches the screen, and disappear with a keyboard or a
controller. On a computer you can try them with the mouse:

```cpp
TouchControls::SetMode(TouchControls::MODE_ON);
```

The default layout has the same buttons as a controller. To make your own, use
`SetStick()` and `AddButton()`:

```cpp
TouchControls::RemoveStick();
TouchControls::RemoveButtons();
TouchControls::SetStick(GFX::rect(0, 50, 160, 150), 30);
TouchControls::AddButton(290, 170, 20, Keyboard::KEY_SPACE, Keyboard::KEY_NONE, "JUMP");
```
