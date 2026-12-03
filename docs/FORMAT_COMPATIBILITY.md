# Format Compatibility Matrix

This matrix is a roadmap, not a claim that the adapters are already implemented.

| Format | Geometry | UV / textures | Skeleton / skinning | Morphs / expressions | Special concerns |
|---|---|---|---|---|---|
| glTF / GLB 2.0 | Native | Native | Native | Morph targets | Extensions and animation variants |
| VRM 0.x | glTF base | glTF materials plus VRM metadata | Humanoid mapping | BlendShape / expressions | Version-specific VRM extensions |
| VRM 1.0 | glTF base | MToon and material extensions | Humanoid | Expressions, look-at | Spring Bone and version-specific semantics |
| DAZ Studio | Multiple source asset forms | Shader and image maps | DAZ rigging and weight maps | Morph assets | DSON/DUF/DSF relationships, product dependencies and licensing |
| MakeHuman | Mesh export and native project assets | MHMAT and image assets | MakeHuman skeletons | TARGET morph system | Proxy definitions and asset pack licenses |
| Second Life | Classic avatar and mesh asset paths | Classic bake channels and BoM | SL skeleton and rigged mesh | Shape parameters and supported facial controls | Permissions, asset acquisition, bake channels and platform-specific constraints |
| FBX | Native via ecosystem tooling | Material-dependent | Native | Blend shapes | SDK/toolchain differences and version variance |
| OBJ | Static geometry | MTL and image references | Not standardized | Not standardized | No standard skeleton, skinning or morph support |

## Adapter maturity levels

- Planned: no adapter implementation.
- Experimental: reads a limited subset; no production guarantees.
- Partial: documented feature subset with tests.
- Stable: round-trip and regression tests cover declared support.

## Conversion report categories

Each conversion result must classify every relevant feature as:
- preserved;
- converted;
- approximated;
- unsupported;
- omitted by user choice.

## Initial priority

1. glTF/GLB import and export.
2. UAF validation and round-trip tests.
3. VRM 1.0 and 0.x metadata handling.
4. MakeHuman assets.
5. DAZ source assets.
6. Second Life asset and bake-channel support.

The order is a technical implementation sequence, not a statement of product importance. SL remains a first-class target, but its platform-specific asset and permission model needs dedicated research and lawful test assets.
