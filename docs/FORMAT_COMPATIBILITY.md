# Format Compatibility Matrix

This matrix describes implementation status, not theoretical format capability.

| Format | Import status | Export status | Notes |
|---|---|---|---|
| glTF 2.0 / GLB | Partial — geometry, materials, morphs and basic skin import | Not implemented | Joint hierarchy, inverse bind matrices and JOINTS/WEIGHTS import; general scene transforms and animations remain unsupported; see GLTF_IMPORTER.md |
| VRM 0.x | Planned | Planned | Must preserve VRM-specific humanoid and expression data |
| VRM 1.0 | Planned | Planned | Separate adapter profile from VRM 0.x |
| DAZ Studio | Research required | Research required | Native asset/document relationships need dedicated inspection |
| MakeHuman | Planned | Planned | MHMAT, MHCLO and TARGET are separate concerns |
| Second Life | Research required | Research required | Permission-aware asset workflows only |
| FBX | Planned | Planned | Evaluate a maintained SDK/library and its license before implementation |
| OBJ | Planned | Planned | Geometry and UV subset; no native rig or morph support |

## Current glTF implementation limits

The importer uses cgltf 1.15 and remains import-only. It imports skeleton joints, parent relationships, inverse bind matrices and vertex influence sets. General scene-node transforms, different skins on repeated instances of one mesh, animation, embedded image extraction, unknown extension preservation and export are not implemented. Unsupported features are recorded in a conversion report rather than presented as full compatibility.
