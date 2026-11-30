# Design principles

1. **Strict PG roots.** Only effective PG-covered static assets and their resolved dependency closure are eligible. Profile metadata can resolve winners; it does not expand cooking scope.
2. **One P0 foundation.** Geometry, material classification, textures, deduplication and archive design are coordinated.
3. **Compact on disk and in VRAM.** Measure actual disk bytes, allocation footprint, metadata, transient peaks and read amplification independently.
4. **Fidelity first.** Preserve compatible original BCn blocks, mipmaps, alpha, channel packing, formats and sampling semantics by default. No unconditional lossy conversion or downscaling.
5. **Canonical resources.** Share compatible physical payloads across paths, instances, cells and material variants. Preserve logical identities and independent revisions.
6. **Compile offline.** No runtime companion, IPC, atlases or cell-specific resource duplication.
7. **Independent streaming.** One indexed archive with independent geometry and mip/subresource chunks; no monolithic compressed stream.
8. **Native authority.** Consumer owns GPU allocations, descriptors, fences, acceleration and material evaluation. No serialized runtime pointers or DX11 shading fallback.
9. **Byte-budgeted residency.** Coordinate admissions and reservations against actual adapter telemetry. Protect live/in-flight resources; promote/demote mips and retire unused resources safely. A fixed descriptor count is not a memory policy.
10. **Explicit validity.** Preserve provenance, source revisions, supported coverage and failures; never certify missing, stale or incomplete resources as ready.
11. **Reproducible and bounded.** Deterministic cooking, incremental reuse, bounded worker/RAM/temp-disk budgets, integrity checks and atomic publication.
12. **Independent and responsible.** Open Shaders is the first intended consumer, not a hard dependency. Cook locally; do not distribute third-party assets. Verify licenses before reusing old code or third-party dependencies.

Measure rather than promise performance. Preserve Open Shaders DX12-off parity. DX11 resources still required for engine raster visibility are outside cooker ownership.
