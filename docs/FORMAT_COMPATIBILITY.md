# Format Compatibility Matrix

This matrix describes implementation status, not theoretical format capability.

| Format | Import status | Export status | Notes |
|---|---|---|---|
| glTF 2.0 / GLB | Partial — geometry, materials, morphs, skin and scene graph import | Not implemented | Scene nodes, local transforms, mesh instances, named scenes and active scene; animation and embedded payloads remain unsupported |
| VRM 0.x | Planned | Planned | Must preserve VRM-specific humanoid and expression data |
| VRM 1.0 | Planned | Planned | Separate adapter profile from VRM 0.x |
| DAZ Studio | Research required | Research required | Native asset/document relationships need dedicated inspection |
| MakeHuman | Planned | Planned | MHMAT, MHCLO and TARGET are separate concerns |
| Second Life .anim 1.0 | Partial — native binary codec and file adapter | Partial — native binary codec and file adapter | Preserves metadata, raw per-joint key streams and constraints; skeleton mapping and full viewer semantic validation remain pending |
| FBX | Planned | Planned | Evaluate a maintained SDK/library and its license before implementation |
| OBJ | Planned | Planned | Geometry and UV subset; no native rig or morph support |

## Current glTF implementation limits

The importer uses cgltf 1.15 and remains import-only. It imports mesh geometry, materials, morph deltas, skeletons, joint hierarchy, inverse bind matrices, vertex influence sets, scene-node hierarchy, node-local transforms, mesh-instance references and scene roots. Animation, embedded image extraction, unknown extension preservation, complete multiple-skin mesh instancing semantics and export are not implemented. Unsupported features are recorded in a conversion report rather than presented as full compatibility.


## Built-in SL avatar resources

The classic SL profile currently includes the viewer-sourced `avatar_skeleton.xml` and `avatar_lad.xml` definitions, plus a versioned manifest. It declares the viewer skeleton's 133 bones and 26 collision volumes and describes the classic head, upper-body and lower-body UV texture regions. Official `.llm` mesh binaries and extracted UV arrays are not yet bundled, so the base geometry/UV portion is not complete. See [SL avatar profile](SL_AVATAR_PROFILE.md).
