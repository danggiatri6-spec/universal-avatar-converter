#pragma once

#include "core/AvatarDocument.h"

#include <cstddef>
#include <string>
#include <vector>

namespace uac {

struct SlAnimJointBinding {
    std::size_t animationJointIndex{0};
    std::string animationJointName;
    std::string skeletonJointId;
};

struct SlAnimSkeletonBindingResult {
    bool success{false};
    std::string error;
    std::vector<SlAnimJointBinding> bindings;
    std::vector<std::string> unmatchedAnimationJoints;

    bool complete() const { return success && unmatchedAnimationJoints.empty(); }
};

// Exact, case-sensitive native-name binding only. No fuzzy renaming is allowed:
// unknown channels stay in the native animation and are reported as unmatched.
SlAnimSkeletonBindingResult bindSlAnimationToSkeleton(
    const SlAnimation& animation, const Skeleton& skeleton);

} // namespace uac
