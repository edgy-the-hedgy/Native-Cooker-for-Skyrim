# Native Cooker for Skyrim

An independent offline asset compilation framework for Skyrim Special Edition and Anniversary Edition. Native Cooker aims to transform the complete resolved dependency graph of a PGPatcher-processed mod profile into a compact, deduplicated, GPU-ready archive optimized for DirectStorage and DirectX 12.

**Compact on disk. Compact in VRAM. Cheap to stream. Cheap to consume.**

## Motivation

Modern native renderers should not need to repeatedly parse Skyrim assets, discover material textures or acquire static texture data through a legacy graphics API. Native Cooker moves deterministic preparation offline so native renderers can acquire their own resources directly.

The initial intended consumer is [Open Shaders](https://github.com/edgy-the-hedgy/open-shaders), particularly its Full Native rendering mode. Native Cooker is a separate project, not an Open Shaders fork or a mandatory dependency of that project.

## Scope

- Resolve winning meshes, textures, material definitions and their transitive dependencies from the effective mod profile, including assets outside the physical PG output.
- Prioritize lossless, GPU-ready static texture compilation.
- Deduplicate content and compact the archive without sacrificing required texture semantics.
- Parse NIFs, classify static materials and convert static geometry into reusable native representations.
- Produce one indexed archive with independently readable and decompressible chunks.

## Status

Research and architecture only. No executable cooker, archive ABI, integration, benchmark or release exists yet. Language and license remain undecided; no legacy implementation has been copied.

## Documentation

- [Motivation](docs/motivation.md)
- [Project scope and milestones](docs/project-scope.md)
- [Architecture](docs/architecture.md)
- [Design principles](docs/design-principles.md)
- Research: [Legacy companion](docs/research/legacy-companion.md) · [PG integration](docs/research/pg-integration.md) · [Asset resolution](docs/research/asset-resolution.md) · [DirectStorage](docs/research/directstorage.md) · [Texture compilation](docs/research/texture-compilation.md) · [Archive compaction](docs/research/archive-compaction.md)

Native Cooker is intended to be run locally against assets the user has installed. Do not commit or distribute cooked game or mod assets through this repository.
