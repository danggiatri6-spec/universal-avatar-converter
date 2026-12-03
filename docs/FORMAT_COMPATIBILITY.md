# Format Compatibility Matrix

This matrix describes implementation status, not theoretical format capability.

| Format | Import status | Export status | Notes |
|---|---|---|---|
| glTF 2.0 / GLB | Partial — initial importer implemented | Not implemented | Geometry, UV sets, metallic-roughness material references and morph position/normal deltas; see GLTF_IMPORTER.md |
| VRM 0.x | Planned | Planned | Must preserve VRM-specific humanoid and expression data |
| VRM 1.0 | Planned | Planned | Separate adapter profile from VRM 0.x |
| DAZ Studio | Research required | Research required | Native asset/document relationships need dedicated inspection |
| MakeHuman | Planned | Planned | MHMAT, MHCLO and TARGET are separate concerns |
| Second Life | Research required | Research required | Permission-aware asset workflows only |
| FBX | Planned | Planned | Evaluate a maintained SDK/library and its license before implementation |
| OBJ | Planned | Planned | Geometry and UV subset; no native rig or morph support |

## Current glTF implementation limits

The first importer uses cgltf 1.15 and is import-only. Skinning, node transforms, animation, embedded image extraction, unknown extension preservation and export are not implemented yet. The importer records unsupported features in a conversion report instead of claiming full compatibility.
