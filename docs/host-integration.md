# Host integration — approved architecture

Native Cooker remains an independent project. Open Shaders Full Native is its first intended production host. This change implements NC01 and the byte-source portion of NC02/NC03, not the actual Open Shaders adapter or a frozen binary archive ABI.

## Build and public API

NativeCookerCore is a static CMake library, alias NativeCooker::Core. NativeCooker builds the standalone executable by default when configured at the top level; the CLI is optional when included as a subproject. Public headers are include/NativeCooker/AssetProvider.h and Inventory.h. The core has no SKSE, engine or Open Shaders dependencies. It retains Windows/MSVC, CNG, DXGI format identifiers and nlohmann/json.

The host implements IAssetProvider. open receives a normalized Data-relative UTF-8 path and returns ready, missing, unresolved, ambiguous, unsupported or unreadable. Ready requires an owned seekable binary stream, exact length, provenance when known and a callable revision check. The same stream is passed into NIF and DDS parsing and hashing; no filesystem path is required by the compiler. Source reads are serialized for now. A host must provide effective winning bytes, never silently substitute other assets. A ready stream must remain stable while in use; a failing revision check prevents valid publication. The current report is diagnostic only.

profile identifies the session snapshot; profile_is_current checks its validity. The loose CLI adapter does not supply a verified profile fingerprint and requires stable deployment. Archive publication will require a verified fingerprint, dependency revisions and effective override identities. Material override enumeration and authoritative generated PG-root enumeration remain unimplemented; do not claim full coverage. Historical Vortex manifest support remains for current diagnostic inventories.

## Open Shaders host

Source audit: [Vol2 cf32200](https://github.com/edgy-the-hedgy/open-shaders/commit/cf32200e5ffa4aaf3aa59b4ff350ae7b462a54ca).

- DX12Control: Cooker tab alongside existing Resources/Settings/Dev. Explicit Analyze/Cook/Cancel, status and diagnostics, profile-specific archive selection. Full cooking at the main menu only.
- DX12Resources::DataLoaded: effective profile availability and archive discovery. No cooking or extra dependencies when DX12 is disabled.
- NativeMaterialEvaluation::LoadTexture already uses BSResourceNiBinaryStream and DirectXTex. Investigate effective engine resource access for NIF/DDS streams; verify thread affinity and winning source semantics before use. Marshal engine-only metadata capture to the appropriate thread, pass owned bytes or lifetime-safe streams to bounded CPU work.
- ScenePrepWorker already enumerates unattached placements and uses BSModelDB::Demand. Extend existing preparation to resolve archive geometry, not a parallel scene service. Raw NIF bytes are preferred cooker input over demanding thousands of engine objects.
- NativeAcquisition::Coordinator, NativePBR and NativeAcceleration remain publication/residency owners. Cooked resources are not a separate shading path.
- Shape block ID and engine traversal ordinal differ: validate correspondence including hierarchy, source revision and shape signature. Never substitute ordinal for NIF block identity.
- Capture relevant effective TXST/material overrides from the loaded plugin context with explicit revisions. Do not infer missing override evidence.

## Lifecycle

Run PG normally; launch Skyrim through the mod manager; analyze and cook explicitly at the main menu. Bound CPU, RAM and temporary disk use; do not use dedicated VRAM for cooking by default. Cancellation, progress, source snapshots and main-menu lifetime must be enforced by the eventual host. Publish validated profile-specific archives atomically and activate on the next game launch initially. Do not overwrite an active archive. Ordinary runtime loads only a lightweight archive reader target once the binary ABI is established.

## Sequencing

1. Reusable core and host source contract (implemented at source level).
2. Effective host profile, PG provenance, generated-root and plugin override contracts; engine API/thread safety review.
3. Geometry/material/texture compilation and canonical archive writer; separate lightweight reader.
4. Open Shaders pinned dependency integration after licensing compatibility is established, then menu and lifecycle.
5. Extend current preparation, resource identity, residency and DirectStorage transport. Preserve DX12-off parity and native runtime preparation for uncovered assets.

No independent standalone BSA/plugin resolver is required before the integrated path. No runtime companion, IPC, alternative scene system or DX11 shading fallback. License compatibility, engine API validation, binary ABI and Windows build remain pending. This repository has not modified Open Shaders.
