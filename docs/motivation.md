# Motivation

Skyrim's rendering and asset ecosystem predates native D3D12 resource ownership. Repeated runtime mesh parsing, material discovery, DX11 texture acquisition and duplicated static resources increase CPU work and memory pressure.

Native Cooker prepares only the resolved dependency closure rooted in effective PG output. Geometry, material recipes and textures are compiled offline as one foundation. The renderer can identify and load canonical resources directly into native D3D12 allocations, share compatible geometry/BLAS and texture allocations, and manage mip-aware residency. DirectStorage is a transport, not the scene or material authority.

For Open Shaders Full Native, the goal is: engine static reference/visibility identity -> authoritative native scene/material identity -> archive resource request -> budgeted native publication. Acceleration-owned scene information takes priority; missing metadata discovery populates the same namespace. Covered native shading must not reacquire resources through DX11.

This is an architectural objective, not a measured improvement. DX11 visibility and forward inputs may still require their own resources. Suppressing unnecessary original engine texture allocations requires separate integration. DirectStorage still requires completion tracking, resource states, residency budgeting and correct descriptors.

Keep DX12-off behavior unchanged. No runtime companion, world atlas or cell-specific resource duplication.
