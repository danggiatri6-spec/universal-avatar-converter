#pragma once

#include "core/AvatarDocument.h"
#include "conversion/ConversionReport.h"

#include <string>
#include <vector>

namespace uac {

enum class FeatureSupport {
    Unsupported,
    Partial,
    Full
};

struct FormatFeature {
    std::string id;
    FeatureSupport importSupport{FeatureSupport::Unsupported};
    FeatureSupport exportSupport{FeatureSupport::Unsupported};
    std::string notes;
};

struct FormatDescriptor {
    std::string id;       // Stable identifier, e.g. "gltf", "vrm-1.0".
    std::string name;
    std::vector<std::string> extensions;
    std::vector<FormatFeature> features;
};

struct AdapterResult {
    bool success{false};
    std::string error;
    ConversionReport report;
};

// Adapters translate only between their native format and UAF.
// They must not depend on another format adapter.
class FormatAdapter {
public:
    virtual ~FormatAdapter() = default;

    virtual const FormatDescriptor& descriptor() const = 0;

    virtual AdapterResult importFile(const std::string& path,
                                     AvatarDocument& output) const = 0;

    virtual AdapterResult exportFile(const AvatarDocument& document,
                                     const std::string& path) const = 0;
};

} // namespace uac
