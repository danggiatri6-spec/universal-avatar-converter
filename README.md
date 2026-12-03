# Universal Avatar Converter

A standalone, cross-platform desktop application and conversion framework for interoperable avatar assets.

## Project goal

Convert avatar assets between Second Life, DAZ Studio, VRM, MakeHuman, glTF/GLB and additional formats through a documented **Universal Avatar Format (UAF)** intermediate representation.

The project is designed around preservation, explicit conversion reports, and format-specific adapters. It does not promise lossless conversion where source and target formats have different capabilities.

## First milestone

1. Define the UAF document model and JSON schema.
2. Establish a portable C++ core and automated tests.
3. Add glTF/GLB import and export as the first complete interchange path.
4. Add validation and conversion-loss reporting.
5. Implement DAZ, VRM, MakeHuman and Second Life adapters incrementally.

## Architecture

- `src/core`: format-independent avatar data model.
- `src/formats`: source and target format adapters.
- `src/conversion`: mapping, coordinate conversion and conversion pipelines.
- `src/validation`: structural and semantic validation.
- `schemas`: versioned UAF JSON schema.
- `docs`: architecture, format contracts, decisions and roadmap.

## Design principles

- Preserve source provenance and format-specific extension data.
- Never silently discard unsupported features.
- Keep geometry, UV sets, materials, textures, skeletons, skin weights, morphs, expressions, animation and physics as separate concepts.
- Distinguish a missing value from a default value.
- Use stable IDs rather than relying on array order or display names.
- Keep format adapters independent; adapters communicate through UAF.
- Record units, coordinate system, axis conventions and bind-pose information explicitly.

## Build

The initial core uses standard C++17 and CMake. Qt 6 desktop UI and format libraries will be added in later milestones.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Status

Early architecture foundation. No production format adapter is claimed complete yet.

## Licensing

A project license will be selected after reviewing the licenses of planned dependencies and the intended distribution model. Third-party avatar assets remain subject to their own licenses and permissions.


## Current glTF importer milestone

The first import-only glTF 2.0 / GLB adapter is implemented using MIT-licensed cgltf 1.15. It currently imports core triangle geometry, vertex attributes, UV sets, metallic-roughness material data and morph position/normal deltas. Unsupported features are recorded in a conversion report. See [GLB importer scope](docs/GLTF_IMPORTER.md). Skinning, scene transforms, animation, embedded image extraction, extension preservation and export are still pending.


## Built-in Second Life avatar profile

The repository now packages the official viewer's classic avatar skeleton and appearance definition under `resources/sl/`. CMake copies these resources beside the build output and installs them under `resources/sl`. The profile manifest records the source revision, skeleton metadata, classic head/upper-body/lower-body texture regions and the intended mesh/UV sources. The legacy `.llm` base meshes are **not yet bundled**; extracting their geometry and per-vertex UVs is the next resource milestone. See [SL avatar profile](docs/SL_AVATAR_PROFILE.md).
