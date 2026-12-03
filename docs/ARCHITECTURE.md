# Architecture

## Architectural rule

Every external format is handled by an adapter. Adapters translate between a source format and the versioned UAF document model. Format adapters must not call one another directly.

```text
Source format -> Import adapter -> UAF document -> Validation
                                      |
                                      v
                              Conversion pipeline
                                      |
                                      v
Target format <- Export adapter <- UAF document
```

## Core layers

### Core data model

Format-independent structures for meshes, primitives, indexed attributes, UV sets, materials, textures, skeletons, skin influences, scene nodes, scenes, morph targets, expressions, animation and physics metadata.

### Scene graph and skeletons are distinct

Scene nodes represent general object hierarchy, local transforms, mesh instances and per-instance skin bindings. Skeleton joints represent deforming hierarchy and inverse bind data. An importer must not collapse every scene node into a joint or treat every joint as a scene object. A scene node can reference a mesh and skeleton while the primitive stores per-vertex influence references to joints.

### Format adapters

Each adapter declares:
- supported source/target versions;
- features it can read and write;
- coordinate-system and unit behavior;
- unsupported or partially supported fields;
- dependencies and their licenses.

### Conversion pipeline

Responsible for explicit transformations such as axis conversion, unit scaling, joint remapping, UV remapping, texture baking and morph mapping. Transformations must be recorded in the conversion report.

### Validation

Validation is split into structural validation (valid references, acyclic parent graphs and array lengths) and semantic validation (compatible skeletons, valid skin weights, UV/material bindings and format-specific constraints).

### Provenance and extensions

Every imported document should retain source provenance. Unknown source features should be stored in namespaced extension payloads when possible. Extensions are opaque and must not be interpreted as portable unless a registered handler exists.

## Identity and references

All entities use stable string IDs. Display names are not identifiers. References must resolve within the document or be explicitly marked external.

## Coordinate conventions

A document must explicitly declare linear units and coordinate-system conventions. Importers must not silently assume that all formats share the same up axis, handedness, forward axis, or unit scale. Conversion operations must update geometry, transforms, normals, tangents, animation and inverse bind matrices consistently.

## Preservation policy

The converter distinguishes exact preservation, transformed but semantically preserved, approximated, unsupported and intentionally omitted data. No adapter may silently discard data. The export operation must emit a report listing approximations and losses.
