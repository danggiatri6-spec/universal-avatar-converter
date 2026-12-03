#pragma once

#include "formats/SlAnimSkeletonBinding.h"

#include <cstdint>
#include <string>
#include <vector>

namespace uac {

// Decoded, skeleton-bound view of native SL channels. The original SlAnimation
// remains authoritative for lossless .anim export and platform-specific metadata.
struct SlAnimRotationSample {
    double timeSeconds{0.0};
    Vec4 value;
};
struct SlAnimPositionSample {
    double timeSeconds{0.0};
    Vec3 value;
};
struct SlAnimDecodedTrack {
    std::string sourceJointName;
    std::string targetJointId;
    std::int32_t priority{0};
    std::vector<SlAnimRotationSample> rotations;
    std::vector<SlAnimPositionSample> positions;
};
struct SlAnimTrackConversionResult {
    bool success{false};
    std::string error;
    std::vector<SlAnimDecodedTrack> tracks;
    std::vector<std::string> unmatchedJointNames;
};

// Decode key streams into seconds/meters using the currently implemented SL
// quantization helpers. Duplicate decoded timestamps use Viewer-style
// last-key-wins semantics. No coordinate-system retargeting is performed.
SlAnimTrackConversionResult decodeSlAnimationTracks(
    const SlAnimation& animation, const Skeleton& skeleton);

} // namespace uac
