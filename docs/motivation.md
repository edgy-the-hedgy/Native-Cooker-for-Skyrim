# Motivation

## Problem

Skyrim's rendering and asset ecosystem predates native D3D12 resource ownership. A native renderer that discovers material textures from DX11 resources may need shared handles, copies, fences and lifetime coordination. Repeating deterministic asset interpretation during gameplay also creates unnecessary CPU work.

## Direction

Native Cooker prepares the resolved mod profile offline. A native consumer can identify static resources through stable logical IDs, load cooked texture subresources into its own D3D12 allocations and publish them through its own residency system. DirectStorage is a transport, not the material or scene authority.

For Open Shaders Full Native, the desired path is: engine/FXC draw identity -> native material identity -> native texture identity -> archive request -> native resource publication. Acceleration-owned scene data should be authoritative when available; identity discovery for missing data should populate the same native namespace. Native shading must not need to reacquire archive-covered textures through DX11.

## Limits

This is an architectural objective, not a measured improvement. DX11 alpha-test and displacement visibility, forward effects and unrelated frame bridges may still need resources. Suppressing original engine texture creation is a separate integration investigation. DirectStorage still requires completion tracking, GPU state management, and residency budgets. The cooker cannot eliminate those responsibilities.

Keep Open Shaders DX12-off behavior unchanged. No runtime companion or world atlas is proposed.
