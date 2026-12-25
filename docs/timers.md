# Timers

`Timer` has the clock and two kinds of timers. All the times are in milliseconds.

Call `Timer::Initialize()` at the start and `Timer::TearDown()` at the end.

## The speed of the game

`WaitSync()` waits for the rest of the frame, so the game runs at the same speed
even if some frames take longer to draw:

```cpp
while (!Events::QuitRequested()) {
	uint32 start = Timer::Ticks();
	Events::Pump();
	...
	gfx->Update();
	Timer::WaitSync(start, 33);         // 30 frames per second
}
```

`Ticks()` is the clock, `Wait()` just waits.

## Named timers

For something that happens every now and then: set a timer, and check it in the
loop.

```cpp
Timer::Set("spawn", 2000);
...
Timer* spawn = Timer::Get("spawn");
if (spawn->Expired()) {
	AddEnemy();
	spawn->Rearm();         // again in 2 seconds
}
```

`Expired()` stays true until you call `Rearm()`.

`Set()` with a name already in use deletes the old timer. Don't keep the pointer
for long: ask for it with `Get()`.

## Callbacks

Here the library calls a function of yours, once or at regular intervals:

```cpp
void HideMessage(void* parameter)
{
	static_cast<Message*>(parameter)->Hide();
}

Timer::AddOneShotTimer(3000, HideMessage, message);

int id = Timer::AddPeriodicTimer(500, BlinkCursor, nullptr);
...
Timer::RemoveTimer(id);
```

`Events::Pump()` calls the functions, so they can safely use the data of the game,
but they run only when you call it.

`RemoveTimer()` cancels both kinds. Do it before you delete what you passed as the
parameter. If the timer has already ended, it does nothing.
