# Architecture

Proposed, not an implemented specification.

```mermaid
flowchart TD
  A[Effective mod profile and deployed PG output] --> B[Asset resolver]
  B --> C[Transitive dependency graph]
  C --> D[NativeTextureCompiler]
  C --> E[NativeNIFParser]
  E --> F[NativeMaterialCompiler]
  E --> G[NativeGeometryCompiler]
  D --> H[Canonical deduplication]
  F --> H
  G --> H
  H --> I[Compact NativeArchive]
  I --> J[Consumer DirectStorage reader]
  J --> K[Consumer native residency and descriptors]
```

## Boundaries

The resolver determines actual winning source bytes; the graph describes dependencies and provenance. Compilers normalize content into GPU-ready representations while retaining semantics. The packer chooses independently readable blocks, codecs and indexes. The consumer owns physical allocations, descriptors, fences, state transitions and eviction. The cooker never serializes runtime descriptor indices or GPU virtual addresses.

## Identity

Distinguish normalized logical asset paths and source revisions from canonical payload identity and compatible resource/view identity. A geometry shape and resolved material variant refer to logical material and texture IDs; aliases map to canonical payloads. Keep IDs stable for unchanged content across recooks; record compiler and format versions. A texture may share underlying storage only if its resource description and all required view interpretations are compatible. Never merge incompatible channel meanings or sampler/material properties.

## Archive (conceptual)

Header and version/capabilities; profile fingerprint; compact resource and alias tables; typed resource descriptors; dependency tables; chunk directory (64-bit offsets, compressed/uncompressed sizes, codec, integrity, destination/subresource coverage); independent payload chunks. No fixed binary layout, chunk size or codec is approved. Keep debug provenance separate from hot indexes; do not embed duplicate DDS or NIF sources in the distribution archive. Build and validate a temporary archive before atomic publication; never publish partial output as complete.

## Consumer contract

Native resource identity -> deduplicated asynchronous request -> allocated destination -> batched completion/status -> state transition and descriptor publication -> residency. Pending, failed, absent and ready states are distinct. Never certify a missing resource as ready. On a profile/ABI mismatch require an explicit recook or report unsupported assets. No silent DX11 fallback is part of the target native texture path.

Open Shaders integration is intended, not implemented. FXC can provide source/shape/material identity and visibility data; alpha-dependent visibility may still require DX11 texture access until that visibility moves native. NativeScene should resolve all native shading through one authoritative resource namespace, with no repeated acquisition of resident covered assets.
