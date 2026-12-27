# GameEngine documentation

These guides describe the reusable Win32/DirectX layer in this project. They focus on implementation behavior; game-specific startup, menu, and level flows are in the repository's [application and screen guide](../../docs/application-screens-and-saves.md).

- [Application loop and engine lifecycle](application-loop-and-engine-lifecycle.md): fixed-step updates, message dispatch, timers, engine transitions, and object lifetime.
- [Rendering, coordinates, and UI elements](rendering-and-ui-elements.md): Direct2D setup, logical camera/window scaling, cached images, text, buttons, and draw ordering.
- [Audio playback and resource lifetime](audio-playback.md): WAV conversion/mixing, MIDI playback, caching, IDs, volume, and shutdown.

The project overview is in [`../README.md`](../README.md). Cross-project asset loading and animation data flow are in [the central asset guide](../../docs/assets-and-audio-pipeline.md).
