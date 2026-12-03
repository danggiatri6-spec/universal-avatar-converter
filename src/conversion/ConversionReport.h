#pragma once

#include <string>
#include <vector>

namespace uac {

enum class ConversionDisposition {
    Preserved,
    Converted,
    Approximated,
    Unsupported,
    OmittedByUser
};

struct ConversionFinding {
    ConversionDisposition disposition{ConversionDisposition::Preserved};
    std::string feature;
    std::string sourcePath;
    std::string targetPath;
    std::string explanation;
};

struct ConversionReport {
    std::string sourceFormat;
    std::string targetFormat;
    std::string sourceVersion;
    std::string targetVersion;
    std::vector<ConversionFinding> findings;

    bool hasLosses() const {
        for (const auto& finding : findings) {
            if (finding.disposition == ConversionDisposition::Unsupported ||
                finding.disposition == ConversionDisposition::OmittedByUser ||
                finding.disposition == ConversionDisposition::Approximated) {
                return true;
            }
        }
        return false;
    }

    std::size_t count(ConversionDisposition disposition) const {
        std::size_t result = 0;
        for (const auto& finding : findings) {
            if (finding.disposition == disposition) ++result;
        }
        return result;
    }
};

} // namespace uac
