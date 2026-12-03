# glTF / GLB Importer — Initial Scope

The first glTF adapter uses **cgltf 1.15**, an MIT-licensed single-header parser. The dependency is fetched at configure time from its upstream version tag. Its license notice is included in `third_party/licenses/cgltf-LICENSE.txt`.

## Implemented import

- glTF 2.0 JSON and GLB container parsing, including external buffer loading.
- Triangle-list positions, normals, tangents and index buffers.
- Every `TEXCOORD_n` vertex UV set.
- Metallic-roughness material factors, supported texture-role references and selected scalar properties.
- Morph target POSITION and NORMAL deltas.
- UAF structural validation before the output document is committed.

## Explicitly unsupported / reported

- Skinning attributes, skeletons and inverse bind matrices.
- Animation clips.
- Scene node transforms and instancing. Geometry is retained in mesh-local coordinates; node transforms are not baked.
- Embedded image payload extraction. An identifiable embedded-buffer-view URI is retained, but the image bytes are not yet copied into UAF.
- Advanced material extensions, custom vertex attributes, vertex colors and non-triangle topology.
- Unknown glTF extensions.

Every unsupported item is added to `ConversionReport`. Import fails if parsing, buffer loading, glTF validation, attribute decoding or UAF validation fails.

## Build

The default CMake configuration enables the glTF adapter and downloads cgltf 1.15. Set `-DUAC_ENABLE_GLTF=OFF` to build only the dependency-free UAF core.

## Important limitation

This is a first import milestone, not a complete glTF implementation and not a round-trip converter. Export is intentionally unavailable and returns an explicit error. Rigging, embedded assets, animation, extension preservation and export remain planned work.
