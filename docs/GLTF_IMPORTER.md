# glTF / GLB Importer — Current Scope

The glTF adapter uses **cgltf 1.15**, an MIT-licensed single-header parser. The dependency is fetched at configure time from its upstream version tag. Its license notice is included in `third_party/licenses/cgltf-LICENSE.txt`.

## Implemented import

- glTF 2.0 JSON and GLB container parsing, including external buffer loading.
- Triangle-list positions, normals, tangents, indices and every `TEXCOORD_n` vertex UV set.
- Metallic-roughness material factors, supported texture-role references and selected scalar properties.
- Morph target POSITION and NORMAL deltas.
- Skin definitions, stable UAF skeleton/joint IDs, joint parent relationships, node-local joint matrices and inverse bind matrices.
- `JOINTS_n` / `WEIGHTS_n` influence sets, including multiple numbered sets; non-unit positive weight totals are normalized and recorded in the conversion report.
- General glTF scene nodes with stable IDs, parent relationships, local transforms, mesh-instance references and per-node skin associations.
- Named scenes, scene root-node lists and the active scene.
- UAF structural validation before the output document is committed.

## Explicitly unsupported / reported

- A single source mesh instanced with different skins. The scene nodes retain their per-instance skin associations, but primitive-level influence mapping is ambiguous; weights are not assigned to an arbitrary skeleton.
- General scene-node world transforms are not precomputed; node-local transforms are preserved.
- Embedded image payload extraction. An identifiable embedded-buffer-view URI is retained, but image bytes are not yet copied into UAF.
- Animation clips, advanced material extensions, custom vertex attributes, vertex colors, cameras and non-triangle topology.
- Unknown glTF extension payload preservation.

Every unsupported item is added to `ConversionReport`. Import fails if parsing, buffer loading, glTF validation, attribute decoding or UAF validation fails.

## Build

The default CMake configuration enables the glTF adapter and downloads cgltf 1.15. Set `-DUAC_ENABLE_GLTF=OFF` to build only the dependency-free UAF core.

## Important limitation

This is a partial importer, not a complete glTF implementation and not a round-trip converter. Export is intentionally unavailable and returns an explicit error. Animation, embedded assets, unknown extension JSON preservation, full instancing semantics and export remain planned work.
