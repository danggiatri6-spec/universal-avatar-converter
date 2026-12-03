#include "formats/SlAnimDecodedTracks.h"
#include "formats/SlAnimCodec.h"

#include <cmath>
#include <map>

namespace uac {
SlAnimTrackConversionResult decodeSlAnimationTracks(
    const SlAnimation& animation, const Skeleton& skeleton) {
    SlAnimTrackConversionResult result;
    const auto binding = bindSlAnimationToSkeleton(animation, skeleton);
    if (!binding.success) {
        result.error = binding.error;
        return result;
    }
    result.unmatchedJointNames = binding.unmatchedAnimationJoints;

    for (const auto& item : binding.bindings) {
        const auto& source = animation.joints[item.animationJointIndex];
        SlAnimDecodedTrack track;
        track.sourceJointName = source.name;
        track.targetJointId = item.skeletonJointId;
        track.priority = source.priority;

        std::map<double, Vec4> rotations;
        for (const auto& key : source.rotationKeys) {
            const double time = decodeSlAnimTime(key.time, animation.duration);
            Vec4 value = decodeSlAnimRotation(key.rotation);
            const double length = std::sqrt(value.x*value.x + value.y*value.y +
                                             value.z*value.z + value.w*value.w);
            if (!std::isfinite(length) || length <= 1e-12) {
                result.error = "SL rotation key decodes to an invalid quaternion: " + source.name;
                return result;
            }
            value.x /= length; value.y /= length; value.z /= length; value.w /= length;
            rotations[time] = value; // Later duplicate timestamps replace earlier keys.
        }
        for (const auto& entry : rotations)
            track.rotations.push_back({entry.first, entry.second});

        std::map<double, Vec3> positions;
        for (const auto& key : source.positionKeys) {
            const double time = decodeSlAnimTime(key.time, animation.duration);
            positions[time] = decodeSlAnimPosition(key.position);
        }
        for (const auto& entry : positions)
            track.positions.push_back({entry.first, entry.second});

        result.tracks.push_back(std::move(track));
    }
    result.success = true;
    return result;
}
} // namespace uac
