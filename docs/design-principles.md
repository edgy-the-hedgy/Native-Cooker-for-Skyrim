# Design principles

1. **Compactness is mandatory.** Optimize actual archive bytes, GPU allocation footprint, metadata and decompression/request overhead together; avoid exchanging smaller files for disproportionate stalls.
2. **Fidelity first.** Preserve GPU-native BCn blocks, mipmaps, alpha, channel packing, formats and sampling semantics by default. No silent downscaling or lossy transcoding.
3. **Resolve before cooking.** Only the effective profile's winners are authoritative. The PG output directory is not the dependency universe.
4. **One logical archive, independent chunks.** No monolithic compressed stream or duplicated world/cell texture sets. One payload per compatible canonical identity.
5. **Compile offline.** No mandatory background/runtime companion, atlas generation or per-frame preparation service.
6. **Native ownership.** The consumer allocates GPU resources and owns residency, synchronization and descriptors. Storage does not own rendering decisions.
7. **Explicit validity.** Preserve source provenance, revision keys, supported coverage and failures; reject ambiguity rather than choose an unverified winner.
8. **Reproducibility.** Deterministic traversal and packing for identical inputs/settings; version semantic changes, validate hashes and support incremental recooking without stale output.
9. **Bounded work.** Stream large inputs through bounded worker and memory budgets. Account for temporary build space. Do not hold the whole modlist in RAM.
10. **Independent and responsible.** Open Shaders is the intended first consumer, not a hard dependency. Cook locally; never redistribute third-party assets without permission. Audit source and dependency licenses before porting code.

Measure rather than promise performance. Archive size and fidelity acceptance are separate from runtime integration performance acceptance.
