#pragma once
#include "core/AvatarDocument.h"
#include "formats/FormatAdapter.h"
#include <string>
namespace uac {
struct BvhImportOptions {
    double unitScaleToMeters{0.01}; // BVH convention is commonly centimeters.
    std::string coordinateSystem{"right-handed"};
    std::size_t maxJoints{4096};
    std::size_t maxFrames{1000000};
    std::size_t maxChannelsPerJoint{9};
    std::size_t maxTotalMotionValues{50000000};
    std::size_t maxInputBytes{64u * 1024u * 1024u};
};
struct BvhParseResult {
    bool success{false};
    std::string error;
    Skeleton skeleton;
    AnimationClip animation;
};
BvhParseResult parseBvhText(const std::string& text,
                            const BvhImportOptions& options = {});
class BvhAdapter final : public FormatAdapter {
public:
    const FormatDescriptor& descriptor() const override;
    AdapterResult importFile(const std::string& path, AvatarDocument& output) const override;
    AdapterResult exportFile(const AvatarDocument& document, const std::string& path) const override;
};
} // namespace uac
