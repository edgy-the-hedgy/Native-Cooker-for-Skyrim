# Initial implementation scope

Approved 2026-11-30. This is the initial standalone cooker engineering contract, not a statement that it has been implemented. See [scope](project-scope.md) and [architecture](architecture.md).

## 1. Historical references

Recover behavior, not obsolete architecture. The old companion at [5057289](https://github.com/edgy-the-hedgy/open-shaders/tree/5057289251f41413f01d6f54bc8b1c65e925e9a7/tools/dx12-resources-prep) includes PgAssets.cs, PgReferenceIndex.cs, MeshCompiler.cs, TextureSources.cs, SharedMeshCache.cs and FORMAT.md. The later [8939df5](https://github.com/edgy-the-hedgy/open-shaders/tree/8939df53ebf841721f1fd40993084c96dcaac03c/tools/dx12-resources-prep) revision illustrates scene-tile preparation and plugin resolution. See [legacy audit](research/legacy-companion.md). Do not restore the companion process, IPC, atlases or fixed spatial caps. Historical source reuse requires license review.

## 2. Input and resolution

Accept a user-specified effective Skyrim SE/AE profile, PG output and output/cache locations. Establish explicit PG schema/version support. Recover normalized manifest paths, patched CRC32 verification and generated duplicate provenance (historically meshes/_pgpatcher_dups and Vortex deployment metadata). Support only verified resolver behavior; distinguish Vortex/MO2 and loose/BSA precedence rather than guessing. A stale or overridden PG root is not verified merely because its name matches.

Traverse NIF shapes, ordered texture slots, relevant plugin TXST/material overrides and other required static dependencies. Retain roots, dependency edges, source hashes, winner provenance, revision and failure reasons. Include required dependencies outside PG's physical output; no unrelated roots. Explicitly report unsupported PG schemas, ambiguous winners, missing dependencies and unsupported shapes. Use checked path handling; never modify source files.

## 3. Static shape compiler

For each supported static NIF shape compile stable source/block identity, topology, local FP32 positions, index stream (16-bit where representable, otherwise 32-bit), normal/tangent/UV/color streams, shape-to-model transform, local bounds, alpha and geometry flags, material recipe reference and independent source/geometry revision.

Preserve winding, UV seams, tangent handedness, vertex alpha, shape transforms and material semantics. Packed normals/tangents, FP16 UV and other compact encodings are candidates only after fidelity checks. Reject unsupported deformation and shapes explicitly. Never bake world placement or per-cell copies. Share identical compatible geometry streams while preserving independent logical shape identities.

## 4. Static material compiler

Compile authored shader parameters and flags, ordered texture roles, sampler/UV behavior, alpha coverage semantics, legacy/PBR/complex/parallax/extended material metadata and static snow/ice eligibility. Resolve known static variants and TXST overrides without merging incompatible bindings. Distinguish missing metadata from authored defaults. Do not cook runtime snow amounts, wetness, reflection state, scene lights or animation.

Keep material definitions independent of GPU descriptors, residency and runtime feature toggles. Coordinate semantics against current NativePBR; unsupported features remain explicit, never silently dropped.

## 5. Texture compiler and optimizer

Validate DDS legacy/DX10 headers, dimensions, mip counts, arrays/cubemaps, formats and exact ordered subresource payload lengths. Preserve compatible source blocks, color-space and alpha/channel meaning. Hash canonical bytes plus compatible resource layout; preserve aliases and separate view interpretations. Do not deduplicate by filename or CRC32 alone.

Compile independently readable mip ranges with deterministic upload-layout metadata and bounded temporary work. BC1/BC4/BC5/BC7/BC6H and other supported formats are semantic candidates; do not discard meaningful normal alpha, packed fuzz roughness, complex-material channels or HDR values. Lossy transcodes, mip synthesis and packed vertex changes require a defined explicit quality policy and measured fidelity, not default conversion. Preserve full source mip chains for later runtime demand.

## 6. Archive and incremental cooking

Specify a versioned little-endian storage ABI before implementing a public format. Include capability/version fields, profile fingerprint, asset aliases, shape/material/texture records, stable canonical IDs, independent revisions, dependency indexes and independently readable chunks. Checked 64-bit offsets, sizes, codec and integrity fields; validate ranges and overflow. Separate hot indexes from cold provenance. Evaluate GDeflate/uncompressed blocks with realistic read amplification and required D3D12 copy layouts; do not pad every small chunk arbitrarily.

Deduplicate compatible canonical payloads once across the entire closure. Reuse verified unchanged outputs on recook; invalidate only affected dependencies and compiler-version changes. Write temporary output, validate it, and publish atomically. Incomplete coverage must be explicit; no partial publication masquerading as complete. Never bundle raw source files redundantly.

## 7. Implementation direction and sequencing

Use C++23/CMake, reusable engine-independent core with CLI and host asset adapters, bounded workers and SHA-256 content identity. Integrated engine-resolved asset access takes priority; standalone BSA/plugin parsing is deferred. See [host integration](host-integration.md). Evaluate native NIF parsing, DirectXTex, plugin/BSA resolver options (including lessons from Mutagen), and DirectStorage-compatible compression tooling. Dependency selection, ABI layout, licenses and numeric packing thresholds must be resolved before dependent implementation; do not invent a compatibility subsystem to bypass a missing contract.

Implement PG resolution first, then a vertical slice of one supported shape with its material and texture dependencies, then shared canonical optimization and archive publication. Expand coverage within PG roots only. No GUI or profile-wide scan prerequisite. All three compiler domains are P0.

## 8. Acceptance and reporting

Report root and dependency counts, supported/missing/ambiguous/unsupported shapes and materials, unique canonical resources, duplicate elimination, raw and compressed bytes, index/alignment overhead, peak RAM/temp disk and cook/recook time. Validate deterministic output, geometry/material fidelity, source texture blocks, independent mip reads, integrity and invalidation. Use legally redistributable or local user-owned assets only. Report observed measurements, not claimed VRAM savings based solely on compressed archive size.

Coordinate the [consumer contract](native-consumer.md) before fixing the archive ABI. No changes to Open Shaders are authorized by this standalone cooker scope.
