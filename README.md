# Native Cooker for Skyrim

An independent offline static asset compiler for Skyrim Special Edition and Anniversary Edition. Native Cooker targets the resolved dependency closure rooted exclusively in PGPatcher (PG) output and converts supported static assets into a compact, deduplicated, GPU-ready archive designed for DirectStorage and DirectX 12.

**Compact on disk. Compact in VRAM. Cheap to stream. Cheap to consume.**

## Initial scope

- Verify effective PG-patched and generated assets against the active mod profile; follow their resolved dependencies, including assets outside the physical PG output directory.
- Compile static geometry, static material recipes and textures as one P0 foundation.
- Deduplicate compatible resource payloads across paths, shapes and material variants.
- Preserve original texture fidelity by default; make individual mip ranges independently readable.
- Produce one indexed archive with independently readable, decompressible chunks and a versioned consumer contract.
- Enable Open Shaders to extend existing native geometry preparation with cooked assets, shared geometry/BLAS, native material metadata and budgeted residency.

Unrelated profile assets, dynamic geometry, world/cell cooking and a runtime companion are excluded.

The first intended consumer is [Open Shaders](https://github.com/edgy-the-hedgy/open-shaders), particularly Full Native on feat/dx12-vol2. Native Cooker remains an independent project, not a fork or mandatory dependency.

## Status

NativeCookerCore is now a reusable C++23/CMake static library with a standalone CLI adapter and a host-provided asset API, generated-root evidence, per-shape override discovery and cooperative progress/cancellation. Integrated Open Shaders cooking is the approved direction; the host integration is not implemented yet. Build/runtime verification is pending. The inspect-pg command now adds limited SSE NIF shape/material metadata inspection and loose DDS dependency hashing, validated native subresource layouts and conservative canonical payload candidates. Full NIF parsing, dependency closure, asset compilation, frozen archive ABI, consumer integration, benchmarks and release are not implemented. No legacy implementation has been copied. See [build and root resolver usage](docs/pg-resolver.md).

## Documentation

- [Motivation](docs/motivation.md)
- [Approved project scope and milestones](docs/project-scope.md)
- [Architecture](docs/architecture.md)
- [Host integration contract](docs/host-integration.md)
- [Design principles](docs/design-principles.md)
- [Initial implementation scope](docs/initial-implementation.md)
- [PG root resolver: build and usage](docs/pg-resolver.md)
- [SSE NIF metadata and dependency inspection](docs/nif-inventory.md)
- [DDS layout and canonical texture inventory](docs/dds-inventory.md)
- [Open Shaders consumer and VRAM contract](docs/native-consumer.md)
- Research: [Legacy companion](docs/research/legacy-companion.md) · [PG integration](docs/research/pg-integration.md) · [Asset resolution](docs/research/asset-resolution.md) · [DirectStorage](docs/research/directstorage.md) · [Texture compilation](docs/research/texture-compilation.md) · [Archive compaction](docs/research/archive-compaction.md)

Cook locally against installed assets. Never commit or distribute cooked game or mod assets through this repository.
