# MyClaw

`MyClaw` is the Windows game executable: a modern C++ implementation of the 1997 Captain Claw 2D platformer. It combines the reusable `GameEngine` layer with parsed game assets from `RezParser`.

## Files and source map

```text
MyClaw/
|-- MyClaw.vcxproj                   # executable and explicit source/header lists
|-- main.cpp                         # application entry point and top-level exception handling
|-- GameMainApp.h / GameMainApp.cpp  # game application setup and initial engine
|-- SavedDataManager.h / .cpp       # saved game/settings data
|-- AssetsManagers/
|   |-- AssetsManager.h / .cpp      # REZ archive, image, animation, level, and audio loading
|   |-- AnimationsManager.h / .cpp
|   \-- PathManager.h / .cpp        # maps game asset names to archive paths
|-- LevelEngine/
|   |-- ClawLevelEngine.h / .cpp    # level lifetime, camera, input, and outer level states
|   |-- ClawLevelEngineState.h / .cpp
|   |-- ActionPlane.h / .cpp        # active objects, level logic, boss staging, and object lists
|   |-- LevelPlane.h / .cpp         # tile planes and base plane behavior
|   |-- LevelObjectsFactory.h / .cpp
|   |-- GlobalObjects.h / .cpp      # GO access to player, physics, and active level
|   |-- InputController, LevelHUD, CheatsManager
|   |-- Enemies/                    # BaseEnemy, enemy types, and Bosses/
|   |-- Objects/                    # BasePlaneObject and world/gameplay objects
|   |   |-- Player/
|   |   |-- Projectiles/
|   |   |-- Cannons/
|   |   \-- Elevators/
|   \-- Physics/                    # PhysicsManager and QuadTree
\-- ScreenEngines/
    |-- ScreenEngine, OpeningScreenEngine, LevelLoadingEngine, CreditsEngine
    |-- MenuEngine/
    \-- LevelEndEngine/
```

The tree calls out the main files and folders; enemy and object subfolders contain many individual class files. This is a Visual Studio C++ project with explicit source/header lists: when adding `.cpp` or header files, add them to `MyClaw.vcxproj`. There is no `MyClaw.vcxproj.filters` in this project.

## Runtime at a glance

1. `main.cpp` constructs `GameMainApp`, then calls `init()` and `run()`. The app and frame loop are implemented in `GameEngine`.
2. `GameMainApp` selects the starting screen/engine. Menus and screens derive from the reusable engine base.
3. When a level starts, `ClawLevelEngine` loads WWD data through `AssetsManager`, creates a `LevelPlane` for each WWD plane and an `ActionPlane` for the main plane, then initializes them.
4. The `ActionPlane` builds collision data from the main plane's tile map, prepares the player and global level services, and converts its WWD object records into runtime objects.
5. On each gameplay tick, `ClawLevelEngine` delegates to its current level state. In normal play, `PlayState` updates the base engine, level planes, and level completion/death transitions. `ActionPlane` updates active objects and requests tile collision resolution.

For subsystem-specific behavior, start with:

- [Object construction, inheritance, and lifetime](docs/level-objects.md)
- [Level lifecycle and state machines](docs/level-lifecycle-and-states.md)
- [Tile physics and QuadTree](docs/physics-and-quadtree.md)

For cross-project flows, see the repository's [developer documentation index](../docs/README.md), especially [asset loading](../docs/assets-and-audio-pipeline.md), [WWD data flow](../docs/wwd-level-data-flow.md), [screens and saves](../docs/application-screens-and-saves.md), and the [gameplay content walkthrough](../docs/adding-gameplay-content.md).

## Object model, polymorphism, and lists

All drawable level/game objects inherit from `UIBaseElement` directly or through `BasePlaneObject`. The gameplay hierarchy distinguishes static objects, moving objects, characters, enemies, and specialized roles such as projectiles or damage objects. `LevelObjectsFactory` maps the WWD `logic` string to a concrete C++ class. Virtual `Logic`, `Draw`, `GetRect`, and collision-response methods provide runtime polymorphism; `ActionPlane` maintains category lists for systems that need efficient access to enemies, projectiles, kegs, or damage objects.

Object construction and registration are related but separate operations: the factory constructs the type and supplies its category, and `ActionPlane::addObject` registers it in the active or boss-staging views. Runtime-created projectiles/effects use `GO::addObjectToActionPlane`, which routes to `ActionPlane::addPlaneObject`. `ActionPlane` owns constructed/runtime-created objects with `unique_ptr`; active, boss-staging, and category vectors are non-owning indexes. The player is the exception: it is held by `shared_ptr` in `GlobalObjects` and referenced by a raw pointer in the action-plane vector. Follow the detailed guide before changing ownership or removal behavior.

## Level states and physics

There are two distinct state mechanisms in the level code. `ClawLevelEngineState` handles player death, warp transitions, game over, and ordinary play at the level-engine boundary. `ActionPlane::LevelState` handles the boss introduction while keeping its object plane alive. Do not conflate these state machines.

`PhysicsManager` owns a `QuadTree` built from the main plane's tile map and tile descriptions. The tree prunes collision queries to relevant regions and uses leaf rectangles to resolve solid, ground, climb, and death tile attributes. Dynamic entities provide the appropriate reaction through virtual methods. It also provides terrain-based enemy patrol bounds. Details and implementation limitations are in the [physics guide](docs/physics-and-quadtree.md).

## Assets and validation

`AssetsManager` opens `.\Assets\CLAW.REZ` relative to the process working directory and uses `RezParser` to load levels and resources. The Visual Studio debugger working directory for `MyClaw` is set to the solution directory, so place the `Assets` folder beside `MyClaw.sln`. When launching the executable outside Visual Studio, set its working directory to that same solution directory. The original archive is not included in the repository. Gameplay validation therefore needs a compatible archive at that path. `.rez` files are ignored by Git; do not commit game archives or extracted copyrighted assets.

The solution targets C++20 and the Windows 10 SDK. `MyClaw` uses Visual C++ toolset `v145`; see the root [`AGENTS.md`](../AGENTS.md) for solution build commands and the other projects' toolset requirements. There is no automated test project; use a solution build plus manual gameplay checks when the assets and matching toolchain are available.

In `_DEBUG`, `ClawLevelEngine.cpp` contains hard-coded player-position overrides for several levels, and `LevelObjectsFactory.cpp` defines `NO_ENEMIES` and `NO_OBSTACLES`. Account for these development behaviors when interpreting debug gameplay or testing object creation.
