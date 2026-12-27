# Tile physics and QuadTree

The level physics subsystem queries the main WWD plane's tile map. `PhysicsManager` is a small facade around `QuadTree`; the tree stores collision rectangles derived from WWD tile descriptions and resolves a moving object's overlap with those rectangles. This is tile/map collision, not a general broad-phase for collisions between every pair of runtime objects.

Implementation: `LevelEngine/Physics/PhysicsManager.h/.cpp`, `QuadTree.h/.cpp`, `LevelEngine/Objects/BasePlaneObject.h/.cpp`, and the WWD tile data in `RezParser/WwdFile.h`.

## Build-time data flow

During `ActionPlane::init`, after the main plane's WWD map is loaded, it constructs:

```cpp
make_shared<PhysicsManager>(_wwdPlane->tiles, _wwd->tileDescriptions)
```

`PhysicsManager` constructs the `QuadTree` from those inputs. The tree root bounds cover the tile map in pixel coordinates: map width and height multiplied by `TILE_SIZE`. It recursively splits into four quadrants until `MAX_TREE_DEPTH` (currently 3). Empty subtrees are deleted, so traversal only descends into regions containing collision rectangles.

At leaf nodes, the tree visits the tile indices covered by the node bounds:

- Empty map entries produce a clear/default tile description.
- A `TileType_Single` tile contributes one full-tile rectangle with its inside attribute.
- A `TileType_Double` tile is split into nine rectangles. The center rectangle uses the tile's inside attribute and the surrounding pieces use its outside attribute, representing the non-rectangular collision shape encoded by the tile description.
- `addRect` ignores clear attributes and zero-width/zero-height rectangles.
- Adjacent rectangles with the same attribute are merged horizontally and then vertically when their edges align within `COLLISION_THRESHOLD`.

Each leaf keeps its rectangle list and references to the original tile map and tile descriptions. Those references must remain valid while the tree is queried; the action plane's WWD data lifetime provides that backing storage.

## Collision query and response

`PhysicsManager::checkCollides(obj)` delegates to `QuadTree::checkCollides`, which calculates `obj->GetRect()` once and passes it through the recursive search. At each internal node, the query checks which child bounds intersect the object's rectangle and recurses only into those children. At leaves it tests the object rectangle against each stored tile-attribute rectangle.

For overlapping tiles:

- **Solid**: accumulate penetration details for the object/tile intersection.
- **Ground**: treat the tile as a landing surface only if the object is falling or the player is climbing, and the overlap is a small bottom-edge contact.
- **Climb**: only `Player` receives ladder behavior. The code checks neighboring map cells to detect a ladder top even when the ladder spans a tree boundary; it updates the player's ladder flags and, while climbing, centers its X position on the ladder. A ladder top can act as ground.
- **Death**: call the object's virtual `whenTouchDeath()` method.

After checking all intersecting rectangles, the leaf combines the collision penetrations and calls the moving object's virtual responses: `bounceTop`, `stopFalling`, `stopMovingLeft`, and `stopMovingRight`. `BaseDynamicPlaneObject` supplies default velocity/position adjustments; `Player` and specialized dynamic objects can override them. This is one of the primary places where a base pointer provides polymorphic behavior.

## Who is queried and when

In the current action-plane update path, `ActionPlane::Logic` calls the object's virtual `Logic` first, then performs tile collision checks for the player and selected dynamic categories: base enemies, projectiles, un-exploded powder kegs, falling items, and `GabrielRedTailPirate`. The player is skipped while in a death animation. The code does not perform this general terrain collision call for every `BasePlaneObject`; if adding a new dynamic object, determine whether it belongs in that dispatch condition.

`PhysicsManager` also defines `moveX`, `moveY`, and `move` helpers that apply displacement and then check collisions (with a vertical speed cap in `moveY`). The implementation comments say these helpers are not yet used for normal player movement, and current callers found in the level code use `checkCollides` directly after object logic. Do not assume motion is centrally integrated by `PhysicsManager` when changing player/enemy update order.

## Enemy patrol bounds

`getEnemyRange` uses the same tree and tile rectangles to estimate a walkable horizontal patrol range around an enemy position. Recursive search considers quadrants intersecting a small region around the enemy; leaf checks look for solid/ground rectangles under an enemy probe, inset the candidate range from its edges, and optionally clamp it to WWD-provided min/max limits. If no qualifying ground is found, the leaf falls back to a narrow range around the enemy. `BaseEnemy` uses this during construction for most non-static enemies; Seagull and Fish are exceptions, and the source also contains an enemy-specific range query in `HermitCrab`.

## Boundaries and cautions

- The tree is constructed from one plane's static tile collision map. It is not updated when runtime objects move or are destroyed.
- Runtime-to-runtime interactions (player attacks, enemy hits, pickups, moving platforms, and similar behaviors) are handled by object/gameplay logic, not by inserting every entity into this quadtree.
- `QuadTree` casts the colliding object to `Player` for ladder behavior; it does not read `GlobalObjects` or a global player pointer. Keep this explicit while the player is the only climb-capable entity; if other characters gain climbing, introduce a shared character-level contract then.
- Rectangle edges and tile dimensions are format/gameplay-sensitive. Preserve the existing conventions when changing tile partitioning or collision aggregation.
- Query bounds index directly into the tile map when checking ladder tops. Map-edge and tile-data assumptions should be considered before changing traversal boundaries.

## Main code entry points

- `ActionPlane::init`: constructs the manager only after the WWD tile data is available.
- `PhysicsManager::checkCollides`: forwards dynamic-object collision to the tree.
- `QuadTree::QuadTreeNode::buildTree`: recursively partitions and creates merged leaf collision rectangles.
- `QuadTree::QuadTreeNode::checkCollides`: prunes by quadrant, classifies tile overlaps, and dispatches response methods.
- `QuadTree::QuadTreeNode::getEnemyRange`: derives patrol limits from nearby ground/solid rectangles.
- `BaseDynamicPlaneObject` and its subclasses: define movement state and collision response.
