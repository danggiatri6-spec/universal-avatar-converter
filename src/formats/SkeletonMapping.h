#pragma once
#include "core/AvatarDocument.h"
#include <map>
#include <string>
#include <vector>
namespace uac {
struct SkeletonMappingProfile {
    std::string id;
    std::string sourceSkeletonId;
    std::string targetSkeletonId;
    std::map<std::string,std::string> sourceJointToTargetJoint;
};
struct SkeletonMappingResult {
    bool success{false};
    std::string error;
    AnimationClip mappedClip;
    std::vector<std::string> unmappedSourceJoints;
    std::vector<std::string> missingTargetJoints;
};
SkeletonMappingProfile makeBvhToSlClassicMappingProfile();
SkeletonMappingResult mapAnimationClipJoints(const AnimationClip& sourceClip,
    const Skeleton& sourceSkeleton,const Skeleton& targetSkeleton,
    const SkeletonMappingProfile& profile);
} // namespace uac
