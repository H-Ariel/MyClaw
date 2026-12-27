# Level objects: construction, polymorphism, and ownership

This guide describes the current path from a WWD object record to a live gameplay object, including the distinction between the owning object list and category indexes. The key implementation files are `LevelPlane.cpp`, `ActionPlane.cpp`, `LevelObjectsFactory.cpp`, `Objects/BasePlaneObject.h`, `Enemies/BaseEnemy.h`, and `GlobalObjects.cpp`.

## 1. WWD records become runtime objects

`ClawLevelEngine` loads a `WapWwd` from `AssetsManager::loadLevel`. It creates an `ActionPlane` for the WWD plane marked as the main plane and a regular `LevelPlane` for the other planes. Each plane is initialized.

The order inside `ActionPlane::init` is significant:

1. Calculate the map's pixel dimensions.
2. Construct `PhysicsManager` from the main plane's tile map and the WWD tile descriptions. Enemies and other objects may query this physics service during construction.
3. Initialize the shared cheats manager if one does not already exist.
4. Create or prepare the shared `Player` before loading WWD objects. Some objects rely on the player/global state being ready.
5. Call `LevelPlane::init`, which loads tile images, iterates the WWD object records, invokes `updateObject` and virtual `addObject`, then clears that plane's parsed object-record vector.
6. Join compatible neighboring conveyor belts, apply loaded checkpoint data, and append the player pointer to the action plane's active object vector.

The base `LevelPlane::addObject` is empty. The main plane's override, `ActionPlane::addObject`, performs object creation and registration. Therefore, a WWD object's behavior depends on which plane it belongs to; do not assume every visual tile plane creates gameplay objects.

Before calling the factory, `LevelPlane::updateObject` applies a few WWD-data adjustments for specific logic values (for example conveyor-belt movement rectangles and selected image-set/damage corrections). A new object's raw level data may therefore have been normalized before its constructor receives it.

## 2. Factory mapping and two-part registration

`LevelObjectsFactory::createObject(const WwdObject&)` is a string-to-class factory. It checks `obj.logic` and returns a newly allocated concrete type, typically via `DBG_NEW`. Examples include:

- `"Officer"` -> `Officer`
- `"Rat"` -> `Rat`
- `"FloorSpike..."` -> `FloorSpike`
- `"TreasurePowerup"` and similar logic -> `Item::getItem(...)`
- logic ending in `"Elevator"` -> `Elevator::create(...)`
- `"Raux"` -> `LeRauxe`

The factory returning a pointer does not by itself make the object part of the level. `ActionPlane::addObject` classifies the record's logic and registers the object in `_objects`, `_bossObjects`, or both a runtime category index and its sole owner, `_ownedObjects`. For example, an enemy is added to `_objects` and `_enemies`; a powder keg goes to `_objects` and `_powderKegs`; a boss is staged in `_bossObjects` and assigned to `_boss`, but is not yet in the normal update list.

When adding a WWD-driven class:

1. Add the header and source to the explicit `MyClaw.vcxproj` lists.
2. Add the correct `obj.logic` mapping in `LevelObjectsFactory::createObject`.
3. Add matching logic classification in `ActionPlane::addObject`. Decide whether it belongs in the active list, boss staging list, and which category lists need to index it.
4. Check whether it needs per-record normalization in `LevelPlane::updateObject`.
5. Check the `ActionPlane::Logic` dispatch path: collision, special handling, spawning, and category cleanup are based on runtime type checks.
6. Test both startup construction from WWD and removal/respawn/level teardown paths, as appropriate.

The factory and registration conditions intentionally use the WWD logic string rather than a single shared type registry. Keep the two branches consistent. A pointer that is constructed but not registered does not participate in update/draw and may not be owned for cleanup.

In Debug builds, `LevelObjectsFactory.cpp` defines `NO_ENEMIES` and `NO_OBSTACLES`; the corresponding guarded factory branches are disabled. This affects development behavior and should be considered when validating a newly added enemy or obstacle.

## 3. Inheritance and virtual dispatch

The common base is `GameEngine::UIBaseElement`, which provides a position and virtual `Logic`, `Draw`, and `GetRect` methods. The gameplay hierarchy extends it:

