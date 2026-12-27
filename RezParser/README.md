# RezParser

`RezParser` reads the original game's REZ archive and binary asset formats. It is a static library used by `MyClaw` to load game assets and by `ExtractRez` to inspect and convert archive contents.

## Files

```text
RezParser/
|-- RezParser.vcxproj
|-- RezParser.vcxproj.filters
|-- RezArchive.h / RezArchive.cpp    # archive, directory, and file access
|-- AniFile.h / AniFile.cpp          # ANI animation metadata
|-- IfcFile.h / IfcFile.cpp          # IFC menu data
|-- PalFile.h / PalFile.cpp          # palettes
|-- PcxFile.h / PcxFile.cpp          # PCX images
|-- PidFile.h / PidFile.cpp          # PID images
|-- WwdFile.h / WwdFile.cpp          # WWD world/level data
|-- XmiFile.h / XmiFile.cpp          # XMI music data
\-- Miniz.cpp                        # compression support
```

`RezArchive` exposes archive entries through `RezDirectory` and `RezFile`. The `Wap*` readers turn the supported file payloads into structures used by the game and extractor. Parsing uses `Framework`'s `Buffer`, `DynamicArray`, and `Exception` types.

## Dependencies and build

- Depends on `Framework`; referenced by `MyClaw` and `ExtractRez`.
- Targets C++20 and the Windows 10 SDK with Visual C++ toolset `v145`.
- Build through the solution using [`../AGENTS.md`](../AGENTS.md). The solution has no parser-specific test project.

Treat archive offsets, lengths, and reader cursor behavior as format-sensitive. When changing a reader, preserve the on-disk interpretation and check callers in both the game and `ExtractRez`; actual-file validation requires a compatible `CLAW.REZ` archive.

For the handoff from parsed entries to runtime assets and levels, see [asset loading](../docs/assets-and-audio-pipeline.md) and [WWD data flow](../docs/wwd-level-data-flow.md).
