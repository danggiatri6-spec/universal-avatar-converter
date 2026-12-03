# Second Life / OpenSim Animation Conversion — Priority Specification

Status: implementation contract for the highest-priority conversion path.

## Primary objective

The converter's first animation deliverable is Second Life / OpenSim animation interoperability, not generic glTF animation playback. The native .anim format is a first-class source and target format. BVH is an additional interchange route, not a replacement for .anim.

Required directions:
- SL/OpenSim .anim → UAF → BVH / glTF / VRM / other supported targets.
- BVH / supported target animation → UAF → SL/OpenSim .anim.
- SL .anim → UAF → SL .anim round trip without losing SL-specific metadata or silently discarding unsupported blocks.

## SL-specific data that UAF must preserve

The animation model must retain, at minimum:
- Overall duration and base priority.
- Loop enabled flag, loop-in and loop-out times.
- Ease-in and ease-out durations.
- Emote name and hand-pose value.
- Per-joint animation records and each joint's own priority.
- Independent rotation and position key streams for each joint.
- SL joint names exactly as encoded, plus a separate canonical/mapping identifier.
- Constraint/IK records, even if a target format cannot execute them.
- Original quantized values or sufficient source payload to support loss-aware re-export.

A generic track containing only target node, TRS values and interpolation is insufficient: it loses per-joint priority, SL loop/ease metadata, hand pose, emote and constraint semantics.

## Format facts and implementation cautions

The SL internal animation format is little-endian. The documented header includes version/sub-version, base priority, duration, emote name, loop range and flag, ease-in/out, hand pose and joint count. Joint records carry a joint name, per-joint priority, rotation keys and position keys. Rotation keys store a time and three quantized quaternion components; the missing quaternion component is reconstructed. Position values use a bounded range around the avatar root, with special root/pelvis semantics. Constraint blocks follow joint records.

The public wiki pages contain historical descriptions that are not fully consistent. In particular, the older Anim File Format page describes time fields differently from the newer Internal Animation Format page. Implementation must follow the current open-source viewer parser/serializer (llkeyframemotion.cpp and related packer code), and use golden fixtures to settle edge cases. Do not code against a single wiki table without source verification.

## Conversion rules

1. Never assume SL joint names equal target skeleton node names. Use explicit, versioned mapping profiles.
2. Preserve original joint name and raw per-joint priority even when a target format has no equivalent.
3. Convert SL quaternion keys to normalized UAF quaternions; retain source quantized representation where needed for faithful export.
4. Convert position channels with explicit unit, coordinate-system and root/pelvis handling. Do not apply a generic scale/axis swap without a mapping profile.
5. Preserve loop interval and ease metadata. If a target format cannot represent them, record a conversion finding and keep them in UAF extensions.
6. Constraints/IK must be preserved as structured data or opaque source payload. If the target cannot execute them, report that limitation; do not silently drop them.
7. Before writing .anim, validate supported duration, output byte size, key ranges, joint counts, priorities and constraint counts against the selected SL/OpenSim target profile. Limits can vary by platform/version and must be profile-driven rather than hard-coded as universal facts.

## Initial implementation sequence

1. Verify binary reader/writer behavior against current open-source viewer source.
2. Add SL-native animation data structures to UAF.
3. Implement bounded, defensive .anim parser with malformed/truncated-file tests.
4. Implement .anim writer and parse-write-parse tests.
5. Add BVH import/export and SL skeleton mapping.
6. Only then bridge the same UAF animation model to glTF/VRM/DAZ/MakeHuman.

## References

