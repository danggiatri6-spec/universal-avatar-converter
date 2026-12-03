#include "formats/SkeletonMapping.h"
#include <algorithm>
#include <set>
#include <utility>
namespace uac {
SkeletonMappingProfile makeBvhToSlClassicMappingProfile() {
    SkeletonMappingProfile p;
    p.id="bvh-to-secondlife-classic-v1";
    p.sourceSkeletonId="bvh:skeleton";
    p.targetSkeletonId="secondlife-classic-skeleton";
    p.sourceJointToTargetJoint={
        {"Hips","mPelvis"},{"Pelvis","mPelvis"},
        {"Spine","mTorso"},{"Spine1","mChest"},{"Chest","mChest"},
        {"Spine2","mSpine3"},{"Spine3","mSpine4"},
        {"Neck","mNeck"},{"Head","mHead"},
        {"LeftShoulder","mCollarLeft"},{"LeftArm","mShoulderLeft"},
        {"LeftForeArm","mElbowLeft"},{"LeftHand","mWristLeft"},
        {"RightShoulder","mCollarRight"},{"RightArm","mShoulderRight"},
        {"RightForeArm","mElbowRight"},{"RightHand","mWristRight"},
        {"LeftUpLeg","mHipLeft"},{"LeftLeg","mKneeLeft"},
        {"LeftFoot","mAnkleLeft"},{"LeftToeBase","mToeLeft"},
        {"RightUpLeg","mHipRight"},{"RightLeg","mKneeRight"},
        {"RightFoot","mAnkleRight"},{"RightToeBase","mToeRight"}
    };
    return p;
}
SkeletonMappingResult mapAnimationClipJoints(const AnimationClip& sourceClip,
    const Skeleton& sourceSkeleton,const Skeleton& targetSkeleton,
    const SkeletonMappingProfile& profile) {
    SkeletonMappingResult r;
    if(sourceSkeleton.joints.empty()||targetSkeleton.joints.empty()) {
        r.error="Source and target skeletons must both contain joints.";return r;
    }
    if(!profile.sourceSkeletonId.empty()&&profile.sourceSkeletonId!=sourceSkeleton.id) {
        r.error="Mapping profile source skeleton ID does not match.";return r;
    }
    if(!profile.targetSkeletonId.empty()&&profile.targetSkeletonId!=targetSkeleton.id) {
        r.error="Mapping profile target skeleton ID does not match.";return r;
    }
    std::map<std::string,std::string> sourceNameById,targetIdByName;
    for(const auto& j:sourceSkeleton.joints) {
        if(j.id.empty()||j.name.empty()||!sourceNameById.emplace(j.id,j.name).second) {
            r.error="Source skeleton has an empty or duplicate joint ID/name.";return r;
        }
    }
    for(const auto& j:targetSkeleton.joints) {
        if(j.id.empty()||j.name.empty()||!targetIdByName.emplace(j.name,j.id).second) {
            r.error="Target skeleton has an empty or duplicate joint ID/name.";return r;
        }
    }
    r.mappedClip=sourceClip;
    r.mappedClip.extensions["org.uac.skeleton_mapping.profile"]=profile.id;
    r.mappedClip.extensions["org.uac.skeleton_mapping.source_skeleton"]=sourceSkeleton.id;
    r.mappedClip.extensions["org.uac.skeleton_mapping.target_skeleton"]=targetSkeleton.id;
    r.mappedClip.extensions["org.uac.skeleton_mapping.rest_pose_correction"]="not-applied";
    std::set<std::string> occupiedChannels;
    for(auto& track:r.mappedClip.tracks) {
        const auto source=sourceNameById.find(track.targetJointId);
        if(source==sourceNameById.end()) {r.error="Animation track references a joint absent from the source skeleton: "+track.targetJointId;return r;}
        const auto mapping=profile.sourceJointToTargetJoint.find(source->second);
        if(mapping==profile.sourceJointToTargetJoint.end()) {
            r.unmappedSourceJoints.push_back(source->second);continue;
        }
        const auto target=targetIdByName.find(mapping->second);
        if(target==targetIdByName.end()) {r.missingTargetJoints.push_back(mapping->second);continue;}
        const std::string channelKey=target->second+":"+std::to_string(static_cast<int>(track.path));
        if(!occupiedChannels.insert(channelKey).second) {
            r.error="Multiple source joints map to the same target animation channel: "+mapping->second;return r;
        }
        track.extensions["org.uac.skeleton_mapping.source_joint"]=source->second;
        track.extensions["org.uac.skeleton_mapping.target_joint"]=mapping->second;
        track.targetJointId=target->second;
    }
    r.mappedClip.tracks.erase(std::remove_if(r.mappedClip.tracks.begin(),r.mappedClip.tracks.end(),
        [&](const AnimationTrack& t){return t.targetJointId.rfind("bvh:",0)==0;}),r.mappedClip.tracks.end());
    r.mappedClip.extensions["org.uac.skeleton_mapping.unmapped_count"]=std::to_string(r.unmappedSourceJoints.size());
    r.mappedClip.extensions["org.uac.skeleton_mapping.missing_target_count"]=std::to_string(r.missingTargetJoints.size());
    r.success=true;return r;
}
} // namespace uac
