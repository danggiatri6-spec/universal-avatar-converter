# Universal Avatar Format (UAF) 0.1

Status: Draft, initial core contract.

## Purpose

UAF is an intermediate document model for exchanging humanoid and non-humanoid avatar assets between content creation tools, social virtual worlds and real-time engines.

UAF is not intended to replace the native project format of DAZ Studio, Second Life, VRM or MakeHuman. It provides a common representation plus namespaced extension payloads for source-specific features.

## Document envelope

A UAF document contains:
- schema version;
- stable document ID and optional display name;
- explicit unit and coordinate-system declaration;
- provenance;
- geometry and primitives;
- UV sets and vertex attributes;
- materials and texture assets;
- skeletons and skinning;
- morph targets and expressions;
- animation and physics metadata (planned core sections);
- namespaced extensions.

## Geometry

A mesh contains one or more primitives. A primitive has its own vertex attribute arrays, index buffer, material reference and optional skin weights. Attribute arrays must have compatible element counts. Index buffers must reference existing vertices.

UV coordinates are attached to primitives and identified by stable UV-set IDs. UV set names alone are not guaranteed to be globally unique.

## Materials and textures

Materials reference textures by stable ID and semantic role. Texture assets carry a URI, media type, dimensions when known and color-space metadata. A material's source-specific shader graph may be preserved in an extension.

## Skeleton and skinning

Skeleton joints have stable IDs, names, parent IDs, local transforms and inverse bind matrices when available. The document also records coordinate conventions and bind-pose semantics. Skin weights reference joint IDs, not array positions.

## Morphs and expressions

Morph targets are associated with a mesh primitive and contain per-vertex deltas. Expressions reference morph IDs and weights; source-specific expression systems can be preserved in extensions.

## Versioning

The schema version is mandatory. Readers must reject unsupported major versions and may accept compatible minor versions only when their policy is documented. A migration must never silently reinterpret fields.

## 0.1 limitations

The first code model is a foundation, not a complete serialization implementation. Animation clips, physics rigs, camera/look-at behavior, cloth systems, platform permission metadata and advanced material graphs still require formal schema sections. The JSON schema is an initial envelope and does not yet fully constrain every nested object.
