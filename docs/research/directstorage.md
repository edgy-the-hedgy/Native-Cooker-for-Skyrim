# DirectStorage research

DirectStorage is an asynchronous I/O and decompression API, not a renderer or filesystem archive format. A consumer creates D3D12 destinations, queues file offset/size requests, checks completion and failures, and publishes ready resources with correct synchronization.

## Verified public precedents

- [Microsoft BulkLoadDemo / MiniArchive](https://github.com/microsoft/DirectStorage/blob/main/Samples/BulkLoadDemo/README.md): an offline custom asset archive that lays out texture payloads using D3D12 copyable footprints and divides requests to fit staging capacity.
- [Developer guidance](https://github.com/microsoft/DirectStorage/blob/main/Docs/DeveloperGuidance.md): file/request arrangement, texture layouts and staging memory considerations.
- [GetCopyableFootprints](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12device-getcopyablefootprints): obtain row pitches, offsets, subresource dimensions and required upload sizes. Do not confuse logical image bytes with padded copy layout or actual GPU allocation size.
- [DirectStorage 1.3](https://devblogs.microsoft.com/directx/directstorage-1-3-is-now-available/) and [subresource range destination](https://learn.microsoft.com/en-us/windows/win32/dstorage/dstorage/ns-dstorage-dstorage_destination_multiple_subresources_range): investigate mip/array range requests and coordination with native GPU work.
- [SDK downloads](https://devblogs.microsoft.com/directx/directstorage-api-downloads/) and [1.4 preview](https://devblogs.microsoft.com/directx/directstorage-1-4-release-adds-support-for-zstandard/): baseline stable SDK evaluation; preview Zstandard and Game Asset Conditioning Library (GACL) are separate experimental candidates. Verify supported versions before implementation.

## Proposed experiments

Start with uncompressed footprint-correct requests as a correctness control; compare GDeflate and, conditionally, supported Zstandard/GACL paths. Preserve BCn bytes and assess lossless conditioning reversibility. Choose per-block codec, not a monolithic compressed stream. Respect staging and request limits; split large resources on legal subresource/region boundaries. Test arrays/cubes, mip ranges, error/status reporting, state transitions, GPU/CPU decompression availability and staging memory budgets. Distinguish disk I/O, CPU preparation, decompression, native resource publication and rendering costs.

DirectStorage may replace cross-API static texture acquisition but not all synchronization. No measured gains or GPU/driver compatibility claims yet.
