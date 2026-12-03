#include "formats/AnimationConversion.h"
#include <cmath>
#include <utility>
namespace uac {
AnimationConversionResult convertSlAnimationToUaf(
    const SlAnimation& source, const Skeleton& skeleton,
    const std::string& clipId, const std::string& clipName) {
    AnimationConversionResult result;
    if (clipId.empty()) { result.error = "Animation clip ID must not be empty."; return result; }
    if (!std::isfinite(source.duration) || source.duration < 0.0f) {
        result.error = "SL animation duration is invalid."; return result;
    }
    const auto decoded = decodeSlAnimationTracks(source, skeleton);
    if (!decoded.success) { result.error = decoded.error; return result; }
    result.unmatchedJointNames = decoded.unmatchedJointNames;
    auto& clip = result.clip;
    clip.id = clipId;
    clip.name = clipName.empty() ? source.emoteName : clipName;
    clip.durationSeconds = source.duration;
    clip.loopInSeconds = source.loopInPoint;
    clip.loopOutSeconds = source.loopOutPoint;
    clip.looping = source.loop != 0;
    clip.easeInSeconds = source.easeInDuration;
    clip.easeOutSeconds = source.easeOutDuration;
    clip.priority = source.basePriority;
    clip.extensions["org.secondlife.anim.version"] = std::to_string(source.version);
    clip.extensions["org.secondlife.anim.sub_version"] = std::to_string(source.subVersion);
    clip.extensions["org.secondlife.anim.hand_pose"] = std::to_string(source.handPose);
    clip.extensions["org.secondlife.anim.constraint_count"] = std::to_string(source.constraints.size());
    for (std::size_t i = 0; i < decoded.tracks.size(); ++i) {
        const auto& input = decoded.tracks[i];
        AnimationTrack rotation;
        rotation.id = clipId + ":" + input.targetJointId + ":rotation";
        rotation.targetJointId = input.targetJointId;
        rotation.path = AnimationChannelPath::Rotation;
        rotation.extensions["org.secondlife.anim.joint_name"] = input.sourceJointName;
        rotation.extensions["org.secondlife.anim.joint_priority"] = std::to_string(input.priority);
        for (const auto& key : input.rotations)
            rotation.rotationKeys.push_back({key.timeSeconds, key.value});
        if (!rotation.rotationKeys.empty()) clip.tracks.push_back(std::move(rotation));

        AnimationTrack translation;
        translation.id = clipId + ":" + input.targetJointId + ":translation";
        translation.targetJointId = input.targetJointId;
        translation.path = AnimationChannelPath::Translation;
        translation.extensions["org.secondlife.anim.joint_name"] = input.sourceJointName;
        translation.extensions["org.secondlife.anim.joint_priority"] = std::to_string(input.priority);
        for (const auto& key : input.positions)
            translation.vectorKeys.push_back({key.timeSeconds, key.value});
        if (!translation.vectorKeys.empty()) clip.tracks.push_back(std::move(translation));
    }
    result.success = true;
    return result;
}
} // namespace uac
