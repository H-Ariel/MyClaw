# GameEngine

`GameEngine` is the Win32/DirectX layer shared by the game. It owns the application loop, window and render-target setup, audio interfaces, and reusable UI elements. It is a static library, not the game executable.

## Files

```text
GameEngine/
|-- GameEngine.vcxproj
|-- GameEngineFramework.hpp          # Windows, Direct2D/DirectWrite, DirectSound includes/libs
|-- BaseApp.h / BaseApp.cpp          # window setup, message loop, engine lifecycle
|-- BaseEngine.h / BaseEngine.cpp    # per-screen logic, draw, timers, transitions
|-- WindowManager.h / WindowManager.cpp
|-- AudioManager.h / AudioManager.cpp
|-- MidiPlayer.h / MidiPlayer.cpp
|-- Timer.h
|-- Rectangle2D.h / Rectangle2D.cpp
|-- UI*.h / UI*.cpp                  # images, animations, buttons, and text elements
\-- docs/                             # implementation guides for this library
```

`BaseApp::run` processes Windows messages, advances engine logic on a fixed 60 Hz timestep, and draws through `WindowManager`. Screens derive from `BaseEngine`; the base class updates registered timers and UI elements and supports switching to the next engine. `WindowManager` centralizes Direct2D/DirectWrite rendering and caches brushes and images. Audio is handled separately by `AudioManager` and `MidiPlayer`.

## Dependencies and build

- Depends on `Framework`; the game-specific `MyClaw` project derives from the base application and engine classes.
- Uses Win32, Direct2D, DirectWrite, DirectSound, and WinMM; the project links the corresponding Windows libraries in `GameEngineFramework.hpp`.
- Targets C++20 and the Windows 10 SDK with Visual C++ toolset `v145`.
- Build through the solution using [`../AGENTS.md`](../AGENTS.md). No dedicated test project is present.

Keep level rules and other Captain Claw-specific behavior in `MyClaw`, not in this reusable platform/UI/audio layer. When changing a window or engine lifecycle, account for both message dispatch and the main loop's transition/teardown behavior.

See the cross-project guides for the [application/screen lifecycle](../docs/application-screens-and-saves.md) and [asset, animation, and audio flow](../docs/assets-and-audio-pipeline.md).

For implementation details within this library, see the [GameEngine documentation index](docs/README.md), which links guides for the application loop, rendering/UI, and audio.
