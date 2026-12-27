# Framework

`Framework` is the shared C++ utility library used by the other solution projects. It provides common memory/data helpers and small general-purpose functions; it is built as a static library and has no game-specific responsibilities.

## Files

```text
Framework/
|-- Framework.vcxproj
|-- framework.h / framework.cpp     # common includes, helpers, debug macros
|-- Exception.hpp                   # project exception type
|-- Buffer.h / Buffer.cpp           # byte buffer and binary read/write operations
\-- DynamicArray.hpp                # owning dynamic array templates
```

`Framework.h` is the common include used by implementation files. `Buffer` supports cursor-based reads and writes over memory or a stream. `DynamicArray<T>` and `Dynamic2DArray<T>` provide the project's array containers.

## Dependencies and build

- `RezParser` and `GameEngine` reference this project; `MyClaw` receives it through those dependencies.
- The project targets C++20 and the Windows 10 SDK, and uses Visual C++ toolset `v143`.
- Build it through the solution using the commands in [`../AGENTS.md`](../AGENTS.md). There is no separate test project.

When changing `Buffer` or `DynamicArray`, preserve their binary layout/copy and ownership behavior: file-format readers depend on their byte-level semantics, and both containers own allocated storage.

For their role in loading archive-backed assets and WWD data, see the cross-project guides on [asset loading](../docs/assets-and-audio-pipeline.md) and [WWD flow](../docs/wwd-level-data-flow.md).
