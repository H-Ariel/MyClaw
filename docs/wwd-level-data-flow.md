# WWD data to a playable level

WWD is the level/world format connecting the archive parser, asset resolver, game objects, rendering, and tile physics. The parser defines the data structures; the game code decides what those records mean at runtime.

## Parsing the file

`AssetsManager::loadLevel(n)` opens `LEVEL<n>/WORLDS/WORLD.WWD` from the REZ archive and constructs `WapWwd` with the level number. In `RezParser/WwdFile.cpp`, the reader:

- Requires the supported WWD header signature/size (`EXPECTED_HEADER_SIZE` is 1524) and the compressed-main-block flag.
- Reads level metadata, start coordinates, palette/image directories, four image-set/prefix pairs, plane count, and offsets.
- Decompresses the main payload with the local `mz_uncompress` implementation.
- Uses the stored offsets to read each plane's metadata, tile map, image sets, and object records, then reads tile descriptions from their offset.
- Converts negative tile IDs to `EMPTY_TILE`; planes carry flags, dimensions, parallax percentages, fill color, Z coordinate, tile arrays, image-set names, and object arrays.
- Sorts planes by `coordZ` when the WWD `UseZCoords` flag is present.

`WapWwd`, `WwdPlane`, `WwdObject`, and `WwdTileDescription` are declared in `RezParser/WwdFile.h`. `WwdObject` contains the fields read from disk (including coordinates/Z, logic/name/image-set/animation strings, movement and attack rectangles, health/damage, flags, and user values). The parser preserves many fields generically; game classes interpret only the fields they use. Do not assume every WWD field has a global runtime meaning.

## Palette and prefix roots

After parsing the WWD, `AssetsManager::loadLevel` loads its `rezPalettePath` and calls `PathManager::setRoots` with the WWD's prefix/image-set pairs. These roots let later asset requests resolve short object image-set names to archive image and animation directories. The manager also applies the level palette's first plane fill color and loads level audio/music. Thus, initialize a level through `AssetsManager::loadLevel`; directly constructing a `WapWwd` does not perform those game-facing setup tasks.

## Planes, tiles, and parallax

`ClawLevelEngine` makes an `ActionPlane` from the plane with `WwdPlaneFlags_MainPlane`; other planes are ordinary `LevelPlane` instances. The `ActionPlane` is both the main tile plane and the runtime host for gameplay objects.

`LevelPlane::init` loads tile images using the plane's first image set and builds the runtime tile lookup. `LevelPlane::Draw`:

- Computes the plane's camera displacement using `movementPercentX` and `movementPercentY`, producing parallax relative to the action plane.
- Computes visible tile rows/columns from camera bounds rather than drawing the full map.
- Uses `tiles[y][x]` to look up tile IDs and draws available images.
- Draws objects whose `drawZ` is below the plane's `coordZ`, draws the tile layer, then draws the rest of its objects.

The runtime `isVisible` flag can hide a plane, and the plane's X/Y wrapping flags extend its draw range and wrap tile indices by the plane's tile dimensions. `PlayState` applies the configured front-plane visibility. Tile collision is not inferred from the tile image: `WwdTileDescription` provides type and inside/outside attributes used by `QuadTree`.

## Tile descriptions and physics

Tile IDs index `WapWwd::tileDescriptions`. Each description defines a shape type and collision attributes such as clear, solid, ground, climb, or death. The main plane's tile map and these descriptions construct `PhysicsManager`/`QuadTree` before gameplay objects are created, because enemy constructors can query walkable patrol ranges.

`WapWwd::fixTilesDescription` also contains targeted corrections for levels 2, 5, 8, 11, and 14; level 8 changes a region of main-plane tile IDs. These adjustments are tied to the game logic and specific level content. See [physics and QuadTree](../MyClaw/docs/physics-and-quadtree.md) before changing collision behavior.

## WWD objects become C++ objects

Each plane's WWD object array is passed through `LevelPlane::init`, which invokes `updateObject` and virtual `addObject` for each record, catches project `Exception`s per record, and clears that parsed object array afterward. The base `LevelPlane::addObject` is empty; the `ActionPlane` override creates gameplay instances.

`LevelPlane::updateObject` performs a small number of game-specific record corrections before construction. `LevelObjectsFactory::createObject` maps `obj.logic` strings to concrete classes. `ActionPlane::addObject` then registers the returned object in the active object vector, a boss staging vector, and/or category indexes (enemy, projectile, keg, damage object). Runtime type inheritance supplies shared behavior, while the WWD logic string determines initial class selection and classification.

The object record's coordinates, Z, image set, animation, and tuning fields are input data, but constructor interpretation varies by class. A field such as `smarts`, `userValue1`, `minX`, or `attackRect` may be meaningful only to one family. To extend this mapping, follow [`adding-gameplay-content.md`](adding-gameplay-content.md) and [`MyClaw/docs/level-objects.md`](../MyClaw/docs/level-objects.md).

## REZ extraction and what JSON contains

`ExtractRez` can walk archive directories and serialize selected formats. Its current WWD conversion writes world metadata and plane tile/image-set/properties data to JSON, but the object serialization is explicitly left as a TODO in `ExtractRez/Source.cpp`. Therefore, its WWD JSON is not a complete record of the placed gameplay objects; inspect the original WWD or runtime `WapWwd` when debugging missing object placements.

## WWD investigation checklist

- Verify the level number and exact `LEVEL<n>/WORLDS/WORLD.WWD` path.
- Confirm the archive contains a WWD supported by this parser (signature and compressed flag).
- Check `startX`/`startY`, plane flags/order, tile dimensions, movement percentages, image sets, and `coordZ`.
- Inspect the object's exact `logic`, `imageSet`, `animation`, and relevant per-object fields before assuming a factory mismatch.
- Follow `updateObject`, factory creation, and `ActionPlane::addObject` separately; parsing, creation, and registration are different stages.
- For terrain issues, inspect tile IDs and descriptions plus level-specific corrections and quadtree behavior.
- Run with original assets; do not add the copyrighted REZ archive or extracted content to source control.
