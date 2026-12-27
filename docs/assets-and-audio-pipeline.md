# Asset loading, caching, and audio

The asset path crosses several projects. `RezParser` indexes archive files and parses their binary formats, `MyClaw` maps game-facing names to archive paths and constructs renderable assets, and `GameEngine` caches Direct2D images and plays audio. `ExtractRez` uses the parser independently to convert archive entries to files.

## Lifecycle and source of data

`GameMainApp` constructs after `BaseApp` has initialized the window and `AudioManager`. It then initializes `SavedDataManager` and `AssetsManager`. `AssetsManager` opens `.\Assets\CLAW.REZ` relative to the process working directory and keeps the `RezArchive` alive for later file reads. The archive is not bundled with the repository.

The asset manager also preloads shared background music, creates `AnimationsManager`, seeds the random generator, and applies saved sound/music volume settings. Callers use its static facade (`AssetsManager::loadImage`, `loadAnimation`, `playWavFile`, and related methods); the underlying state is held by one `AssetsManager` instance.

## From logical asset name to archive file

Level and object data frequently refer to short names or prefix-based names instead of complete archive paths. `AssetsManager::loadLevel` reads `LEVEL<n>/WORLDS/WORLD.WWD` and then:

1. Parses the WWD through `WapWwd`.
2. Loads the palette named by `wwd->rezPalettePath`.
3. Passes the WWD's four `prefix[]` / `imageSet[]` pairs to `PathManager::setRoots`.
4. Sets the window background from the first plane's palette fill color.
5. Preloads WAV entries from common `CLAW/SOUNDS`, `GAME/SOUNDS`, and level-specific sound directories.
6. Loads the level's XMI music after mapping its name through `PathManager`.

`PathManager` converts logical names into paths and caches results. It maps WWD prefixes into image-set roots, derives animation paths by replacing the image directory component with its animation counterpart, maps sound paths to `SOUNDS/*.WAV`, and maps music to `MUSIC/*.XMI`. Underscores in logical paths become directory separators. It also contains explicit compatibility corrections for known names in specific levels. Do not remove a one-off mapping as dead code without validating the corresponding archive content.

The archive reader fixes numbered PID/PCX names when building its index (for example, numbered source names resolve to three-digit frame names). `RezFile::getFullPath` returns the normalized path used by the rest of the asset system. Asset lookups must match the archive's actual directory/file names after this normalization.

## Images and palettes

`AssetsManager::loadImage` checks `WindowManager`'s image cache first. On a miss:

- `.PID` bytes are parsed by `WapPid` using the active `WapPal` palette (or the PID's embedded palette). The game applies selected PID offset corrections, then passes RGBA pixels and offsets to `WindowManager::createImage` or `createColorfulImage`.
- `.PCX` bytes are parsed by `PcxFile`. A PCX image can update the active palette when the manager has enabled that mode for the score/game-over screen.
- Other extensions are rejected by this image-loading path.

The `WindowManager` image map holds shared `UIBaseImage` wrappers for Direct2D bitmaps. Missing or invalid image reads that throw the project's `Exception` are converted into a blank image and logged as a warning in the debug logging path; the caller can therefore receive a blank image rather than an exception. When an object appears invisible, check the resolved REZ key and warnings as well as the object's visibility and draw ordering.

Plane tile images are loaded from a plane's image-set directory. Numeric PID filenames become tile IDs. For a `BACK` plane, the manager creates a one-pixel image using the current background color and sizes it to one tile for `EMPTY_TILE`.

## ANI frames and runtime animations

`AnimationsManager::loadAnimation` reads an ANI file through `WapAni`. Each frame supplies an image-file ID, duration, and optionally a sound/event path. The manager selects the ANI's embedded image set unless a caller overrides it, resolves that image set through `PathManager`, and loads each corresponding numbered PID frame. A small number of known animations/images have compatibility duration or image-ID fixes in `fixAniDuration`.

Animations are cached using keys derived from their ANI path and image-set override; directory-based animations have a second directory cache. The animation manager can return copies for objects that need independent frame position/progress. `UIAnimation::Logic` advances frames by elapsed milliseconds and triggers a frame's sound event once as that frame is entered. It handles looping, non-looping completion, mirroring, opacity, and drawing the current frame.

`AssetsManager::callLogics` delegates to `AnimationsManager::callAnimationsLogic`, which advances the cached animations. The action-plane update calls this after its object updates. An animation that must progress in a non-game screen or during a special state should be checked for an explicit logic update; do not assume that merely drawing an animation advances it.

## WAV and MIDI

`AudioManager` is initialized by `BaseApp`. It uses DirectSound for WAV playback, with a background thread that mixes active WAV streams into the primary buffer, and `MidiPlayer` for MIDI playback through the Windows MIDI API.

`AssetsManager::loadWavDir` recursively visits archive directories and registers the WAV bytes with `AudioManager`. `AssetsManager::playWavFile` first attempts to play a previously registered key; if it is not cached, it reads the file from the REZ archive, registers it, and retries. MIDI files are parsed by `RezParser`'s `MidiFile`, then cached in `AudioManager` and played by key. `AssetsManager::startBackgroundMusic` chooses a cached key such as `LEVEL`, `BOSS`, `POWERUP`, or `CREDITS` and tracks the current music type/player.

In `_DEBUG`, the game asset facade intentionally suppresses WAV and background-music playback; `UIAnimation` also avoids starting frame WAV sounds in debug. A silent debug run is therefore not sufficient evidence that the asset key or audio data is missing.

## Level cleanup and debugging

`AssetsManager::clearLevelAssets` is called when destroying the level engine. It removes image and animation cache entries whose keys start with `LEVEL`, clears `PathManager`'s per-level path caches/roots, stops background music, and removes matching audio data. It enables PCX palette saving for the game-over/score screens. Shared non-level assets may remain cached.

For an asset that fails or displays incorrectly, trace in this order:

1. Confirm the archive is being opened from the expected working directory and contains the file.
2. Confirm `RezArchive`'s normalized filename and the final string passed to it.
3. Check `PathManager` roots and any level-specific path correction.
4. Check whether the image/animation/audio cache already has the key; `clearLevelAssets` filters by key prefix.
5. For PID imagery, check the active palette, embedded-palette flag, image offsets, and frame ID.
6. For animations, check ANI frame durations, image-set override, and whether its logic is being ticked.
7. Remember the intentional debug audio suppression and blank-image fallback.

## Related code and guides

- `RezParser/RezArchive.*`, `PidFile.*`, `PalFile.*`, `PcxFile.*`, `AniFile.*`, and `XmiFile.*`
- `MyClaw/AssetsManagers/AssetsManager.*`, `AnimationsManager.*`, and `PathManager.*`
- `GameEngine/WindowManager.*`, `UIBaseImage.*`, `UIAnimation.*`, and `AudioManager.*`
- [`ExtractRez/README.md`](../ExtractRez/README.md) for the standalone extraction utility
- [WWD level data flow](wwd-level-data-flow.md) for WWD level data
