# ExtractRez

`ExtractRez` is a console application for reading a `CLAW.REZ` archive through `RezParser` and writing converted or raw files to disk. It is a development utility, separate from the game executable.

## Files

```text
ExtractRez/
|-- ExtractRez.vcxproj
|-- ExtractRez.vcxproj.filters
|-- Source.cpp                       # archive traversal and format conversion
|-- json.h / json.cpp                # JSON output support
\-- lodepng.h / lodepng.cpp          # PNG encoding
```

The current extraction code converts PID and PCX images to PNG, XMI music to MIDI, and ANI, WWD, and IFC data to JSON. It writes several other formats as raw data. The active `main` path loads the `CLAW` directory; additional archive sections and level extraction calls are present but commented out.

## Inputs, outputs, and build

- The input path is currently `.\Assets\CLAW.REZ`, resolved from the process working directory.
- `DIR_OUT_NAME` in `Source.cpp` currently hard-codes the output root to `C:/claw-assets/`. Review this before running or changing extraction behavior; directory creation also uses a Windows shell command.
- Depends on `RezParser`; targets C++20 and the Windows 10 SDK with Visual C++ toolset `v143`.
- Build through the solution using [`../AGENTS.md`](../AGENTS.md). Extraction requires original game data; do not commit game archives or extracted copyrighted assets.

See [asset loading](../docs/assets-and-audio-pipeline.md) for shared archive naming/parsing context and [WWD data flow](../docs/wwd-level-data-flow.md) for an important limitation of the current WWD JSON export.
