# Static texture compilation (P0)

## Input and validation

The old [TextureSources.cs](https://github.com/edgy-the-hedgy/open-shaders/blob/5057289251f41413f01d6f54bc8b1c65e925e9a7/tools/dx12-resources-prep/TextureSources.cs) extracted source DDS bytes and recorded dimensions, mip count, FourCC, DXGI format and other header fields. This is not a GPU-ready compiler. It rejected ambiguous archive sources and used a source-byte hash. Native Cooker needs complete payload validation and format interpretation.

Parse legacy/DX10 DDS headers, resource dimensions, arrays/cube faces, mips, format and expected subresource lengths with checked arithmetic. Handle BC1-BC7 as applicable, signed/unsigned and sRGB/linear views, uncompressed layouts, alpha mode and channel meaning. Reject unsupported or malformed assets explicitly. Material/sampler metadata is separate from pixel bytes. Do not infer all semantics from a filename; retain shader slot and material classification context.

## Cooking pipeline

1. Resolve and read the winning source with provenance and source digest.
2. Derive canonical resource description and ordered subresource payloads; preserve original BC blocks and mip contents by default. No automatic resizing or lossy recompression.
3. Compute canonical payload identity without incidental DDS header fields or arbitrary padding. Retain compatible view variants and semantic binding metadata separately.
4. Prepare deterministic D3D12 copy footprints; zero alignment padding, validate sizes and offsets, split on supported request boundaries. [Microsoft MiniArchive](https://github.com/microsoft/DirectStorage/blob/main/Samples/BulkLoadDemo/README.md) provides a reference pattern.
5. Encode independently readable blocks using measured codec choices. Store the resource description, subresource/chunk mappings and integrity data.
6. Validate decompressed payloads against canonical inputs; eventually perform GPU readback and reference sampling.

Static textures include diffuse, normal, packed PBR, height/parallax, complex-material, emission, masks and cubemaps where supported. Runtime-generated resources, dynamic render targets and animation-dependent data are not automatically covered.

## Acceptance

Report source and unique canonical bytes, compressed archive bytes, padding, metadata, duplicate paths/content and unsupported assets. Include small and large textures, mip tails, odd dimensions, arrays, cube maps, normal/height maps, alpha tests, linear/sRGB interpretations and malformed input fixtures. Compare texels/blocks and renderer sampling rather than just DDS filenames. A texture path may alias a payload but incompatible resource descriptors/views must remain distinct. VRAM allocation estimates must later be checked using real D3D12 allocation information.

Initial integration goal: native shading obtains archive-covered static textures without DX11 resource acquisition. Alpha coverage and other raster visibility dependencies require separate consumer validation.
