#pragma once

#include "AvatarDocument.h"
#include <string>
#include <vector>

namespace uac {

struct ValidationIssue {
    enum class Severity { Warning, Error };
    Severity severity{Severity::Error};
    std::string code;
    std::string path;
    std::string message;
};

std::vector<ValidationIssue> validateAvatarDocument(const AvatarDocument& document);

} // namespace uac
