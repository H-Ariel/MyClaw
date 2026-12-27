# Application, screens, menus, and saved data

This guide covers how the executable enters screens and levels, how one `BaseEngine` is replaced by another, and how settings/checkpoints are persisted. The `ClawLevelEngine`'s internal death/warp/boss states are covered separately in [`MyClaw/docs/level-lifecycle-and-states.md`](../MyClaw/docs/level-lifecycle-and-states.md).

## Startup

`main.cpp` constructs `GameMainApp`, calls `init()`, then calls `run()`. `BaseApp` creates the Win32 window, initializes `WindowManager` and `AudioManager`, and supplies the message/frame loop. `GameMainApp` initializes `SavedDataManager` and `AssetsManager`.

Startup screen selection differs by configuration:

- In Release, `GameMainApp::init` selects `OpeningScreenEngine`.
- In Debug, it starts a `LevelLoadingEngine` for level 3 (the menu line is commented out).

`OpeningScreenEngine` shows the title PCX, starts title audio, and advances to `MenuEngine` on input or when the audio-duration timer expires.

## Engine loop and transitions

`BaseApp::run` processes Win32 events and advances game logic at a fixed 60 Hz timestep, capping unusually long elapsed frames. Each iteration draws the current engine through `WindowManager`.

Every `BaseEngine` owns its `_elementsList` only by convention: it stores raw UI element pointers and calls `Logic`/`Draw` on them, but element lifetime is managed by the concrete engine. Timers registered in `_timers` are advanced by `BaseEngine::Logic`. `changeEngine(next)` stores `_nextEngine` and sets `stopEngine`; the app loop later retrieves the next shared engine through `getNextEngine`. This separates requesting a transition from replacing the active engine while it is executing.

`ScreenEngine` derives from `BaseEngine`, adds a background image to the element list, resets camera/window state for screen rendering, and deletes its element-list pointers at destruction. Subclasses must follow that ownership convention and avoid leaving duplicate or dangling entries in `_elementsList`.

## Menu navigation and game return

`MenuEngine` builds elements from static `HierarchicalMenu` data. A static current-menu pointer and menu stack track submenu navigation. Menu commands configure callbacks for starting/loading levels, toggling options, changing sliders, opening help/credits, exiting, or returning to the level.

- New-game level selection requests `LevelLoadingEngine(level)`.
- Loading a checkpoint first checks available saves and then requests `LevelLoadingEngine(level, checkpoint)`.
- `LevelLoadingEngine` displays its background briefly and then changes to `ClawLevelEngine::create(level, checkpoint)`.
- Help/pause screens are separate `MenuEngine` instances. Returning to the game uses `ClawLevelEngine::getInstance()` rather than constructing a new level engine.
- Returning to the main menu destroys the level-engine singleton and its level assets.

The menu's command encoding and save-availability presentation live in `MenuEngine.cpp` and `HierarchicalMenu.*`; inspect those together when adding a menu action.

## Checkpoints and level completion

`SavedDataManager` stores a settings record followed by game-save records for 14 levels and 3 save points per level. The file is `.\Assets\Claw.dat`, relative to the working directory. Both structs are packed binary layouts in `SavedDataManager.h`; changing field order, size, or packing changes the on-disk format and requires a deliberate compatibility/migration decision.

On first run, `SavedDataManager::Initialize` creates the save file with default settings and zeroed checkpoint records, then writes a starter save for level 1. `Finalize` writes the current settings back at the start of the file. `saveGame` writes a record at the calculated level/checkpoint offset; `canLoadGame` checks that the stored level/checkpoint identifiers match the requested record.

Checkpoint objects in `LevelEngine/Objects/Checkpoint.cpp` react when the player intersects their rectangle. They update `Player::startPosition`; super-checkpoints additionally serialize current player game data once and show a saved message. When a checkpoint load is requested, the level loading path passes its number to `ClawLevelEngine`, and `ActionPlane` loads the record and uses the matching super-checkpoint position during object initialization.

When a level is completed, `LevelEndEngine` saves the player's game data as the next level's start save (except after level 14), destroys the completed level engine, shows the score/treasure flow, then starts the next level or credits.

## Settings behavior

The packed settings fields are defined in `SavedDataManager::Settings` and surfaced by the menu. Current runtime reads found in the code include:

- `details`: controls creation of selected visual/sound objects and item behavior.
- `frontLayer`: controls visibility of the last level plane in `PlayState`.
- `soundVolume` and `musicVolume`: applied to `AudioManager` through `AssetsManager::applySettings`.

The menu persists/toggles `movies`, `voice`, `ambient`, and `area`, but those fields do not currently have other runtime reads in the game code. Treat their current implementation as UI/persisted data unless a new runtime use is added; do not infer behavior from the option label alone.

## Lifecycle notes for changes

- Use `changeEngine` to leave a screen/engine; use the `ClawLevelEngineState` queue for transitions inside an existing level.
- Preserve the shared `ClawLevelEngine` when returning from the in-game menu; destroying it reloads data/assets and changes player continuity.
- Keep saved data layout stable unless intentionally updating compatibility.
- Respect process working-directory-relative paths for both `Assets\CLAW.REZ` and `Assets\Claw.dat`.
- Debug startup skips the normal opening/menu path and debug audio is suppressed; validate the intended configuration.

## Related code

- `MyClaw/main.cpp`, `GameMainApp.*`, and `SavedDataManager.*`
- `GameEngine/BaseApp.*`, `BaseEngine.*`, and `WindowManager.*`
- `MyClaw/ScreenEngines/OpeningScreenEngine.*`, `ScreenEngine.*`, `LevelLoadingEngine.*`, and `MenuEngine/*`
- `MyClaw/ScreenEngines/LevelEndEngine/*` and `MyClaw/LevelEngine/Objects/Checkpoint.*`
