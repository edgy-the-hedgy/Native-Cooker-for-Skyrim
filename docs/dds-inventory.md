# DDS layout and canonical texture inventory

Native Cooker 0.3.0 introduced the DDS reader; 0.4.0 accepts seekable host streams through the reusable core. The reader extends the PG-only inspect-pg dependency path. This is a read-only compiler foundation: no archive, GPU allocations or texture conversions are performed.

## Supported layouts

- Legacy DDS and DX10 headers with exact supported 2D resource formats.
- BC1–BC7 typed formats as applicable, including signed BC4/5, HDR BC6H and explicit sRGB variants.
- Selected native uncompressed formats; legacy masks must match an exact supported layout. Legacy luminance, RGB24, typeless/planar/depth/volume formats, and layouts needing conversion or swizzle are explicitly unsupported.
- 2D arrays, complete cubemaps/cube arrays, full or partial mip chains, non-power-of-two sizes and small BC mip tails.
- Exact tightly packed source subresource offsets, row sizes, row counts and lengths; reject truncation, trailing bytes and incompatible pitch/linear-size declarations.

The reader preserves original BC blocks and all mip levels, never assumes texture semantics from a filename. It performs structural validation, not visual/semantic validation of compressed blocks. Legacy formats without explicit color interpretation are not silently marked sRGB.

## Canonical candidates

Source SHA-256 includes the full DDS. The payload SHA-256 covers only validated ordered subresource bytes, excluding incidental headers. A conservative candidate identity includes typed DXGI format, dimensions, array slices, mip levels, cube flag, alpha mode and payload digest. Equal keys identify candidates for storage sharing; compare bytes before actual coalescing if needed. This is not yet a semantic material identity or a final GPU allocation identity. No cross-format view merging or lossy conversion is implemented.

The JSONL inventory lists each unique resolved texture path with its source hash, descriptor, per-subresource layout, payload hash and canonical candidate path. The summary reports validated textures, candidate unique payload bytes and duplicate payload bytes. These are estimates of deduplicatable source storage, not measured VRAM savings. No unrelated assets are scanned.

## D3D12 layout

Report conservative row-padded upload estimates with 256-byte row alignment and 512-byte placement alignment. These are not device-specific GetCopyableFootprints results, GPU allocation sizes or serialized footprints. The future consumer must validate actual device support/footprints and use checked copy ranges. Independent source mip ranges prepare the archive for mip-aware streaming; they do not implement physical residency.

The implementation uses Windows SDK DXGI format identifiers and public [DDS layout documentation](https://learn.microsoft.com/en-us/windows/win32/direct3ddds/dx-graphics-dds-pguide), [DDS_HEADER_DXT10](https://learn.microsoft.com/en-us/windows/win32/direct3ddds/dds-header-dxt10) and [D3D12 texture upload alignment](https://learn.microsoft.com/en-us/windows/win32/direct3d12/upload-and-readback-of-texture-data). No new library or vendored code. Payload hashing is streamed in bounded blocks; source revision is rechecked before publication. The profile must be stable during inspection.

## Remaining work

Validate Windows build and representative DDS files. Add BSA and plugin override resolution, complete NIF geometry and static material recipes, then canonical binary payload publication and archive ABI. Exact device footprints, descriptor/view semantics, compression, actual allocation sharing and runtime mip residency remain future work.
