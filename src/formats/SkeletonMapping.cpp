#include "formats/SkeletonMapping.h"
#include <algorithm>
#include <cmath>
#include <set>
#include <utility>
namespace uac {
namespace {
constexpr double kEpsilon = 1e-8;
double dot3(double ax,double ay,double az,double bx,double by,double bz) {
    return ax*bx+ay*by+az*bz;
}
Vec4 multiply(const Vec4& a,const Vec4& b) {
    return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,
            a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,
            a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,
            a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};
}
Vec4 inverseUnit(const Vec4& q) { return {-q.x,-q.y,-q.z,q.w}; }
bool normalize(Vec4& q) {
    const double length=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);
    if(!std::isfinite(length)||length<kEpsilon) return false;
    q.x/=length;q.y/=length;q.z/=length;q.w/=length;return true;
}
bool bindRotation(const Joint& joint,Vec4& q) {
    if(joint.localTransform.size()!=16) return false;
    const auto& m=joint.localTransform;
    // UAF matrices are column-major. Remove per-axis scale before extracting rotation.
    double x0=m[0],x1=m[1],x2=m[2];
    double y0=m[4],y1=m[5],y2=m[6];
    double z0=m[8],z1=m[9],z2=m[10];
    const double sx=std::sqrt(dot3(x0,x1,x2,x0,x1,x2));
    const double sy=std::sqrt(dot3(y0,y1,y2,y0,y1,y2));
    const double sz=std::sqrt(dot3(z0,z1,z2,z0,z1,z2));
    if(sx<kEpsilon||sy<kEpsilon||sz<kEpsilon||
       !std::isfinite(sx)||!std::isfinite(sy)||!std::isfinite(sz)) return false;
    x0/=sx;x1/=sx;x2/=sx;y0/=sy;y1/=sy;y2/=sy;z0/=sz;z1/=sz;z2/=sz;
    if(std::abs(dot3(x0,x1,x2,y0,y1,y2))>1e-4||
       std::abs(dot3(x0,x1,x2,z0,z1,z2))>1e-4||
       std::abs(dot3(y0,y1,y2,z0,z1,z2))>1e-4) return false;
    const double determinant=x0*(y1*z2-y2*z1)-y0*(x1*z2-x2*z1)+z0*(x1*y2-x2*y1);
    if(!std::isfinite(determinant)||determinant<0.999||determinant>1.001) return false;
    const double trace=x0+y1+z2;
    if(trace>0) {
        const double s=std::sqrt(trace+1.0)*2.0;
        q={(y2-z1)/s,(z0-x2)/s,(x1-y0)/s,0.25*s};
    } else if(x0>y1&&x0>z2) {
        const double s=std::sqrt(1.0+x0-y1-z2)*2.0;
        q={0.25*s,(y0+x1)/s,(z0+x2)/s,(y2-z1)/s};
    } else if(y1>z2) {
        const double s=std::sqrt(1.0+y1-x0-z2)*2.0;
        q={(y0+x1)/s,0.25*s,(z1+y2)/s,(z0-x2)/s};
    } else {
        const double s=std::sqrt(1.0+z2-x0-y1)*2.0;
        q={(z0+x2)/s,(z1+y2)/s,0.25*s,(x1-y0)/s};
    }
    return normalize(q);
}
}
SkeletonMappingProfile makeBvhToSlClassicMappingProfile() {
    SkeletonMappingProfile p;
    p.id="bvh-to-secondlife-classic-v1";
    p.sourceSkeletonId="bvh:skeleton";
    p.targetSkeletonId="secondlife-classic-skeleton";
    // Coordinate conversion and SL root/pelvis translation semantics are not yet
    // verified, so this profile deliberately does not enable either operation.
    p.applyRestPoseCorrection=false;
    p.allowTranslationChannels=false;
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
    if(profile.applyRestPoseCorrection &&
       (sourceSkeleton.coordinateSystem.empty() ||
        sourceSkeleton.coordinateSystem!=targetSkeleton.coordinateSystem)) {
        r.error="Rest-pose correction requires matching, explicitly declared coordinate systems.";return r;
    }
    std::map<std::string,const Joint*> sourceById;
    std::map<std::string,const Joint*> targetByName;
    for(const auto& j:sourceSkeleton.joints) {
        if(j.id.empty()||j.name.empty()||!sourceById.emplace(j.id,&j).second) {
            r.error="Source skeleton has an empty or duplicate joint ID/name.";return r;
        }
    }
    for(const auto& j:targetSkeleton.joints) {
        if(j.id.empty()||j.name.empty()||!targetByName.emplace(j.name,&j).second) {
            r.error="Target skeleton has an empty or duplicate joint ID/name.";return r;
        }
    }
    r.mappedClip=sourceClip;
    r.mappedClip.tracks.clear();
    r.mappedClip.extensions["org.uac.skeleton_mapping.profile"]=profile.id;
    r.mappedClip.extensions["org.uac.skeleton_mapping.source_skeleton"]=sourceSkeleton.id;
    r.mappedClip.extensions["org.uac.skeleton_mapping.target_skeleton"]=targetSkeleton.id;
    r.mappedClip.extensions["org.uac.skeleton_mapping.rest_pose_correction"]=
        profile.applyRestPoseCorrection?"applied":"not-applied";
    r.mappedClip.extensions["org.uac.skeleton_mapping.coordinate_conversion"]="not-applied";
    r.mappedClip.extensions["org.uac.skeleton_mapping.translation_policy"]=
        profile.allowTranslationChannels?"passed-through":"omitted-until-target-policy";
    std::set<std::string> occupiedChannels,unmapped;
    for(const auto& sourceTrack:sourceClip.tracks) {
        const auto source=sourceById.find(sourceTrack.targetJointId);
        if(source==sourceById.end()) {
            r.error="Animation track references a joint absent from the source skeleton: "+sourceTrack.targetJointId;return r;
        }
        const auto mapping=profile.sourceJointToTargetJoint.find(source->second->name);
        if(mapping==profile.sourceJointToTargetJoint.end()) {
            unmapped.insert(source->second->name);continue;
        }
        const auto target=targetByName.find(mapping->second);
        if(target==targetByName.end()) {r.missingTargetJoints.push_back(mapping->second);continue;}
        if(sourceTrack.path==AnimationChannelPath::Translation&&!profile.allowTranslationChannels) {
            r.unsupportedSourceChannels.push_back(source->second->name+":translation");continue;
        }
        const std::string channelKey=target->second->id+":"+std::to_string(static_cast<int>(sourceTrack.path));
        if(!occupiedChannels.insert(channelKey).second) {
            r.error="Multiple source joints map to the same target animation channel: "+mapping->second;return r;
        }
        AnimationTrack track=sourceTrack;
        track.extensions["org.uac.skeleton_mapping.source_joint"]=source->second->name;
        track.extensions["org.uac.skeleton_mapping.target_joint"]=mapping->second;
        if(profile.applyRestPoseCorrection&&track.path==AnimationChannelPath::Rotation) {
            Vec4 sourceRest{},targetRest{};
            if(!bindRotation(*source->second,sourceRest)||!bindRotation(*target->second,targetRest)) {
                r.error="Unable to extract a valid bind-pose rotation for mapped joint: "+mapping->second;return r;
            }
            const Vec4 correction=multiply(targetRest,inverseUnit(sourceRest));
            for(auto& key:track.rotationKeys) {
                if(!normalize(key.value)) {r.error="Rotation track contains an invalid quaternion.";return r;}
                key.value=multiply(correction,key.value);
                if(!normalize(key.value)) {r.error="Rest-pose correction produced an invalid quaternion.";return r;}
            }
            track.extensions["org.uac.skeleton_mapping.rest_pose_correction"]="targetRest*inverse(sourceRest)";
        }
        track.targetJointId=target->second->id;
        r.mappedClip.tracks.push_back(std::move(track));
    }
    r.unmappedSourceJoints.assign(unmapped.begin(),unmapped.end());
    r.mappedClip.extensions["org.uac.skeleton_mapping.unmapped_count"]=std::to_string(r.unmappedSourceJoints.size());
    r.mappedClip.extensions["org.uac.skeleton_mapping.missing_target_count"]=std::to_string(r.missingTargetJoints.size());
    r.mappedClip.extensions["org.uac.skeleton_mapping.unsupported_channel_count"]=std::to_string(r.unsupportedSourceChannels.size());
    r.success=true;return r;
}
} // namespace uac
