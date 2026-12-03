#pragma once

#include "core/AvatarDocument.h"

#include <cstddef>
#include <string>

namespace uac {

struct SlSkeletonStats {
    std::size_t boneCount{0};
    std::size_t collisionVolumeCount{0};
    std::size_t declaredBoneCount{0};
    std::size_t declaredCollisionVolumeCount{0};
};

struct SlSkeletonLoadResult {
    bool success{false};
    std::string error;
    SlSkeletonStats stats;
};

// Loads the nested Linden skeleton XML into a UAF skeleton. Native names and
// hierarchy are retained; aliases/support flags remain in namespaced metadata.
SlSkeletonLoadResult loadSlSkeletonXml(const std::string& xmlPath, Skeleton& output);

// Loads resources/sl/profile.json and avatar_skeleton.xml as one transaction.
// The profile manifest is retained verbatim for future profile-aware adapters.
SlSkeletonLoadResult loadBuiltInSlAvatarProfile(
    const std::string& resourceDirectory, AvatarDocument& output);

} // namespace uac
