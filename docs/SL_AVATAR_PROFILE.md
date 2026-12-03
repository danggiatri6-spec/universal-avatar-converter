# Built-in Second Life Avatar Profile

## Goal

The converter ships a versioned SL avatar reference profile so animation conversion, skeleton mapping, mesh inspection and texture/UV workflows use a common canonical reference. It is a selectable profile, not a global assumption for every OpenSimulator grid or third-party body.

## Resources currently bundled

- `resources/sl/avatar_skeleton.xml`: official viewer skeleton definition, version 2.0, declaring 133 bones and 26 collision volumes. It includes the legacy and extended/Bento bone definitions.
- `resources/sl/avatar_lad.xml`: official viewer avatar appearance definition, including shape/deformation parameters and attachment-point definitions.
- `resources/sl/profile.json`: versioned profile manifest, provenance, source revision, UV-region contract and mesh resource inventory.

The resource files are from the Second Life Viewer repository at revision `599844c9423397ad3b282ba7c8018f1ba73f5d4f`. See `resources/sl/THIRD_PARTY_NOTICES.txt` and `resources/sl/LICENSE-LGPL-2.1.txt`.

## UV strategy

The canonical SL UV coordinates are part of the official avatar mesh assets, not merely a painted template. The profile separates the classic texture regions:
- Head
- Upper body
- Lower body

The converter must read the actual per-vertex UV arrays from the corresponding mesh resources, preserve UV seams/islands, and expose them for inspection. It must not invent UVs by stretching a screenshot/template over the model.

## Mesh packaging status

The upstream viewer stores its classic base geometry in legacy `.llm` files, including `avatar_head.llm`, `avatar_upper_body.llm`, `avatar_lower_body.llm` and `avatar_eye.llm`. These binaries are not yet included in this commit. The next stage is a dedicated, defensive `.llm` reader, extraction of vertex/normal/UV/topology data, fixture tests, and a per-file redistribution/license review before bundling the mesh binaries.

## Compatibility rules

- Keep the classic SL skeleton separate from Bento/extended skeleton variants in profile metadata.
- Never silently map a missing joint to a similarly named joint.
- Keep exact native joint names and a separate canonical mapping identifier.
- Treat collision volumes as rig metadata, not deforming mesh joints.
- Keep shape sliders/parameters from `avatar_lad.xml` separate from mesh vertex data.
- Allow OpenSimulator grid-specific skeleton and appearance profiles.
- Do not package third-party marketplace mesh bodies or user content without permission.

## Build integration

CMake copies `resources/sl` to the build output's `resources/sl` directory and installs the same resource directory. The desktop application's runtime profile loader will be implemented alongside the XML/.llm resource readers.


## First .llm decoder milestone

A bounded decoder is now available in `src/formats/SlLlmCodec.*`. It reads the official base-mesh layout: transform metadata, positions, normals, binormals, primary UVs, optional detail UVs, packed skin-weight floats, triangle faces, joint names, sparse morph vertex records, the End Morphs marker, and optional vertex remaps. Parsing is transactional and rejects malformed counts, non-finite floats, invalid indices, truncated data, unexpected trailing bytes, and files larger than 64 MiB.

The packed skin-weight float values are intentionally preserved verbatim. SL encodes a joint-index/interpolation pair in the integer/fractional portions and resolves indices through an expanded joint list; converting them to ordinary glTF weights before that mapping is implemented would be incorrect. The current decoder handles base meshes only; LOD files and mapping packed weights to the skeleton remain follow-up work.


## LLM to UAF import adapter

`SlLlmAdapter` now exposes the bounded base-mesh decoder through the common format-adapter interface. It imports positions, normals, triangle indices, the native primary UV set, optional detail UVs, and sparse morph records (expanded to dense UAF morph arrays by vertex index). Native transform metadata is retained in a namespaced extension. Packed skin-weight values and the expanded joint-name table are preserved verbatim in namespaced extensions; they are not yet converted to ordinary UAF influences because the SL packed-weight lookup semantics must be verified against the viewer source before conversion.

The adapter intentionally does not export `.llm` yet. This prevents writing incomplete or corrupt legacy assets.

## Current implementation boundary

The parser and adapter are code-complete for the base-mesh layout represented by the checked-in synthetic fixture. This does **not** mean official SL binary mesh assets are bundled: the profile still needs the upstream base mesh files to be added as packaged resources after binary-source retrieval and redistribution review. LOD decoding, a runtime XML skeleton loader, packed skin-weight expansion, and the desktop profile-selection UI remain outstanding.


## Runtime skeleton/profile loader

`SlSkeletonProfile` now parses the bundled `avatar_skeleton.xml` at runtime and builds a UAF `Skeleton` with the native joint names, nested parent hierarchy and local transforms. Joint aliases, support class, pivot metadata and collision-volume records are retained in namespaced skeleton extensions. The loader checks the XML root and declared bone/collision counts, rejects malformed or non-finite transform values, bounds input size, and only replaces the output on success.

`loadBuiltInSlAvatarProfile` loads the versioned `profile.json` and skeleton XML as one transaction, preserving the manifest verbatim in the document extension map and attaching source provenance. This is now tested against the actual bundled 133-bone/26-collision-volume XML rather than a synthetic skeleton.

The appearance definition (`avatar_lad.xml`) is still bundled but is not yet parsed into shape sliders/attachment-point runtime structures. The XML transform conversion currently treats Linden `rot` as XYZ Euler radians; this convention must be verified against the viewer's LLJoint loading code before using the generated transforms for production animation retargeting. Inverse bind matrices are not present in this XML and are not fabricated.
