# Effective asset resolution

## Evidence

[PgAssets.cs](https://github.com/edgy-the-hedgy/open-shaders/blob/5057289251f41413f01d6f54bc8b1c65e925e9a7/tools/dx12-resources-prep/PgAssets.cs) reads Vortex deployment metadata and validates effective loose PG meshes. [TextureSources.cs](https://github.com/edgy-the-hedgy/open-shaders/blob/5057289251f41413f01d6f54bc8b1c65e925e9a7/tools/dx12-resources-prep/TextureSources.cs) consults archive INI entries and plugin applicability, extracts a unique matching BSA source or an enabled loose file, and reports ambiguous archive precedence instead of guessing. [Later Program.cs](https://github.com/edgy-the-hedgy/open-shaders/blob/8939df53ebf841721f1fd40993084c96dcaac03c/tools/dx12-resources-prep/Program.cs) builds a Mutagen SkyrimSE plugin environment and enumerates applicable BSA archives in reverse order for mesh lookup. This does not prove exact game precedence or MO2 support.

## Required design

Capture a single coherent profile snapshot: game version, enabled mods and plugins, effective Data view, INI archive settings, PG version/output fingerprint and relevant asset source revisions. Provide adapters for deployed Vortex and MO2 virtual filesystem profiles; validate both against actual observed winners, including profile-specific INIs and overwrite output. A user-specified effective Data view is useful where a manager integration is unavailable. Do not confuse plugin load order with loose asset priority.

Index eligible archives once, then resolve normalized case-insensitive game paths with explicitly validated precedence. Avoid extracting whole archives. Reject traversal, absolute paths, malformed headers and excessive sizes with clear diagnostics. Resolve plugin TXST/alternate textures and material variations independently of base NIF paths. Keep provenance for the winning source and optional diagnostic candidates, not duplicate cooked loser payloads.

## Acceptance

Fixtures for loose/loose, loose/BSA, BSA/BSA conflicts, disabled plugins, PG-generated meshes, stale CRC, missing files, MO2 overwrite and Vortex deployment. Test case/separator normalization and archive precedence with representative installations. A change in effective bytes must change the source revision, even if timestamps are unchanged. An ambiguous required winner prevents complete-coverage certification.
