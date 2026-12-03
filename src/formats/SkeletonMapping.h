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
    // Enable only when source and target joint-local axes share the same convention
    // and both skeleton bind transforms are trustworthy.
    bool applyRestPoseCorrection{false};
    // Translation channels require a target-specific root/pelvis policy.
    bool allowTranslationChannels{false};
};
struct SkeletonMappingResult {
    bool success{false};
    std::string error;
    AnimationClip mappedClip;
    std::vector<std::string> unmappedSourceJoints;
    std::vector<std::string> missingTargetJoints;
    std::vector<std::string> unsupportedSourceChannels;
};
SkeletonMappingProfile makeBvhToSlClassicMappingProfile();
SkeletonMappingResult mapAnimationClipJoints(const AnimationClip& sourceClip,
    const Skeleton& sourceSkeleton,const Skeleton& targetSkeleton,
    const SkeletonMappingProfile& profile);
} // namespace uac
