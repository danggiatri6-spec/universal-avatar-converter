#pragma once

#include "formats/FormatAdapter.h"

namespace uac {

// Imports a single official Second Life legacy base-mesh (.llm) file.
// Skeleton definitions are supplied by the selected built-in SL Avatar Profile.
class SlLlmAdapter final : public FormatAdapter {
public:
    const FormatDescriptor& descriptor() const override;
    AdapterResult importFile(const std::string& path, AvatarDocument& output) const override;
    AdapterResult exportFile(const AvatarDocument& document, const std::string& path) const override;
};

} // namespace uac