```text
UIBaseElement
\-- BasePlaneObject                 # abstract gameplay object; requires Logic
    |-- BaseStaticPlaneObject       # fixed rectangle; default no-op Logic
    |   |-- BaseDamageObject        # adds damage query contract
    |   \-- BaseSoundObject         # invisible sound region
    \-- BaseDynamicPlaneObject     # velocity and default collision reactions
        |-- BaseCharacter          # animated character contract and health
        |   |-- Player
        |   \-- BaseEnemy
        |       \-- BaseBoss
        |-- Projectile
        |-- Item                   # Warp derives from Item
        |-- PowderKeg
        \-- Elevator
```

This is the principal shape of the hierarchy; many concrete classes have additional intermediate bases or derive directly from other gameplay classes. Check the class declaration in the relevant header before changing a base contract.

`BasePlaneObject` carries common level-object state: the current animation, mirrored/visible/inverted draw flags, WWD `logicZ` and `drawZ`, off-screen update policy, delayed-update countdown, and `removeObject` request. It also provides default reset/easy-mode hooks, drawing through `_ani`, and timer registration.

`BaseStaticPlaneObject` supplies a stable object rectangle and a no-op `Logic`; static subclasses override logic only when they have time-driven behavior. `BaseDynamicPlaneObject` adds `speed` and default falling/wall/death collision reactions. `BaseCharacter` is a stricter abstract contract for animated actors: it adds attack rectangles, hurt checking, health, character animations, and state-query methods. `BaseEnemy` supplies common patrol/attack/hurt/death behavior and extension hooks such as `PreLogic`, `PostLogic`, `makeAttack`, and `checkForHurts`; individual enemies override those hooks or replace behavior. `Player` is another `BaseCharacter` specialization, with player input, inventory, weapons, ladders, powerups, damage, and death/level-completion behavior.

Polymorphism is used when the active list stores a `BasePlaneObject*` but code calls virtual methods such as `obj->Logic(elapsedTime)`, `obj->Draw()`, `obj->GetRect()`, `obj->canUpdateOffScreen()`, or collision response methods. C++ dispatch selects the concrete class implementation. Examples:

- `BaseEnemy::Logic` handles shared patrol and attack flow while a particular enemy can customize `PreLogic`, `PostLogic`, or attack behavior.
- `Player::Logic` implements the player update loop, while its overridden collision methods handle player-specific responses.
- `QuadTree` accepts a `BaseDynamicPlaneObject*` and calls virtual `whenTouchDeath`, `bounceTop`, and movement-stop methods to let different actors respond differently to the same tile collision.

The code also uses `dynamic_cast`/`isinstance<T>` to branch on concrete capabilities (for example, enemies, projectiles, crates, warps, or stacked crates). It is therefore a mix of virtual dispatch and explicit type classification, not a pure interface-only design. Avoid replacing a type check with an assumption that all classes in one branch share an unrelated behavior.

## 4. Player input, enemy behavior, and combat

`InputController` translates Win32 key events into player input flags or player actions. It rejects many inputs while the player is in a death animation, using a weapon, or frozen, and checks contextual restrictions for ladders, ropes, and raised kegs. It does not move the character itself; `Player::Logic` consumes the flags on a gameplay tick.

The player update is an animation/state-driven routine, not a single movement call. It handles cheats and timers, non-interruptible/squeezed/frozen/damage states, derives whether walking/climbing/ducking/attacking is allowed, updates horizontal and vertical speeds, handles ladder and platform relationships, changes position, selects an animation, and recalculates the player and attack rectangles. Movement uses pixels per millisecond and elapsed milliseconds. `ActionPlane::Logic` then asks `PhysicsManager` to resolve the player's tile overlap. Weapon attacks create projectile objects through `GO::addObjectToActionPlane`; close-range attacks use the player's attack rectangle.

`BaseEnemy::Logic` supplies shared behavior around enemy-specific hooks. `PreLogic` advances an in-progress hurt animation or checks incoming attacks and selects a hit response; otherwise the enemy can patrol within `_minX`/`_maxX`, fall under gravity, choose an attack based on player distance/facing and available attack animations, then run `PostLogic` to position and advance its animation. Enemy-specific classes customize hooks and attacks. A killed enemy marks itself for removal; its destructor may spawn its configured drops and a death animation/effect via the global object-spawn path.

Entity combat is handled separately from the tile `QuadTree`. `Player::checkForHurts` checks enemy attack rectangles and relevant projectile types, while `BaseEnemy::checkForHurts` checks Claw's attack rectangle, Claw projectiles, and powder kegs. They use the category vectors on `ActionPlane` to find candidates and compare attack rectangles against character rectangles. Damage cooldowns, invincibility, attack-animation state, and duplicate attack-rectangle checks affect whether a hit is applied. When changing combat, inspect both sides of the interaction and the category registration/removal path; a new entity can be rendered and updated but still be absent from combat queries if its pointer is not indexed.

