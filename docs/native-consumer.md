# Open Shaders native consumer and VRAM contract

Approved direction, 2026-11-30. Consumer implementation is separate from the standalone cooker. Reference snapshot: [Vol2 d7a1b09](https://github.com/edgy-the-hedgy/open-shaders/commit/d7a1b093fd34edea2506d27323d755d41b362aff). Re-audit actual HEAD before integration.

## Existing integration points

- [DX12Resources.h](https://github.com/edgy-the-hedgy/open-shaders/blob/d7a1b093fd34edea2506d27323d755d41b362aff/src/Features/DX12/DX12Resources.h): Shape, PreparedMaterialSource, Tile/Grid publications.
- [DX12NativeAccelerationWorker.cpp](https://github.com/edgy-the-hedgy/open-shaders/blob/d7a1b093fd34edea2506d27323d755d41b362aff/src/Features/DX12/DX12NativeAccelerationWorker.cpp): acceleration scheduling and budget deferral.
- [NativeMaterialEvaluation.h](https://github.com/edgy-the-hedgy/open-shaders/blob/d7a1b093fd34edea2506d27323d755d41b362aff/src/Features/NativePBR/NativeMaterialEvaluation.h): path-keyed texture reuse, allocation/staging accounting.
- [MaterialResidency.h](https://github.com/edgy-the-hedgy/open-shaders/blob/d7a1b093fd34edea2506d27323d755d41b362aff/src/Features/NativePBR/MaterialResidency.h): completed texture publications.
- [GpuMaterialAbi.h](https://github.com/edgy-the-hedgy/open-shaders/blob/d7a1b093fd34edea2506d27323d755d41b362aff/src/Features/NativePBR/GpuMaterialAbi.h): fixed 256-texture pool and semantic role restrictions.
- [VideoMemoryBudget.h](https://github.com/edgy-the-hedgy/open-shaders/blob/d7a1b093fd34edea2506d27323d755d41b362aff/src/Features/DX12/VideoMemoryBudget.h): DXGI budget policy with 4% headroom at inspected revision.

These observations are not proof of the cause of VRAM exhaustion.

## Integrated cooking

The approved first production workflow is an Open Shaders Cooker tab, explicit main-menu cooking against the effective game profile, atomic archive publication and next-launch activation. Engine resource and plugin access belongs in the Open Shaders host adapter, not NativeCookerCore. See [host integration](host-integration.md) for the newer Vol2 audit and identity correspondence requirement.

## Acquisition

Engine static reference -> winning mesh and exact shape identity/revision -> archive lookup -> existing asynchronous acquisition scheduler -> canonical resource allocation/request -> fence completion/state transition -> immutable native scene/material publication.

For covered assets avoid redundant NIF parsing, CPU vertex conversion and DX11 native-shading acquisition. Instance-local transforms and overrides remain runtime-owned. Uncovered assets use the existing native preparation path, not DX11 shading fallback. Stale/incompatible archives and missing resources have explicit state and diagnostics; never publish unverified data as ready.

NativeScene and NativePBR share one authoritative native resource namespace, with independent geometry/material/texture revisions. Prefer acceleration-owned scene information; discovery of missing metadata must populate that same namespace. Keep descriptors/GPU virtual addresses out of the archive. Do not add a parallel scene preparation service.

## Physical resource optimization

Deduplicate compatible allocations by canonical payload and resource/view compatibility, not path alone. Share geometry streams and compatible BLAS across repeated placements and cells; keep placement transforms in TLAS instances. Build BLAS on the active device, compact where appropriate, reuse scratch with fence-safe scheduling and suballocate buffers where it demonstrably reduces overhead. Do not serialize BLAS.

Make full source mip chains independently addressable. Start with actual reduced-resolution allocations, fence-safe mip promotion/demotion and correct sampling/LOD semantics; evaluate reserved/tiled resources later. SRV mip clamping on a fully allocated resource does not reclaim its memory. Account for replacement overlap and staging peaks. Prioritize visible, nearby, reflection-relevant and widely shared resources; use hysteresis and avoid thrashing.

## Global byte budget

Extend existing budget/residency infrastructure rather than introduce competing owners. Coordinate admission of textures, geometry, BLAS/TLAS/scratch and transient/frame allocations through a common reservation policy. Query current DXGI local budget and usage, account for existing native and DX11 allocations without double-counting, reserve headroom for fluctuations and track pending/in-flight/retired bytes until fences complete. Unknown budget is not permission for unbounded allocation. Use actual D3D12 allocation requirements rather than compressed archive sizes.

Evict unused unreferenced allocations first, demote distant high mips, reduce prefetch, retire unused geometry/BLAS and defer nonessential acquisitions under pressure. Protect in-flight and actively referenced resources. No fixed resource-count cap as a substitute for byte budgeting; expand the actual descriptor ABI deliberately to support the new namespace.

## DX11 resource duplication

Native Cooker cannot independently prevent the engine from allocating DX11 copies. Preserve resources needed by DX11 visibility/alpha/displacement and forward inputs; native shading exclusively consumes native material resources. Reducing unnecessary engine texture acquisition requires a separately coordinated integration and coverage audit. DX12-off parity with upstream remains mandatory.

## Measurements

Separate disk bytes, canonical payload bytes, allocated local VRAM, system memory, staging, BLAS, DX11 duplicates, descriptors and retirement overlap. Record budget/usage, residency hits/misses, mip state, upload latency, peak allocation, frame timings and visual fidelity on representative profiles. No predicted improvement is a measured result.
