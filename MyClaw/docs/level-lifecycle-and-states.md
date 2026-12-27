# Level lifecycle and state machines

The level code has two different state machines. `ClawLevelEngineState` controls what the whole level engine is doing (play, player death, warp animation, game over). `ActionPlane::LevelState` controls the boss introduction within the active level. The first is a polymorphic state-object hierarchy; the second is an enum and a switch. They solve different problems and should be reasoned about separately.

## Level startup and ownership

`ClawLevelEngine::create` creates a shared engine instance. Its constructor loads level WWD data and creates one plane per WWD plane: the WWD main plane becomes an `ActionPlane`; other planes become `LevelPlane`. Each plane is initialized as it is created. The action plane initializes physics and the player before it asks `LevelPlane::init` to convert WWD records into objects.

The level engine keeps the WWD alive in `_wwd`, owns plane objects through `vector<shared_ptr<LevelPlane>> _planes`, and exposes the main plane as the raw `actionPlane` pointer (which refers to an element also owned by `_planes`). It owns `_hud`, `_inputController`, `_state`, and `_nextState` with `unique_ptr`. The shared player lives in `GlobalObjects::player` so it can persist across level changes; the HUD receives a shared reference at construction instead of looking it up globally during drawing.

Each plane and the HUD are also registered in `BaseEngine::_elementsList` as non-owning `UIBaseElement*` pointers, allowing `BaseEngine::Logic` and `Draw` to visit them. The owning shared pointers/raw members must outlive their entries in this list.

## Outer state-object machine

`ClawLevelEngine::Logic` calls `_state->Logic(elapsedTime)`, then moves `_nextState` into `_state` if a new state was requested. `switchState` only queues the replacement instead of destroying the currently executing object immediately. This deferred handoff avoids destroying a state while one of its methods is still on the stack. `ClawLevelEngine::Draw` first draws normal engine elements and then calls the current state's `Draw` for transition overlays or game-over art.

| State | Purpose and transition |
|---|---|
| `PlayState` | Runs `BaseEngine::Logic`, aligns all planes to the action-plane camera position, and checks for completed death animation, level completion, or exhausted lives. A spike death with remaining lives queues `DeathCloseState`; another completed death queues `DeathFallState`; a completed level changes to `LevelEndEngine`; no lives plus completed death queues `GameOverState`. It sets front-plane visibility from the saved setting when constructed. |
| `DeathFallState` | Continues moving the player downward and updates its animation until it passes below the camera; then loses a life, plays the fade sound, and queues `DeathCloseState`. |
| `DeathCloseState` | Draws a shrinking circular opening around the player. When closed, calls `backToLife`, resets action-plane objects, updates engine elements/camera positions, plays the flag sound, and queues `DeathOpenState`. |
| `DeathOpenState` | Draws the circle expanding back to the full screen, then queues `PlayState`. |
| `WrapCloseState` | Draws a closing screen cover. At closure it teleports the player to the destination and stops the player's speed. For a boss warp it calls `ActionPlane::playerEnterToBoss` and updates the player's start position. It updates player animation and camera/plane positions, then queues `WrapOpenState`. |
| `WrapOpenState` | Opens the screen cover and queues `PlayState` when it has moved past the camera. |
| `GameOverState` | Displays the game-over image for a delay, then selects the main menu and requests a transition to `MenuEngine`. |

`PlayState` does not run during transition states unless that transition explicitly calls base-engine logic. Consequently, normal plane/object updates are paused during most death and warp animations; do not assume a transition is only a visual overlay.

`LevelEndEngine` has its own smaller state-object machine for the score screen: `StartState` advances to `DrawScoreState`, which builds the score display and requests `WaitState`; an input advances to `EndState`, which opens credits or the next level. It owns the current and pending states with `unique_ptr` and applies a pending state after the current state's `Logic` returns.

## State request rules

Use `switchState(newState)` for a level-state change, not direct deletion/replacement of `_state` from within its logic. The queued state is applied after the current state's logic returns. `changeEngine(...)` is different: it requests a switch of the entire `BaseEngine` through `BaseEngine`'s engine-transition mechanism. Use the level state machine for transitions inside one level; use an engine change when leaving the level engine for a menu or level-end screen.

If several requests can happen during one tick, inspect the exact order: `_nextState` is a single pointer, and `switchState` assigns it. The current implementation does not provide a queue of state changes.

## Inner boss-staging machine

`ActionPlane` has a separate `LevelState` enum:

```text
Playing
  -> BossStager_Start
  -> BossStager_BossTalk
  -> BossStager_ClawTalk
  -> BossStager_BossName
  -> BossStager_Waiting
  -> Playing
```

The transition begins when the player uses a boss warp. `WrapCloseState` closes the screen first, then `ActionPlane::playerEnterToBoss` removes ordinary level threats/objects and transfers `_bossObjects` into the active `_objects` list. It selects boss music and sets the action plane's state to `BossStager_Start`. During non-`Playing` action-plane states, `ActionPlane::Logic` runs `bossStagerLogic` and returns without doing ordinary object updates.

The boss staging steps position the boss and player, play the level's enemy and Claw dialogue WAVs with delays based on their durations, show a one-time boss-name animation while playing the defeat sound, then remove that animation and resume `Playing`. The boss intro's stage logic is an enum/switch rather than `ClawLevelEngineState` objects. In `_DEBUG`, `BossStager_Start` skips directly to `Playing`, so debug behavior does not show the normal intro sequence.

## Update and camera order during play

`PlayState::Logic` first calls `BaseEngine::Logic`, which updates its timer list and the registered planes/HUD. The plane elements are kept in `_elementsList`. The action plane updates camera position while processing its gameplay objects; after base logic returns, `PlayState` copies the resulting action-plane position to all planes. On draw, base elements render first, then the active level state's overlay draw runs.

The action plane follows its own order: when playing, update shake time and camera position; sort `_objects` by `logicZ`; for each eligible object apply on-screen and delay checks, call virtual `Logic`, perform selected tile-collision checks and special interactions, then process `removeObject`. Finally sort by `drawZ` and call shared animation/audio logic. These details matter when changing an object's Z values, creating another object during `Logic`, or expecting a state transition to stop the current tick immediately.

## Relevant files

- `LevelEngine/ClawLevelEngine.cpp` and `.h`: construction, engine-level state pointer, input, camera/planes, and deferred state switching.
- `LevelEngine/ClawLevelEngineState.cpp` and `.h`: outer death/warp/game-over transitions.
- `LevelEngine/ActionPlane.cpp` and `.h`: main-plane object updates, boss state, camera, and boss-area transfer.
- `LevelEngine/GlobalObjects.cpp`: shared player/physics/action-plane service access.
- `ScreenEngines/LevelEndEngine/LevelEndEngine.*` and `LevelEndEngineState.*`: score-screen state transitions after the level engine ends.
- `ScreenEngines/MenuEngine/MenuEngine.*`: menu destination and menu item presentation state.
