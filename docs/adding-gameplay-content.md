# Adding gameplay content

This checklist is for content represented by a WWD `logic` record and implemented as a gameplay object. It follows the current two-stage registration design: `LevelObjectsFactory` chooses a concrete C++ class, then `ActionPlane` decides how that instance is stored and indexed. Read [`MyClaw/docs/level-objects.md`](../MyClaw/docs/level-objects.md) for the object hierarchy and ownership details before making changes.

## 1. Identify the data contract

Find an example WWD record for the intended content and note its exact `logic` string, image set, animation, coordinates, Z value, and fields consumed by similar classes. Search the runtime for that logic string and inspect `WwdObject` fields in `RezParser/WwdFile.h`. There is no separate runtime schema or automatic reflection: the class/factory code is the effective contract.

If you are changing an existing class, trace its WWD record through:

```text
WapWwd parser -> LevelPlane::updateObject -> LevelObjectsFactory::createObject
             -> ActionPlane::addObject -> ActionPlane::_objects / category lists
             -> ActionPlane::Logic -> draw / collision / cleanup
```

For new WWD fields or parser behavior, also read [`wwd-level-data-flow.md`](wwd-level-data-flow.md).

## 2. Choose the appropriate base and behavior

Start with the narrowest suitable existing base:

- `BaseStaticPlaneObject` for a fixed rectangle/position, optionally with a time-driven `Logic`.
- `BaseDynamicPlaneObject` for a moving entity with velocity and tile-collision response.
- `BaseDamageObject` for a static hazard queried through the damage-object list.
- `BaseCharacter` when health, animation, attack rectangles, and character hurt behavior are required.
- `BaseEnemy` for shared patrol/attack/hurt/drop behavior; derive an enemy class and override its hooks or attack implementation as needed.
- `Projectile`, `Item`, `PowderKeg`, or another gameplay class when it already provides the relevant lifecycle and shared behavior.

Check which methods are pure virtual in the chosen base, what `GetRect()` means (animation bounds vs fixed collision rect), whether the class needs an attack rectangle, and whether its base already responds to collision. Keep game behavior in `MyClaw`; reusable platform/rendering work belongs in `GameEngine`, and binary format parsing belongs in `RezParser`.

## 3. Add source files to the project

Add the implementation/header to the correct directory and explicitly list them in `MyClaw/MyClaw.vcxproj`. This project does not currently have a `.vcxproj.filters` file. Follow neighboring class naming and include conventions (`#pragma once`, PascalCase types, lower camel case methods, project-root-relative includes).

Use the existing asset APIs rather than reading the archive directly from an object. For images/animations, resolve paths through `PathManager` and load through `AssetsManager`. Use `_ani` and the base drawing helpers where appropriate. Check whether animation logic is advanced by the `AssetsManager::callLogics` tick or by the object itself.

## 4. Register a WWD-created object in both places

If the object is created from WWD:

1. Add its exact WWD logic mapping to `LevelObjectsFactory::createObject`.
2. Add the same logic to `ActionPlane::addObject`.
3. Put it in `_objects` so it receives update/draw and is deleted by the action plane, or in `_bossObjects` if it is intentionally staged for the boss encounter.
4. Add it to the relevant non-owning category indexes (`_enemies`, `_projectiles`, `_powderKegs`, `_damageObjects`) so systems that query those categories can find it.
5. Update category removal and any type-specific processing in `ActionPlane::Logic`.

Factory construction and list registration are separate. A factory return without matching action-plane classification will not automatically enter the gameplay loop or gain the expected cleanup. Debug builds also compile out the factory branches guarded by `NO_ENEMIES` and `NO_OBSTACLES`.

If the object is created at runtime rather than from WWD, use `GO::addObjectToActionPlane` / `ActionPlane::addPlaneObject` rather than calling the factory. Confirm that `addPlaneObject` indexes every special category your class needs; its current automatic indexes cover `Projectile` and `BaseEnemy`, not every category.

## 5. Define collision, combat, and lifecycle

- Decide whether the object needs tile collision. `ActionPlane::Logic` checks only selected dynamic types; the presence of a `BaseDynamicPlaneObject` base alone does not guarantee that it is checked.
- Decide whether it interacts with player/enemy attacks. Combat uses attack rectangles and `ActionPlane` category vectors, not the tile QuadTree. Update both sides of the interaction if required.
- Set an appropriate off-screen policy with the base constructor argument and consider `Delay` only when pausing the object's simulation is correct.
- Set `removeObject` to request removal; do not `delete this` or erase owned pointers in object logic. The active action-plane loop performs category cleanup and deletion.
- If an object's destructor creates drops/effects, understand that removal invokes the destructor during action-plane iteration. New objects must be appended through the global add path; avoid inserting into the middle of `_objects`.
- Register delayed callbacks/timers using the same lifecycle pattern as comparable classes. Ensure callback targets remain alive until the timer fires.
- Consider reset after death, easy-mode hooks, boss-area cleanup, and level teardown as part of the class's lifecycle, not only its normal update.

## 6. Validate with the actual content

Build the solution using the commands in [`AGENTS.md`](../AGENTS.md). There is no automated gameplay test project. With original assets available, validate at least:

- The WWD record resolves to the intended concrete class and appears in the correct plane/Z order.
- It updates when expected, including at the camera edge and off-screen.
- Tile collision and entity combat work independently where applicable.
- Removal clears every category index and releases the active pointer exactly once.
- Drops/effects spawned during removal are updated, rendered, and cleaned up.
- Death/reset, checkpoint reload, and boss warp paths behave correctly if the class participates in those flows.

The game opens `.\Assets\CLAW.REZ` relative to its working directory. Do not commit the archive or extracted copyrighted assets. Use Debug carefully: the factory disables ordinary enemies/obstacles, level startup has player-position overrides, and game audio is suppressed.
