# Application loop and engine lifecycle

`BaseApp` owns the Win32 application shell. `BaseEngine` is the replaceable unit of screen/game behavior. The game specializes both in `MyClaw`; keep Captain Claw rules there rather than adding them to this reusable library.

## Initialization and shutdown

`BaseApp` construction registers the window class, initializes `WindowManager` (which creates and shows the HWND and Direct2D/DirectWrite resources), then initializes `AudioManager` against that window. The virtual `init()` implementation in `BaseApp` installs a plain `BaseEngine`; an application subclass replaces this with its initial screen.

Shutdown order matters. A derived application's destructor runs before `BaseApp::~BaseApp`, so it can tear down game-owned assets and screens while the window and audio services are still available. The base destructor then finalizes `AudioManager` before `WindowManager`. `MyClaw`'s concrete sequence is described in the [application/screen guide](../../docs/application-screens-and-saves.md).

## Main loop and timestep

`BaseApp::run` uses a fixed-step accumulator:

1. Read elapsed wall-clock milliseconds with `timeGetTime`.
2. Cap a single elapsed sample at `MAX_ITER_TIME` (20 ms), then add it to the accumulator.
3. Remove and dispatch all currently queued Win32 messages.
4. While at least `1000 / 60` ms has accumulated, call `BaseEngine::Logic(16)` and subtract the double-precision 60 Hz interval (`1000.0 / 60.0`) from the accumulator.
5. Draw once after logic using `WindowManager::BeginDraw`, optionally clear, call the active engine's `Draw`, and call `EndDraw`.
6. Sleep for the remaining time toward a 16 ms frame budget when possible.

The 20 ms cap limits catch-up work after a stall; this is not variable-delta simulation. Logic callbacks receive the integer value 16 ms even though the accumulator interval is about 16.67 ms. Drawing is not itself a logic tick. A window close posts `WM_QUIT`, which exits `run`; `timeBeginPeriod(1)` is paired with `timeEndPeriod(1)` on normal and early exits.

Do not assume the loop polls input state continuously. `WndProc` translates Win32 key/button/mouse messages into callbacks on the current engine. Mouse movement updates `BaseEngine::mousePosition`; `WM_SIZE` resizes the render target and then calls `OnResize`. Default engine event handlers are no-ops.

## BaseEngine update and draw ordering

`BaseEngine::Logic` updates registered timers first, removes entries whose timer reports finished, then calls `Logic(elapsedTime)` on each pointer in `_elementsList` in vector order. `Draw` calls each element's `Draw` in that same order, so list ordering is also the default layering order. The base class does not own/delete either list's entries.

The vectors contain raw pointers and the base destructor is empty. Concrete engines must keep their elements and timer objects alive for every update/draw that may use them, and must clean up objects according to their own ownership convention. A finished timer pointer is erased from `_timers`, but the `Timer` object itself is not deleted by `BaseEngine`.

Timers are updated using the logic timestep in milliseconds, not wall-clock frame time. `Timer` considers a zero-duration timer already finished when constructed/reset; `Timer(0, callback)` therefore does not invoke that callback. Positive durations reach the callback on the update that makes `timeLeft <= 0`. The timer marks itself finished before calling the callback, so a callback may reset it to make it active again. Do not destroy a timer while its pointer remains registered.

## Engine transitions

`changeEngine(shared_ptr<BaseEngine>)` stores the next engine in `_nextEngine` and sets `stopEngine`; it does not immediately replace the engine while the current callback is executing. When the main loop reaches a logic tick and sees `stopEngine`, it calls `getNextEngine`, which clears the stop flag and exchanges `_nextEngine` with null. The new engine receives `Logic(0)` before its first draw.

This design keeps the current engine alive through the callback that requested the transition and transfers lifetime through `shared_ptr`. Do not reuse the consumed `_nextEngine`, or change the current engine directly from a callback. The loop only consumes `_nextEngine` inside its fixed-step logic branch, while the outer loop also stops whenever `stopEngine` is set. Therefore, a transition requested from a raw Win32 event callback can end `run()` if that iteration has not accumulated a logic tick; prefer requesting transitions from engine logic or verify the event path always reaches the transition-consumption branch.

## Extension checklist

- Derive from `BaseEngine` for a new screen/state and override only the needed event, logic, and draw callbacks.
- Put persistent screen elements in `_elementsList` in the desired draw order and provide explicit ownership/teardown in the concrete class.
- Register each timer only while its `Timer` object is alive; remember that the base engine removes but does not delete completed timers.
- Request screen changes with `changeEngine`; ensure the next engine is initialized enough to handle `Logic(0)` followed by `Draw`.
- Keep window, graphics, and audio service usage within the lifetime established by `BaseApp`.

## Related code

- `BaseApp.h/.cpp`: Win32 registration/window creation, message pumping, update/render loop, and service teardown.
- `BaseEngine.h/.cpp`: engine callbacks, timer/element iteration, and deferred engine replacement.
- `Timer.h`: millisecond countdown and callback semantics.
- `MyClaw/ScreenEngines/`: concrete game screens that use this base.
