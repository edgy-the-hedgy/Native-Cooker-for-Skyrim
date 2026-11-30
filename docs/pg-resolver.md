# PG root resolver — first executable milestone

This stage inventories candidate static assets; it does not parse NIFs, certify geometry eligibility, resolve the dependency graph or produce an archive.

## Build (Windows x64)

Requires Visual Studio 2022 with Desktop development with C++, Windows SDK, CMake 3.25+, and nlohmann_json 3.12+ installed as a CMake package. Example with an existing vcpkg installation (classic mode):

```powershell
vcpkg install nlohmann-json:x64-windows
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
```

The JSON library is an external dependency, not vendored; see [upstream license and third-party notices](https://github.com/nlohmann/json/blob/v3.12.0/LICENSE.MIT). SHA-256 uses Windows CNG; CRC32 uses the standard reflected IEEE polynomial. No legacy companion code is imported. The repository's own license is not selected by this milestone.

## Run

```powershell
.\build\Release\native-cooker.exe resolve-pg --data "D:\Skyrim Special Edition\Data" > roots.jsonl
$LASTEXITCODE
```

Use PowerShell 7.4+ or another byte-preserving stdout redirect for the UTF-8 JSON-lines report. Keep reports local: they contain paths, package provenance and source hashes. The caller supplies an effective, stable Data directory; do not deploy or modify mods during the inventory. The resolver performs read-only source access and streams file hashing in fixed-size blocks. JSON metadata is held in memory, not the whole asset payload set.

## Supported schema and evidence

- Historical PG path-to-object diff schema with unsigned `crc32patched`, as verified in [PgAssets.cs](https://github.com/edgy-the-hedgy/open-shaders/blob/5057289251f41413f01d6f54bc8b1c65e925e9a7/tools/dx12-resources-prep/PgAssets.cs). Schema is recognized structurally; no claim of compatibility with every current PG version.
- Historical Vortex deployment object with `files[].relPath` and `files[].source`. The diff's declared package identifies candidate generated NIF duplicates under `meshes/_pgpatcher_dups/`. This is declared provenance, not independent proof of generated source content.
- Effective loose files including Vortex hardlinks. External symlink/junction targets, MO2-specific virtual filesystem integration, BSA winners, case-sensitive Data directories and concurrent deployment are not supported. No broad Data scan, no unrelated roots.
- Paths are normalized using Windows invariant lowercasing, slash normalization and strict relative path validation. Duplicate JSON keys and invalid manifest structure are fatal. Normalized duplicate diff paths and conflicting deployment sources are ambiguous; no last-wins guess.

## Report

Version 0.5.0 uses report schema 3. Host-generated PG evidence and per-shape material variants are reported where supplied; CLI does not claim authoritative plugin or generated-root coverage. Cancellation produces an explicitly incomplete summary and exit 3. The header identifies the provider profile label/fingerprint instead of a physical Data directory. Source state and provenance are reported separately; absent loose files are unresolved rather than globally missing. Validated DDS records use dds_validated. The standalone command syntax is unchanged. See [host integration](host-integration.md).

Header identifies report schema/stage and whether generated duplicate provenance is available. One sorted root record follows for each diff root and supported deployment-linked candidate. Each reports origin, status, declared source package where known, expected/actual CRC32 where available, and SHA-256/byte count when hashing succeeds. SHA-256 is a source digest, not a cooked resource identity.

`crc_verified` means the effective bytes match PG's CRC32 expectation; it does not prove static shape support. `deployment_linked_unverified_content` means a generated duplicate is associated with the declared PG deployment, but lacks an expected hash. It is not certified for cooking until validated further. Other states describe missing, ambiguous, unsupported, changed or unreadable sources. Conflicting duplicate candidates not rooted by the diff are counted but not admitted.

Exit 0 means supported inventory processing completed without identified missing/ambiguous roots or unavailable generated-duplicate provenance. Exit 2 means incomplete inventory; exit 1 means fatal input/output or schema error. A complete root inventory does not imply a complete PG dependency closure. The report always marks dependency closure and archive production false.

## Shape inspection

The separate `inspect-pg` command adds SSE shape-level metadata and loose DDS dependency acquisition to this root inventory. See [NIF inventory](nif-inventory.md). It does not change the behavior of `resolve-pg`.

## Next scope

Select a NIF parser and plugin/BSA resolution strategy with license/provenance review. Resolve exact static shape identities, texture/material dependencies and TXST overrides from verified roots. Extend the resolver only with supported winner evidence. Validate generated asset provenance against actual PG output where possible. Do not publish a cooked archive until the geometry/material/texture vertical slice and storage contract exist.

No build or runtime verification has been performed in the connected-repository editing environment.
