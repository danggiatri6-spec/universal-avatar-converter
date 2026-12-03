# Development Roadmap

## Phase 0 — Foundation

- [x] Create independent repository.
- [x] Define initial C++17 core model.
- [x] Add structural and cross-reference validation.
- [x] Add initial JSON schema envelope.
- [x] Add Windows and Linux CI workflow.
- [ ] Add serialization and full nested schema validation.

Acceptance: clean CMake configure/build and passing core tests on Windows and Linux.

## Phase 1 — Second Life animation conversion (highest priority)

- [x] Implement bounded SL/OpenSim .anim 1.0 binary reader/writer with parse-write-parse tests.
- [x] Model SL animation metadata: duration, loop range/flag, ease-in/out, emote/hand pose, base priority and per-joint priority.
- [x] Preserve raw quantized per-joint rotation and position key streams; provide decoded quaternion/position sample projection without discarding source values.
- [x] Preserve native constraint/IK records structurally and validate core loop/ease/joint/constraint invariants.
- [x] Expose SL quantized key dequantization helpers and a native .anim file adapter.
- [x] Define portable UAF AnimationClip/AnimationTrack structures and project SL rotation/translation channels into them while preserving native SL metadata separately.\n- [x] Import BVH hierarchy, End Sites, OFFSET, CHANNELS, frame timing and position/Euler rotation samples into UAF.
- [x] Bound BVH input bytes, joint count (including End Sites), and total motion sample values; reject duplicate joint names.\n- [ ] Export BVH.\n- [x] Add an explicit, versioned BVH-to-classic-SL joint-name mapping profile and UAF track remapping.\n- [ ] Apply verified coordinate conversion and rest-pose retargeting before claiming animation compatibility.
- [ ] Add golden fixtures from legally usable sample animations and byte-level round-trip tests.
- [x] Add exact native joint-name binding from SL animation channels to the built-in SL skeleton; unmatched channels remain preserved and are explicitly reported.\n- [ ] Add conversion reports for unsupported Bento joints, constraints, root translation and target-format losses.

Acceptance: BVH imports and explicit joint mapping are structurally validated, and known .anim fixtures decode correctly; SL metadata and per-joint channels survive UAF round trips; output .anim is structurally validated and size/length limits are checked.

## Phase 2 — glTF / GLB round trip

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

## Phase 3 — Conversion and compatibility engine

- Coordinate-system and unit conversion.
- Skeleton mapping profiles.
- UV-set mapping and texture baking.
- Material mapping.
- Morph mapping.
- Feature-loss report and user override policy.

Acceptance: every conversion transformation is explicit, testable and recorded.

## Phase 4 — VRM

- Support VRM 0.x and VRM 1.0 as distinct versions.
- Preserve humanoid mapping, expressions, look-at, spring-bone and material extension data.
- Test round trips separately for each version.

## Phase 5 — MakeHuman and DAZ

- MakeHuman: mesh, UV, skeleton, MHMAT and TARGET workflows.
- DAZ: document/asset relationship inspection, geometry, UV, materials, rigging and morph assets.
- Keep native extensions when a concept has no portable UAF equivalent.

## Phase 6 — Second Life avatar/mesh integration

- Research and implement lawful asset import paths.
- Support classic avatar texture/bake channels, BoM-related metadata and rigged mesh where available.
- Preserve platform-specific skeleton and material conventions.
- Never bypass permissions or access controls.

## Phase 7 — Desktop application and distribution

- Qt 6 desktop UI.
- Asset inspector, mapping editor, preview and batch conversion.
- Windows x64 portable ZIP first; macOS and Linux later.
- Reproducible builds and dependency/license notices.


## Phase 1B — Built-in Second Life avatar resources

- [x] Bundle the official classic avatar skeleton XML (133 declared bones, 26 collision volumes; includes extended/Bento definitions).
- [x] Bundle the official avatar appearance definition XML (shape/deformation parameters and attachment points).
- [x] Add a versioned classic-avatar profile manifest and provenance/license notice.
- [x] Package resources beside CMake build output and install them with the application.
- [x] Implement a defensive base-mesh .llm reader and UAF import adapter (LOD and full packed-weight expansion remain pending).
- [ ] Extract and validate the official per-vertex UV coordinates; add UV-island visualization and texture-region metadata.
- [ ] Bundle permitted base mesh resources with complete per-file provenance and license checks.
- [ ] Add selectable profiles for classic SL, Bento/extended SL and OpenSimulator variants.\n- [x] Parse the built-in Linden skeleton XML into a UAF Skeleton, including 133 joints, parent hierarchy, local transforms, aliases/support metadata and 26 collision-volume records.\n- [x] Load the versioned classic SL profile manifest and skeleton transactionally into an AvatarDocument.

Acceptance: a clean installation can load a versioned built-in SL profile, enumerate its skeleton and collision volumes, and inspect the head/body base meshes and UVs without requiring users to locate viewer files manually.

- [x] Add opt-in local bind-pose rotation correction and conservative BVH-to-SL translation-channel handling.
- [ ] Verify BVH/SL axis conventions and animation rotation semantics against viewer source and golden fixtures.
