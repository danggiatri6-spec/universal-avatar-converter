#include "formats/SlAnimSkeletonBinding.h"

#include <map>
#include <set>

namespace uac {

SlAnimSkeletonBindingResult bindSlAnimationToSkeleton(
    const SlAnimation& animation, const Skeleton& skeleton) {
    SlAnimSkeletonBindingResult result;
    if (skeleton.joints.empty()) {
        result.error = "Cannot bind SL animation to an empty skeleton.";
        return result;
    }

    std::map<std::string, std::string> jointIdByName;
    for (const auto& joint : skeleton.joints) {
        if (joint.name.empty() || joint.id.empty()) {
            result.error = "Skeleton contains a joint without a stable name or ID.";
            return result;
        }
        if (!jointIdByName.emplace(joint.name, joint.id).second) {
            result.error = "Skeleton contains duplicate native joint name: " + joint.name;
            return result;
        }
    }

    std::set<std::string> seenChannels;
    for (std::size_t i = 0; i < animation.joints.size(); ++i) {
        const auto& channel = animation.joints[i];
        if (channel.name.empty()) {
            result.error = "SL animation contains a joint channel with an empty name.";
            return result;
        }
        if (!seenChannels.insert(channel.name).second) {
            result.error = "SL animation contains duplicate joint channel: " + channel.name;
            return result;
        }
        const auto found = jointIdByName.find(channel.name);
        if (found == jointIdByName.end()) {
            result.unmatchedAnimationJoints.push_back(channel.name);
            continue;
        }
        result.bindings.push_back({i, channel.name, found->second});
    }
    result.success = true;
    return result;
}

} // namespace uac
