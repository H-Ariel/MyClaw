# Developer documentation

This index links the project overviews and the longer guides for the flows that cross module boundaries. Project-specific implementation details stay near their code; the cross-project guides live here so there is one explanation of each shared pipeline.

## Architecture and workflows

- [Asset loading and caching](assets-and-audio-pipeline.md): REZ lookup, path translation, image and animation creation, audio, cache lifetime, and level cleanup.
- [WWD data to a playable level](wwd-level-data-flow.md): compressed WWD parsing, plane/tile/object data, asset association, object construction, and the handoff to physics/rendering.
- [Application, screen, and save-data flow](application-screens-and-saves.md): startup, BaseEngine transitions, menus, level loading, checkpoints, settings, and level completion.
- [Adding gameplay content](adding-gameplay-content.md): a source-grounded checklist for adding a WWD-backed object or enemy and registering its runtime behavior.

## Project overviews

Each project README covers its role, file map, dependencies, and build details:

- [Framework](../Framework/README.md)
- [RezParser](../RezParser/README.md)
- [ExtractRez](../ExtractRez/README.md)
- [GameEngine](../GameEngine/README.md), with detailed [application-loop](../GameEngine/docs/application-loop-and-engine-lifecycle.md), [rendering/UI](../GameEngine/docs/rendering-and-ui-elements.md), and [audio](../GameEngine/docs/audio-playback.md) guides.
- [MyClaw](../MyClaw/README.md), with more detailed [object](../MyClaw/docs/level-objects.md), [level-state](../MyClaw/docs/level-lifecycle-and-states.md), and [physics](../MyClaw/docs/physics-and-quadtree.md) guides.

For repository-wide build requirements and agent conventions, see [`AGENTS.md`](../AGENTS.md). Gameplay and extraction require the original game archive; do not add game archives or extracted copyrighted content to the repository.
