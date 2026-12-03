#pragma once
#include "formats/SlAnimDecodedTracks.h"
#include <string>
namespace uac {
// Projects a native SL animation into the portable UAF clip model.
// The source SlAnimation is not modified and must be retained for native export.
struct AnimationConversionResult {
    bool success{false};
    std::string error;
    AnimationClip clip;
    std::vector<std::string> unmatchedJointNames;
};
AnimationConversionResult convertSlAnimationToUaf(
    const SlAnimation& source, const Skeleton& skeleton,
    const std::string& clipId, const std::string& clipName);
} // namespace uac
