# Development Roadmap

## Phase 0 — Foundation

- [x] Create independent repository.
- [x] Define initial C++17 core model.
- [x] Add structural and cross-reference validation.
- [x] Add initial JSON schema envelope.
- [x] Add Windows and Linux CI workflow.
- [ ] Add serialization and full nested schema validation.

Acceptance: clean CMake configure/build and passing core tests on Windows and Linux.

## Phase 1 — glTF / GLB round trip

- [x] Integrate cgltf 1.15 under its MIT license.
- [x] Import triangle-list geometry, normals, tangents, indices and TEXCOORD_n sets.
- [x] Import metallic-roughness material factors and texture references.
- [x] Import POSITION and NORMAL morph deltas.
- [x] Import skin definitions, joint hierarchy and inverse bind matrices.
- [x] Import JOINTS_n / WEIGHTS_n influence sets and normalize non-unit weights with a report finding.
- [x] Add deterministic static and skinned GLB fixture tests.
- [x] Add UAF scene nodes, acyclic hierarchy validation, local transforms, mesh instances, scene roots and active scene.
- [x] Import glTF scene-node hierarchy and scene definitions.
- [ ] Extract embedded images into UAF-owned asset payloads.
- [ ] Preserve unknown extension JSON and implement animation import.
- [ ] Export supported UAF features to glTF/GLB.
- [ ] Add round-trip comparisons for geometry, topology, skinning, scene graph and morph data.

Acceptance: deterministic fixture-based import/export tests and a complete conversion report. Current implementation is import-only; it is not a complete round-trip adapter.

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