## 5. Active list, category indexes, and update/draw order

`ActionPlane::_objects` is the main list traversed for gameplay logic and rendering. `ActionPlane::Logic` sorts it by `logicZ` before updates and by `drawZ` afterward. `LevelPlane::Draw` uses that draw-sorted order to draw objects on either side of the plane's tile layer according to the WWD plane's `coordZ`.

`_ownedObjects` is the sole owner of constructed and runtime-spawned objects. `_objects`, `_bossObjects`, and the category vectors (`_enemies`, `_projectiles`, `_powderKegs`, `_damageObjects`) are non-owning indexes. If adding a category object, register and remove it consistently in all relevant indexes. `ActionPlane::Logic` checks `removeObject`, removes the active and category references, then destroys the instance through its owner. `Stalactite` has a special case: it is a projectile by inheritance, but can be restored rather than deleted, so its removal flag is cleared and normal deletion is skipped.

Bosses and their auxiliary pieces are stored in `_bossObjects` before the boss encounter. `playerEnterToBoss` marks regular enemies, projectiles, kegs, and damage objects for removal, removes earlier level objects, then transfers the staged boss objects into `_objects` and fills relevant category indexes. `_bossObjects` is cleared after the transfer. When editing this path, account for pointers that are temporarily in the boss staging vector but later move into the active list.

## 6. Spawning during play and ownership

Game objects create other objects through `GO::addObjectToActionPlane`, implemented in `GlobalObjects.cpp`. It forwards to `ClawLevelEngine::getActionPlane()->addPlaneObject`. `addPlaneObject` appends to `_objects` and adds selected category indexes based on runtime type, including `Projectile` and `BaseEnemy`. This path is used for projectiles, item drops, death animations, effects, and other objects created after level initialization. It does not go through the WWD string factory or `ActionPlane::addObject`; if a spawned type needs another category (such as damage objects or kegs), verify whether `addPlaneObject` registers it or whether a targeted extension is necessary.

`ActionPlane` owns its level objects in `_ownedObjects` with `unique_ptr`. Runtime-created objects and crate-dropped items enter that same owner collection; staging, active, and category vectors only refer to them. Teardown clears these views and then releases the owned objects. The player remains an exception: `GlobalObjects::player` holds a `shared_ptr`, while the action plane stores `player.get()` in `_objects` only for update/draw and removes that reference without destroying the player.

The active logic loop can append objects as entities spawn them. It iterates against the vector's current size, so appended objects can become eligible for processing later in that same tick depending on when they are appended. Do not insert into the middle of `_objects` during logic: object destruction may spawn more objects, and these are appended after the removed view entry has been erased. New objects requested while the plane itself is being destroyed are discarded to prevent repopulating a tearing-down owner.

Timers created by gameplay objects are commonly registered through `BasePlaneObject::addTimer` -> `GO::addTimer` -> `ClawLevelEngine::addTimer` -> `BaseEngine::_timers`. `BaseEngine::Logic` updates and removes finished timers. This is a separate lifetime path from object-owned `Timer` members; understand which kind is used before changing callback lifetime or object teardown.

## 7. Off-screen and delayed updates

Before calling an object's `Logic`, `ActionPlane::Logic` skips objects outside the camera bounds unless `canUpdateOffScreen()` is true. Objects can also delay their update with `Delay(ms)`; the action plane decreases the delay and skips normal logic until it expires. These choices affect simulation correctness: entities that must keep time or movement while off-screen need the appropriate policy, while freezing distant actors can save work.

## Code entry points

- `LevelPlane::init`, `LevelPlane::updateObject`, and `LevelPlane::addObject`: parse-to-runtime plane setup.
- `LevelObjectsFactory::createObject`: WWD logic string -> concrete instance.
- `ActionPlane::addObject`: initial owner/category registration.
- `ActionPlane::addPlaneObject`: runtime spawn registration.
- `ActionPlane::Logic`: update culling, category-specific work, removal/deletion, and draw ordering.
- `ActionPlane::~ActionPlane`: player exception and remaining raw-pointer cleanup.
- `GlobalObjects`: global access and object/timer routing.