- [Second Life Internal Animation Format](https://wiki.secondlife.com/wiki/Internal_Animation_Format)
- [Second Life Anim File Format](https://wiki.secondlife.com/wiki/Anim_File_Format)
- [Second Life Animation Priority](https://wiki.secondlife.com/wiki/Animation_Priority)
- [Second Life Animation Limits](https://wiki.secondlife.com/wiki/Limits)
- [Second Life viewer parser: LLKeyframeMotion::deserialize](https://github.com/secondlife/viewer/blob/develop/indra/llcharacter/llkeyframemotion.cpp)

## Implemented foundation

The repository now contains native UAF SL animation structures and a bounded version 1.0 binary codec. It reads and writes the little-endian header (including the viewer's signed 32-bit base-priority field), NUL-terminated emote/joint names, loop/ease/hand-pose metadata, per-joint priorities, quantized rotation and position key streams, and fixed-layout constraint records. Raw 16-bit key values are retained, enabling byte-identical decode/encode for supported files.

The codec rejects unsupported versions, truncated records, excessive counts, unterminated strings, non-finite floats and trailing bytes. This is a binary codec milestone, not yet a complete viewer-equivalent validator or skeleton-aware converter. Quaternion reconstruction, time/position dequantization helpers, avatar joint-name validation, target-specific SL limits and real-world golden .anim fixtures remain next.

The `.anim` codec is exposed through a native `SlAnimAdapter` implementing the common format-adapter interface. File import appends one native SL animation to UAF; file export currently requires exactly one native SL animation. This adapter deliberately does not claim skeleton retargeting or cross-format motion conversion.


## Quantized key interpretation

Helper functions decode SL U16 key times to seconds, rotation triples to the viewer's compressed quaternion representation (x/y/z plus reconstructed non-negative w), and position triples over the viewer's ±5 meter quantization range. Raw U16 triplets remain authoritative for exact re-export. Quantized times can collide; the Viewer stores decoded keys in a time-keyed map, so later duplicate timestamps replace earlier values during playback. The codec preserves duplicates in file order; future conversion-to-track code must make this last-key-wins behavior explicit.


UAF validation now checks native SL animation duration, loop ranges, ease durations, duplicate/empty joint names, constraint chain length and finite constraint values. It deliberately does not enforce viewer-specific priority/hand-pose/joint-name enums until a versioned avatar compatibility profile is supplied.


## Native skeleton channel binding

The converter now provides an exact, case-sensitive binding stage from each native `.anim` joint channel name to the built-in SL skeleton's stable UAF joint ID. It rejects ambiguous duplicate skeleton names and duplicate animation channels. Channels not present in the selected skeleton are retained in the native animation model and listed as unmatched; the binder never guesses aliases or silently remaps names. This is the safe foundation for later animation preview, Bento compatibility reporting and explicit cross-rig retargeting.


## Decoded skeleton-bound tracks

A decoded-track projection is now available through `decodeSlAnimationTracks()`. It binds channels by exact native SL joint name and exposes decoded rotation quaternions and position samples in seconds/meters while retaining each channel's priority. Samples are ordered by decoded timestamp; if multiple quantized keys resolve to the same timestamp, the later source key wins, matching the viewer's time-keyed playback behavior.

This projection does not replace the native `SlAnimation` record. The native record remains authoritative for byte-preserving .anim export and all SL-only metadata. Unknown animation channels are returned as unmatched names and remain untouched in the original animation. No axis conversion, root/pelvis reinterpretation, retargeting, interpolation selection, or IK execution is performed at this stage. Those require viewer-source verification and an explicit target-rig profile.


## Portable UAF animation clips

`AnimationClip` and `AnimationTrack` now provide a format-neutral representation for duration, loop range/state, ease durations, clip priority, joint-targeted translation and quaternion rotation channels. `convertSlAnimationToUaf()` projects decoded SL channels into these structures and keeps SL-specific values in namespaced extensions (including native joint name, per-joint priority, version, hand pose and constraint count). Unmatched native joint channels are reported and remain present in the source `SlAnimation`.

This is a first portable projection, not a promise of lossless interchange with every target. SL constraints/IK records remain available only in the retained native record; interpolation, scale/morph channels, axis conversion, retargeting and BVH import are not implemented yet. Keep the original `SlAnimation` alongside the UAF clip when round-tripping to SL.


## BVH import

A first BVH text importer is available through `BvhAdapter` and `parseBvhText()`. It reads ROOT/JOINT hierarchy, OFFSET values, End Sites, CHANNELS, frame count/time and per-frame channel values. Translation channels are scaled into meters (default input scale: centimeters); Euler rotation channels are composed in declared channel order and stored as normalized quaternions. The importer creates a BVH-native skeleton and UAF animation clip.

Current limits: BVH export is not implemented; automatic mapping to SL's 133-bone skeleton, rest-pose retargeting, coordinate-axis conversion, interpolation metadata and golden real-world BVH fixtures remain future work. The importer deliberately does not claim that a BVH skeleton is already compatible with SL.


## BVH to classic SL joint mapping

A versioned explicit mapping profile is available in `SkeletonMapping.h`. It maps common BVH names (Hips, Spine, Chest, Neck, Head, standard left/right arm and leg chains) to exact native classic-SL joint names. `mapAnimationClipJoints()` remaps UAF animation tracks only when both source and target joints exist. Unmapped source channels are reported and omitted from the target-ready clip; missing target joints are separately reported. Duplicate source channels targeting the same target joint/path are rejected.

This is a name/topology mapping stage, not full retargeting. The mapped clip records `rest_pose_correction=not-applied`. Coordinate-axis conversion, rest-pose basis correction, bone-length adaptation and motion-root policy must be implemented and validated against viewer behavior before exporting or applying the clip in SL. A BVH skeleton must not be assumed to match SL simply because its names were mapped.


### BVH importer resource and hierarchy validation

The BVH parser applies configurable limits before allocating animation samples: input text defaults to a 64 MiB maximum, the hierarchy defaults to 4,096 joints (including End Sites), and decoded motion data defaults to 50 million channel values. The file adapter checks file size before reading it into memory. Joint names must be unique because this initial BVH profile uses names as stable joint identifiers and parent references; ambiguous duplicate names are rejected rather than silently merged. These limits are configurable through `BvhImportOptions`.

These checks protect parsing and preserve unambiguous hierarchy identity. They do not make the imported motion compatible with Second Life: axis conversion, rest-pose correction, root-motion policy and verified retargeting are still pending.


## Bind-pose correction and conservative channel policy

The skeleton mapping layer now has an opt-in local bind-pose rotation correction. When explicitly enabled, it extracts each joint's rotation from the UAF column-major local transform (normalizing scale, and rejecting degenerate, reflected or sheared bases), then applies:

`q_target = q_target_bind * inverse(q_source_bind) * q_source_animation`

This operation is permitted only when source and target declare the same coordinate-system identifier. It is a local bind-pose correction, not a global axis conversion, bone-length retargeter, or proof that two rigs use equivalent anatomical joint axes. A profile must opt in only when those assumptions have been verified.

The built-in BVH-to-Second-Life profile intentionally leaves this correction disabled: generic BVH axis conventions and the exact SL animation rotation convention still require source-level/golden-fixture verification. It also omits BVH translation tracks by default because SL root/pelvis position channels have target-specific semantics. The mapping result lists omitted channels explicitly. Coordinate conversion remains marked as not applied. This prevents a name-mapped clip from being misrepresented as a fully retargeted SL animation.

A synthetic test verifies that a neutral source rotation becomes the target bind rotation for a known 90-degree bind-pose difference. Another test verifies that BVH translation is reported and omitted by the conservative SL profile.
