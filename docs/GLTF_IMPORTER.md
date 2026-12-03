# glTF / GLB Importer — Current Scope

The glTF adapter uses **cgltf 1.15**, an MIT-licensed single-header parser. The dependency is fetched at configure time from its upstream version tag. Its license notice is included in `third_party/licenses/cgltf-LICENSE.txt`.

## Implemented import

- glTF 2.0 JSON and GLB container parsing, including external buffer loading.
- Triangle-list positions, normals, tangents, indices and every `TEXCOORD_n` vertex UV set.
- Metallic-roughness material factors, supported texture-role references and selected scalar properties.
- Morph target POSITION and NORMAL deltas.
- Skin definitions, stable UAF skeleton/joint IDs, joint parent relationships and node-local joint matrices.
- Inverse bind matrices.
- `JOINTS_n` / `WEIGHTS_n` influence sets, including multiple numbered sets; non-unit positive weight totals are normalized and recorded in the conversion report.
- UAF structural validation before the output document is committed.

## Explicitly unsupported / reported

- Scene-node hierarchy and mesh-instance transforms outside the joint-local transforms captured for skeleton joints. Mesh geometry remains in mesh-local coordinates; general node transforms are not baked.
- A single source mesh instanced with different skins. This ambiguous case is reported and weights are not assigned to an arbitrary skeleton.
- Embedded image payload extraction. An identifiable embedded-buffer-view URI is retained, but image bytes are not yet copied into UAF.
- Animation clips, advanced material extensions, custom vertex attributes, vertex colors and non-triangle topology.
- Unknown glTF extension payload preservation.

Every unsupported item is added to `ConversionReport`. Import fails if parsing, buffer loading, glTF validation, attribute decoding or UAF validation fails.

## Build

The default CMake configuration enables the glTF adapter and downloads cgltf 1.15. Set `-DUAC_ENABLE_GLTF=OFF` to build only the dependency-free UAF core.

## Important limitation

This is a partial importer, not a complete glTF implementation and not a round-trip converter. Export is intentionally unavailable and returns an explicit error. General scene graph preservation, animation, embedded assets, unknown extension JSON preservation and export remain planned work.
