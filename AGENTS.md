# Agent guidance

## Project

MyClaw is a Windows C++20 recreation of the 1997 Captain Claw game. The Visual Studio solution is `MyClaw.sln` and contains five projects:

- `Framework`: shared utilities, buffers, and containers.
- `RezParser`: readers for REZ archives and game formats such as ANI, PID, PCX, WWD, and XMI; depends on `Framework`.
- `GameEngine`: windowing, Direct2D rendering, audio, UI, and the base application/engine loop; depends on `Framework`.
- `MyClaw`: the game executable, built on `GameEngine` and `RezParser`. `LevelEngine` contains level planes, objects, physics, enemies, and player behavior; `ScreenEngines` contains menus and other screens; `AssetsManagers` loads game resources.
- `ExtractRez`: a console utility that uses `RezParser` to extract/convert archive content.

The projects use explicit source/header lists in their `.vcxproj` files. Add new `.cpp` and header files to the appropriate project; also update its `.vcxproj.filters` when that file exists.

For architecture and data-flow details spanning multiple projects, see [`docs/README.md`](docs/README.md). Project-specific deep dives are linked from the relevant project README.

## Build and validation

Build from a Visual Studio Developer Command Prompt (or another environment with MSBuild and the configured C++ toolsets):

```powershell
msbuild .\MyClaw.sln /m /p:Configuration=Debug /p:Platform=x64
msbuild .\MyClaw.sln /m /p:Configuration=Release /p:Platform=x64
```

The solution also defines Win32 configurations. Project files target the Windows 10 SDK and C++20; `Framework` and `ExtractRez` specify toolset `v143`, while `GameEngine`, `RezParser`, and `MyClaw` specify `v145`. Install the matching Visual C++ toolsets before building. Outputs go under `bin\<Configuration>-<Platform>\`.

There is no test project in the solution. A successful solution build is the available automated check; gameplay or extraction checks require the original game data. Both the game and `ExtractRez` open `.\Assets\CLAW.REZ` relative to the process working directory. `.rez` files are ignored by Git; do not add game archives or extracted copyrighted assets to commits.

## Change conventions

- Follow the existing C++ style: `#pragma once`, PascalCase type names, lower camel case methods, and project-root-style includes such as `#include "Framework/Buffer.h"`. Private members commonly use a leading underscore; retain the local class's established naming.
- Keep module responsibilities intact: parsing belongs in `RezParser`, reusable platform/UI/audio facilities in `GameEngine` or `Framework`, game-specific behavior in `MyClaw`, and archive extraction in `ExtractRez`.
- Preserve existing ownership and lifetime conventions when changing engine/game objects. The codebase mixes `shared_ptr` with raw pointers, so check the owning class and teardown path before changing object lifetimes.
- `MyClaw/LevelEngine/ClawLevelEngine.cpp` contains `_DEBUG`-only player-position overrides used during development; account for them when validating level-start behavior.
- `README.md` has general contribution guidance; the solution contains no test project or test command. Keep changes focused and validate with the solution build plus a relevant manual check when game assets are available.
