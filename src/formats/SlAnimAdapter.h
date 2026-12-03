#pragma once
#include "formats/FormatAdapter.h"
#include "formats/SlAnimCodec.h"
namespace uac {
class SlAnimAdapter final : public FormatAdapter {
public:
    explicit SlAnimAdapter(SlAnimCodecLimits limits = {}) : limits_(limits) {}
    const FormatDescriptor& descriptor() const override;
    AdapterResult importFile(const std::string& path, AvatarDocument& output) const override;
    AdapterResult exportFile(const AvatarDocument& document, const std::string& path) const override;
private:
    SlAnimCodecLimits limits_;
};
} // namespace uac
