# Legacy companion recovery

Source audit on 2026-11-30; findings are source-level only, not build/runtime verification. Original repository was not modified.

## Pinned snapshots

- [open-RT, 5057289](https://github.com/edgy-the-hedgy/open-shaders/tree/5057289251f41413f01d6f54bc8b1c65e925e9a7/tools/dx12-resources-prep): most useful inspected asset-preparation snapshot.
- [open-RT-DX12-Resources, bde80c7](https://github.com/edgy-the-hedgy/open-shaders/tree/bde80c7c59e46d52452725efc329cd27ae1203dc/tools/dx12-resources-prep): same major source file families located, not exhaustively diffed.
- [feat/dx12-reference, 8939df5](https://github.com/edgy-the-hedgy/open-shaders/tree/8939df53ebf841721f1fd40993084c96dcaac03c/tools/dx12-resources-prep): later, reduced companion focused on scene tiles. Runtime-only snapshot 1ac17802 has the same small file family. Current inspected feat/dx12 and feat/dx12-vol2 trees contain no companion directory.

## Recovered findings

| Source | Verified behavior | Reuse candidate / limitation |
| --- | --- | --- |
| [PgAssets.cs](https://github.com/edgy-the-hedgy/open-shaders/blob/5057289251f41413f01d6f54bc8b1c65e925e9a7/tools/dx12-resources-prep/PgAssets.cs) | Parses ParallaxGen_Diff.json and vortex.deployment.json; normalizes paths; checks patched CRC32; recognizes PG-generated duplicates using deployment provenance; hashes NIF bytes with SHA-256 | Ingestion, validation and provenance. Not a complete asset resolver; rejects outside-PG meshes. |
| [PgReferenceIndex.cs](https://github.com/edgy-the-hedgy/open-shaders/blob/5057289251f41413f01d6f54bc8b1c65e925e9a7/tools/dx12-resources-prep/PgReferenceIndex.cs) | Verified NIF shape references, shader flags, ordered texture paths and incremental reuse | Shape identity/dependency discovery; timestamps alone must not establish content validity. |
| [TextureSources.cs](https://github.com/edgy-the-hedgy/open-shaders/blob/5057289251f41413f01d6f54bc8b1c65e925e9a7/tools/dx12-resources-prep/TextureSources.cs) | Reads texture paths from cell material records; loose/BSA extraction, archive applicability checks, DDS header metadata, source hash and content-addressed cache | Source acquisition and validation concepts. No GPU footprints or complete payload validation. Ambiguous archive winners rejected; fixed cell/texture budgets. |
| [MeshCompiler.cs](https://github.com/edgy-the-hedgy/open-shaders/blob/5057289251f41413f01d6f54bc8b1c65e925e9a7/tools/dx12-resources-prep/MeshCompiler.cs) | Nifly shape compilation, static material properties, geometry/shading hashes, cache verification and semantic compiler key | NIF/geometry/material classification research; revalidate supported shape coverage and native ABI. |
| [SharedMeshCache.cs](https://github.com/edgy-the-hedgy/open-shaders/blob/5057289251f41413f01d6f54bc8b1c65e925e9a7/tools/dx12-resources-prep/SharedMeshCache.cs) | Verified cache reuse by compiler key and source digest, geometry/shading payload hashes | Incremental and content-addressed build design; avoid separate final cache payload duplicates. |
| [FORMAT.md](https://github.com/edgy-the-hedgy/open-shaders/blob/5057289251f41413f01d6f54bc8b1c65e925e9a7/tools/dx12-resources-prep/FORMAT.md) | RSGM/RSGA layouts, path-based texture references, projected snow and spatial preparation contracts | Historical reference only. No inheritance of spatial packs or atlas-era architecture. |
| [Later Program.cs](https://github.com/edgy-the-hedgy/open-shaders/blob/8939df53ebf841721f1fd40993084c96dcaac03c/tools/dx12-resources-prep/Program.cs) | Mutagen plugin environment, applicable archive readers, loose/archived mesh acquisition, persistent scene-tile worker state | Resolver ideas; actual BSA precedence must be validated, alpha-dependent occluders were excluded. |

## Dependencies and licensing

The inspected [early project](https://github.com/edgy-the-hedgy/open-shaders/blob/5057289251f41413f01d6f54bc8b1c65e925e9a7/tools/dx12-resources-prep/DX12ResourcesPrep.csproj) targeted .NET 10 / win-x64 with Mutagen.Bethesda.Skyrim 0.54.4, Nifly 1.1.0 and BCnEncoder.Net 2.3.0. The [later project](https://github.com/edgy-the-hedgy/open-shaders/blob/8939df53ebf841721f1fd40993084c96dcaac03c/tools/dx12-resources-prep/DX12ResourcesPrep.csproj) retained Mutagen and Nifly, not BCnEncoder.Net. These are historical versions, not selections for Native Cooker.

The old repository contains [GPL v3](https://github.com/edgy-the-hedgy/open-shaders/blob/5057289251f41413f01d6f54bc8b1c65e925e9a7/COPYING.txt) and [LGPL v3](https://github.com/edgy-the-hedgy/open-shaders/blob/5057289251f41413f01d6f54bc8b1c65e925e9a7/COPYING.LESSER) texts. Their exact applicability to individual companion files and dependency obligations has not been established. No old source code or assets have been transferred. Audit file notices, provenance, contributions and third-party terms before any code migration or license selection.

## Gaps

Full MO2 VFS resolution was not established by inspected code; Vortex provenance is not proof of all winners. Whole dependency closure, complete DDS validation, DirectStorage packaging, canonical semantic deduplication and compact native resource publication were not demonstrated. Recover these ideas, not the old runtime process, cell caps or atlas storage model. No historical benchmark has been independently reproduced.
