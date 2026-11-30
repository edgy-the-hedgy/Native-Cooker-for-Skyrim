# Project scope

Status: approved direction; implementation and ABI not yet approved.

| Priority | Workstream | Deliverable |
| --- | --- | --- |
| P0 | PG and mod-profile ingestion | Verified graph of winning source assets and dependencies |
| P0 | Static texture compiler | Validated GPU-ready texture descriptions and subresource payloads |
| P0 | Deduplication | Canonical resource identity and aliases |
| P0 | Compact archive | One versioned container, indexed independent read blocks |
| P1 | NIF parsing | Shape-level identities, geometry, shader and texture dependency metadata |
| P1 | Static material classification | Complete static definitions and material variants |
| P2 | Static geometry conversion | Reusable native geometry streams and layout metadata |

Minimal NIF and plugin dependency parsing is a P0 prerequisite; full mesh/material cooking is later. Texture compilation is the principal engineering priority.

## Proposed gates

1. Audit legacy findings and establish a small redistributable or synthetic fixture set. Verify winner resolution and missing/ambiguous dependency reporting.
2. Prove DDS interpretation, subresource layout and lossless round trips on representative BCn, uncompressed, mipmapped, cubemap and array textures.
3. Compare canonical deduplication and request block packing on representative mod profiles. Report disk bytes, padded upload bytes, metadata, unique resident resource bytes and request costs.
4. Build an archive validator and a small D3D12/DirectStorage consumer proof. Verify resource creation, loading, completion, readback and reference sampling.
5. Specify a versioned identity and texture publication contract with Open Shaders. Prove covered native textures can bypass DX11 acquisition and preserve rendering fidelity.
6. Expand static material and geometry cooking only after texture-path acceptance.

## Out of scope initially

Runtime renderer, scene residency implementation, world/cell preprocessing, atlases, serialized BLAS, character animation, weather simulation, runtime texture synthesis, engine hooks and modifications to Open Shaders. Consumer integration is a later coordinated project. No language or license selection is implied by the old .NET implementation.
