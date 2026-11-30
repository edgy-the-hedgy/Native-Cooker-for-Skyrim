# SSE NIF metadata and dependency inventory

This is a deliberately narrow read-only milestone, not a production NIF compiler. No compiled archive or static eligibility is certified.

## Usage

```powershell
.\build\Release\native-cooker.exe inspect-pg --data "D:\Skyrim Special Edition\Data" > inventory.jsonl
```

Build as described in [PG resolver](pg-resolver.md). The command reuses the current PG resolver and only inspects CRC-verified roots. Vortex-linked generated candidates without expected content remain explicitly unadmitted. Source SHA-256 is checked again after reading NIF metadata; the caller must keep deployment stable. A source path, SHA-256 revision and NIF block ID form the shape identity. Names are diagnostics, not identity.

## Supported metadata

- Little-endian Gamebryo 20.2.0.7, user version 12, Bethesda stream 100 (SSE).
- Checked block directory, string table, block ranges and footer root references.
- BSTriShape and BSSubIndexTriShape metadata: block identity, local transform, bounding sphere, vertex descriptor, counts, skin/shader/alpha references.
- BSLightingShaderProperty: authored shader type/flags, UV settings, common emissive/specular/alpha/lighting parameters, ordered BSShaderTextureSet slots.
- NiAlphaProperty flags and threshold.
- Other identified shape types and unsupported or invalid metadata are reported explicitly. Skin/controller evidence is not treated as static.

This reader does not interpret complete vertex/index streams, segment payloads, parent transforms, node traversal, all shader-specific tails, custom PG metadata, effect shaders, animation, or full static eligibility. The listed common shader fields are raw authored metadata, not a classified NativePBR recipe. In particular, unparsed shader tails and uninspected parent controllers prevent static certification.

## Texture dependency acquisition

Only texture paths reached through inspected shape shader references are admitted. Preserve ordered slots, including empty authored values. Accept explicit textures/...dds relative paths and normalize/validate them through the existing resolver. Through the CLI adapter, resolve each unique loose path once, retain source package provenance where unambiguous, and keep shape-to-slot-to-path edges. Source SHA-256 is distinct from the DDS payload digest. Supported loose DDS resources are now validated and receive a conservative canonical candidate identity; see [DDS inventory](dds-inventory.md). Physical deduplication and semantic classification remain pending. Nonexistent loose sources remain unresolved, not missing globally: BSA precedence, plugin TXST overrides and other material dependencies are not implemented in the CLI. The reusable core now accepts host-resolved streams; see [host integration](host-integration.md).

The report contains root records with nested shape metadata, unique sorted texture_dependency records and a summary. A supported metadata inventory is not a complete closure. Exit 2 includes unsupported shapes, unresolved texture paths and unverified generated roots; exit 1 is fatal. dependency_closure_complete and archive_produced remain false.

## Parser and license decision

[Nifly](https://github.com/ousnius/nifly) is GPL-3.0; adopting/linking it requires an explicit project licensing decision and dependency review. No Nifly or legacy companion source was copied or linked. This small native reader uses public NIF format facts (see [NIF format documentation](https://www.niftools.org/nifxml/index.html) and [format schema](https://github.com/niftools/nifxml/blob/develop/nif.xml)), not generated schema code. Full parser selection remains open. No additional library dependency was introduced. Build and representative-file validation are pending.

## Next milestone

Verify this reader against representative actual PG SSE NIFs, decide full-parser licensing/selection, resolve plugin/BSA sources with explicit precedence evidence, then compile complete geometry and material/texture payloads. Do not create a second independent runtime asset namespace.
