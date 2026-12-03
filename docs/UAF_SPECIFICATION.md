# Universal Avatar Format (UAF) 0.1

Status: Draft, evolving core contract.

## Purpose

UAF is an intermediate document model for exchanging humanoid and non-humanoid avatar assets between content creation tools, social virtual worlds and real-time engines. It is not a replacement for native project formats.

## Document envelope

A UAF document declares a schema version, stable document ID, display name, explicit unit and coordinate system, provenance, geometry, materials, textures, skeletons, scene nodes and scenes, skinning, morph targets, expressions and namespaced extensions.

## Geometry and references

A mesh contains one or more primitives. Each primitive owns its vertex attribute arrays and index buffer. Positions define the vertex count; present normals, tangents, UV coordinate arrays, skin-weight arrays and morph delta arrays must match it. Indices must address existing vertices.

Every primitive has a stable ID. Material references resolve against document material IDs. UV sets are keyed by stable IDs and contain one coordinate per vertex. The core model stores normalized per-vertex arrays; adapters that need original accessor layouts, sparse accessors or interleaved buffer layouts must preserve that source representation in a namespaced extension.

## Scene graph

Scene nodes are separate from skeleton joints. A scene node may have a parent, local 4x4 column-major transform, mesh reference, and skeleton association. Multiple nodes may instance the same mesh. A document may contain multiple named scenes; each scene lists its root nodes, and the document may identify one active scene.

Node parent references must resolve and form an acyclic graph. Mesh and skeleton references must resolve. Scene root references must resolve to unique node IDs. A scene node's skeleton association describes the skin binding of that particular instance; it does not replace primitive-level skin influence references.

The current model preserves node-local transforms. It does not yet define evaluated world matrices, animation-driven transforms, camera/light state, or complete scene visibility semantics.

## Materials and textures

Materials reference textures by stable ID and semantic role. Every non-empty texture reference must resolve. Texture dimensions may be zero when unknown but cannot be negative. Source-specific shader graphs and sampler details should be retained in namespaced extensions until represented in the core model.

## Skeleton and skinning

A primitive with skin weights must identify its skeleton. Every influence references a joint ID belonging to that skeleton. Joint IDs are unique within a skeleton; parent references must resolve within the same skeleton. Local transforms and inverse bind matrices are either absent or exactly 16 column-major values. Skin weights must be finite, non-negative, and have a positive total for each non-empty influence list. Adapters may normalize weights on import/export but must report material changes.

## Morphs and expressions

Morph targets resolve to a primitive ID. Present position and normal delta arrays must match the primitive's vertex count. Expression morph-weight references must resolve to known morph target IDs and weights must be finite.

## Validation identifiers

The core validator uses stable issue codes: UAF001-UAF003 for document envelope; UAF010-UAF019 and UAF025-UAF029 for geometry, attributes and skinning; UAF020-UAF024 and UAF037 for materials and textures; UAF030-UAF036 for skeletons and joints; UAF038-UAF044 for morph targets and expressions; UAF045-UAF057 for scene nodes and scenes.

## Versioning and limitations

Readers must reject unsupported major versions and document any compatible-minor-version policy. A migration must never silently reinterpret fields.

This 0.1 model is not yet a complete serialized interchange format. Animation clips, physics rigs, camera/look-at behavior, cloth systems, permission metadata and complete material graphs remain future schema work. JSON serialization and a fully nested JSON Schema are also not yet implemented.
