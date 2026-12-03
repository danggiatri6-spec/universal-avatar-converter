#include "AvatarValidation.h"

#include <set>
#include <utility>

namespace uac {

std::vector<ValidationIssue> validateAvatarDocument(const AvatarDocument& document) {
    std::vector<ValidationIssue> issues;
    const auto error = [&issues](std::string code, std::string path, std::string message) {
        issues.push_back({ValidationIssue::Severity::Error, std::move(code), std::move(path), std::move(message)});
    };

    if (document.schemaVersion.empty())
        error("UAF001", "schemaVersion", "Schema version is required.");
    if (document.id.empty())
        error("UAF002", "id", "Document ID is required.");
    if (document.unit.empty())
        error("UAF003", "unit", "Unit must be explicit.");

    std::set<std::string> meshIds;
    for (std::size_t i = 0; i < document.meshes.size(); ++i) {
        const auto& mesh = document.meshes[i];
        if (mesh.id.empty())
            error("UAF010", "meshes[" + std::to_string(i) + "].id", "Mesh ID is required.");
        else if (!meshIds.insert(mesh.id).second)
            error("UAF011", "meshes[" + std::to_string(i) + "].id", "Mesh IDs must be unique.");

        for (std::size_t p = 0; p < mesh.primitives.size(); ++p) {
            const auto& primitive = mesh.primitives[p];
            const auto path = "meshes[" + std::to_string(i) + "].primitives[" + std::to_string(p) + "]";
            for (auto index : primitive.indices) {
                if (index >= primitive.positions.size()) {
                    error("UAF012", path + ".indices", "Index references a vertex outside the position array.");
                    break;
                }
            }
            if (!primitive.normals.empty() && primitive.normals.size() != primitive.positions.size())
                error("UAF013", path + ".normals", "Normals count must match positions count when present.");
            if (!primitive.skinWeights.empty() && primitive.skinWeights.size() != primitive.positions.size())
                error("UAF014", path + ".skinWeights", "Skin weight entries must match positions count.");
        }
    }

    std::set<std::string> materialIds;
    for (const auto& material : document.materials) {
        if (material.id.empty())
            error("UAF020", "materials", "Material ID is required.");
        else if (!materialIds.insert(material.id).second)
            error("UAF021", "materials", "Material IDs must be unique.");
    }

    std::set<std::string> skeletonIds;
    for (const auto& skeleton : document.skeletons) {
        if (skeleton.id.empty())
            error("UAF030", "skeletons", "Skeleton ID is required.");
        else if (!skeletonIds.insert(skeleton.id).second)
            error("UAF031", "skeletons", "Skeleton IDs must be unique.");
        std::set<std::string> jointIds;
        for (const auto& joint : skeleton.joints) {
            if (joint.id.empty())
                error("UAF032", "skeletons.joints", "Joint ID is required.");
            else if (!jointIds.insert(joint.id).second)
                error("UAF033", "skeletons.joints", "Joint IDs must be unique within a skeleton.");
        }
        for (const auto& joint : skeleton.joints) {
            if (!joint.parentId.empty() && jointIds.find(joint.parentId) == jointIds.end())
                error("UAF034", "skeletons.joints.parentId", "Joint parent must refer to a joint in the same skeleton.");
        }
    }

    return issues;
}

} // namespace uac
