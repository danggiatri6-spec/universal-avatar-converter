# Development Roadmap

## Phase 0 — Foundation (current)

- [x] Create independent repository.
- [x] Define initial C++17 core model.
- [x] Add structural validation API.
- [x] Add initial JSON schema envelope.
- [ ] Add CI build and test workflow.
- [ ] Add serialization and schema validation.

Acceptance: clean CMake configure/build and passing core tests on Windows and Linux.

## Phase 1 — glTF / GLB round trip

- Import meshes, indexed attributes, UV sets, materials, textures, skins, inverse bind matrices, morph targets and animations.
- Export supported UAF features to glTF/GLB.
- Preserve unknown extensions where safe.
- Compare re-imported geometry, topology, skinning and morph data within documented tolerances.

Acceptance: deterministic fixture-based round-trip tests and a conversion report.

## Phase 2 — Conversion and compatibility engine

- Coordinate-system and unit conversion.
- Skeleton mapping profiles.
- UV-set mapping and texture baking.
- Material mapping.
- Morph mapping.
- Feature-loss report and user override policy.

Acceptance: every conversion transformation is explicit, testable and recorded.

## Phase 3 — VRM

- Support VRM 0.x and VRM 1.0 as distinct versions.
- Preserve humanoid mapping, expressions, look-at, spring-bone and material extension data.
- Test round trips separately for each version.

## Phase 4 — MakeHuman and DAZ

- MakeHuman: mesh, UV, skeleton, MHMAT and TARGET workflows.
- DAZ: document/asset relationship inspection, geometry, UV, materials, rigging and morph assets.
- Keep native extensions when a concept has no portable UAF equivalent.

## Phase 5 — Second Life

- Research and implement lawful asset import paths.
- Support classic avatar texture/bake channels, BoM-related metadata and rigged mesh where available.
- Preserve platform-specific skeleton and material conventions.
- Never bypass permissions or access controls.

## Phase 6 — Desktop application and distribution

- Qt 6 desktop UI.
- Asset inspector, mapping editor, preview and batch conversion.
- Windows x64 portable ZIP first; macOS and Linux later.
- Reproducible builds and dependency/license notices.
