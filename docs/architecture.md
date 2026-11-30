# Architecture

Approved direction, not an implemented or frozen binary specification.

```mermaid
flowchart TD
  A[Effective PG output roots] --> B[PG asset resolver]
  P[Active mod profile and plugin metadata] --> B
  B --> C[Resolved dependency graph]
  C --> D[Static texture compiler]
  C --> E[NIF parser]
  E --> F[Static material compiler]
  E --> G[Static geometry compiler]
  D --> H[Canonical resource optimizer]
  F --> H
  G --> H
  H --> I[Compact Native Archive]
  I --> J[DX12Resources acquisition]
  J --> K[NativeScene geometry and acceleration]
  J --> L[NativePBR material evaluation]
  M[Coordinated native residency] --> J
  M --> K
  M --> L
```

## Host integration

NativeCookerCore is engine-independent and reads sources through IAssetProvider. The CLI supplies a loose-file provider; Open Shaders will provide effective engine-resolved streams and profile context. See [host integration](host-integration.md). Archive reading will be a separate lightweight target once the archive ABI exists.

## Responsibilities

1. PG resolver: validate deployed PG output, discover static roots and resolve winning source dependencies and plugin overrides. Never assume the output directory contains the entire closure.
2. Geometry compiler: preserve shape/block identity, local-space position/index streams, shading attributes, transforms, bounds and static material/coverage references. Preserve FP32 positions initially; use 16-bit indices where representable. Packed normals/tangents and FP16 UVs require fidelity validation.
3. Material compiler: compile authored shader flags, alpha, UV parameters, ordered texture semantics, PBR/complex/parallax/extended properties, material variants and static snow/ice eligibility. Dynamic coverage, weather and shading remain renderer decisions.
4. Texture compiler: validate DDS headers and payloads, preserve original compatible BC blocks and mip chains, produce independently readable mip/subresource ranges and compatible view descriptions.
5. Resource optimizer: canonicalize and deduplicate compatible geometry, texture and material payloads. Never merge incompatible resource descriptions, alpha/channel semantics or shader parameters. Optional format reduction requires explicit quality policy and validation.
6. Archive compiler: deterministic compact indexes and independent compressed chunks, integrity checking, bounded working memory and atomic publication.

## Identity and revisions

Keep normalized source path and source revision, logical shape/material/texture identity, canonical payload identity and compatible GPU resource/view identity distinct. PG CRC32 proves expected patched source, not canonical identity. Content hashes distinguish revisions and enable incremental reuse; verify equality on hash matches where appropriate. NIF block identity and revision must resolve exact shapes rather than ambiguous display names. Reference-local transforms and material overrides are not shared mesh attributes. An unchanged payload retains its identity across recooks. Geometry, material and texture revisions are independently represented.

## Geometry and acceleration

Store one reusable local-space geometry payload for compatible instances, independent of cell or world placement. The renderer supplies world transforms, placement identity and instance-local overrides. The archive is not a dump of DX12::Shape or PreparedMaterialSource. It supplies their required data through an explicit storage ABI. Runtime acceleration builds and reuses compatible BLAS across cells where lifetime permits; geometry layout, opacity/build flags and other relevant build inputs are part of compatibility. Serialized BLAS, runtime addresses and descriptors are excluded.

## Archive

One logical indexed archive (tentative extension .nca). Header, version/capabilities, profile fingerprint, asset aliases, geometry directory, material recipes, texture directory, dependency tables and chunk directory. Use checked 64-bit offsets, compressed/uncompressed lengths, codec, integrity and destination/subresource coverage. Keep debug provenance cold. Store compatible canonical payloads once; no duplicate original DDS/NIF files, atlases or per-cell packs.

Independent mip ranges are mandatory even if initial runtime loads all mips. DirectStorage-compatible chunk layout is the design target; GDeflate and uncompressed blocks are candidates subject to measured read amplification, footprint requirements and throughput. Disk compression does not reduce GPU allocation size. No binary layout, chunk size or codec settings are frozen.

## Consumer

Extend existing DX12Resources preparation and acquisition, not a parallel scene subsystem. Archive-covered assets resolve by stable IDs and bypass redundant NIF parsing, vertex conversion and DX11 native-shading resource acquisition. Uncovered assets use existing native runtime preparation; this is not a separate shading backend. NativeScene/NativePBR remain authoritative for rendering. See [native consumer contract](native-consumer.md).

The consumer owns physical allocations, descriptors, fences, state transitions, admission, residency and eviction. Never serialize GPU virtual addresses, runtime descriptor indices, C++ objects or transient frame state. Missing, pending, failed and ready states are distinct. Reject incompatible/stale archives explicitly rather than silently publishing invalid data.
