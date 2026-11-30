# Archive compaction (P0)

Compact output is a first-class success criterion. A single physical archive is not a single compressed stream.

## Proposed techniques

- Canonical payload hashing after format/layout interpretation; separate path aliases and material/view identities. Verify equality on a hash match where needed.
- Store each compatible unique texture/geometry payload once; do not duplicate by cell, material, filename or shader variant. Do not embed original source files as redundant payloads.
- Intern strings; use dense typed tables, fixed-width records where useful, sparse optional metadata and 64-bit file offsets. Put diagnostic provenance outside the hot index or in a cold section.
- Zero required copy padding, compress footprint-ready bytes losslessly, and distinguish disk alignment from D3D12 destination layout. Avoid padding every small resource to an arbitrary large disk block.
- Evaluate per-resource, subresource-range and mip-tail grouping. Group small data only when request overhead outweighs read amplification; never assume shared compressed blocks can be written directly into unrelated D3D12 destinations without an appropriate scatter/copy strategy.
- Compare GDeflate, uncompressed and optional version-gated Zstandard/GACL. Choose based on total size, read amplification and decompression cost, not compression ratio alone.
- Incremental builds reuse unchanged canonical payloads; compact obsolete chunks during rebuild. Publish validated archives atomically and measure temporary disk usage.

## Measurement contract

For identical resolved fixtures record original unique source bytes, canonical texture/geometry bytes, pre-compression footprint bytes, compressed payload bytes, index/alignment overhead, total archive bytes, duplicate elimination, peak cooker RAM/temp disk, cook/recook duration, request count, bytes read vs needed, decode throughput, time to ready and GPU allocation bytes. Separate compressed on-disk size from residency and temporary staging. Test cold and warm caches, random and batched reads, large textures and tiny mip tails.

Use a sweep of block sizes and codec settings against representative user profiles; select a Pareto-efficient configuration. No compression ratio or fixed chunk size is promised before measurement. Preserve correctness and independent resource access even if more aggressive compression would be smaller.

The old [SharedMeshCache](https://github.com/edgy-the-hedgy/open-shaders/blob/5057289251f41413f01d6f54bc8b1c65e925e9a7/tools/dx12-resources-prep/SharedMeshCache.cs) established content-addressed cache verification; Native Cooker extends the concept to canonical payloads in a consolidated archive rather than copying per-cell source caches. The historic atlas-based output is deliberately not the template.
