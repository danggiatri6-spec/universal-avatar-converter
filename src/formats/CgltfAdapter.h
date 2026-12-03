#pragma once

#include "formats/FormatAdapter.h"

namespace uac {

// First import milestone: core glTF 2.0 geometry and metallic-roughness materials.
// Unsupported scene/rig/animation features are reported, never silently discarded.
class CgltfAdapter final : public FormatAdapter {
public:
    CgltfAdapter();

    const FormatDescriptor& descriptor() const override;
    AdapterResult importFile(const std::string& path, AvatarDocument& output) const override;
    AdapterResult exportFile(const AvatarDocument& document, const std::string& path) const override;

private:
    FormatDescriptor descriptor_;
};

} // namespace uac
