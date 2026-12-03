#include "AvatarValidation.h"

#include <cmath>
#include <set>
#include <unordered_map>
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

    std::set<std::string> materialIds;
    for (std::size_t i = 0; i < document.materials.size(); ++i) {
        const auto& material = document.materials[i];
        const auto path = "materials[" + std::to_string(i) + "]";
        if (material.id.empty())
            error("UAF020", path + ".id", "Material ID is required.");
        else if (!materialIds.insert(material.id).second)
            error("UAF021", path + ".id", "Material IDs must be unique.");
    }

    std::set<std::string> textureIds;
    for (std::size_t i = 0; i < document.textures.size(); ++i) {
        const auto& texture = document.textures[i];
        const auto path = "textures[" + std::to_string(i) + "]";
        if (texture.id.empty())
            error("UAF022", path + ".id", "Texture ID is required.");
        else if (!textureIds.insert(texture.id).second)
            error("UAF023", path + ".id", "Texture IDs must be unique.");
        if (texture.width < 0 || texture.height < 0)
            error("UAF024", path, "Texture dimensions cannot be negative.");
    }

    std::unordered_map<std::string, std::set<std::string>> jointsBySkeleton;
    std::set<std::string> skeletonIds;
    for (std::size_t i = 0; i < document.skeletons.size(); ++i) {
        const auto& skeleton = document.skeletons[i];
        const auto path = "skeletons[" + std::to_string(i) + "]";
        if (skeleton.id.empty())
            error("UAF030", path + ".id", "Skeleton ID is required.");
        else if (!skeletonIds.insert(skeleton.id).second)
            error("UAF031", path + ".id", "Skeleton IDs must be unique.");

        auto& jointIds = jointsBySkeleton[skeleton.id];
        for (std::size_t j = 0; j < skeleton.joints.size(); ++j) {
            const auto& joint = skeleton.joints[j];
            const auto jointPath = path + ".joints[" + std::to_string(j) + "]";
            if (joint.id.empty())
                error("UAF032", jointPath + ".id", "Joint ID is required.");
            else if (!jointIds.insert(joint.id).second)
                error("UAF033", jointPath + ".id", "Joint IDs must be unique within a skeleton.");
            if (!joint.localTransform.empty() && joint.localTransform.size() != 16)
                error("UAF035", jointPath + ".localTransform", "A local transform must contain exactly 16 column-major values.");
            if (!joint.inverseBindMatrix.empty() && joint.inverseBindMatrix.size() != 16)
                error("UAF036", jointPath + ".inverseBindMatrix", "An inverse bind matrix must contain exactly 16 column-major values.");
        }
        for (std::size_t j = 0; j < skeleton.joints.size(); ++j) {
            const auto& joint = skeleton.joints[j];
            if (!joint.parentId.empty() && jointIds.find(joint.parentId) == jointIds.end())
                error("UAF034", path + ".joints[" + std::to_string(j) + "].parentId", "Joint parent must refer to a joint in the same skeleton.");
        }
    }

    std::set<std::string> meshIds;
    std::set<std::string> primitiveIds;
    for (std::size_t i = 0; i < document.meshes.size(); ++i) {
        const auto& mesh = document.meshes[i];
        const auto meshPath = "meshes[" + std::to_string(i) + "]";
        if (mesh.id.empty())
            error("UAF010", meshPath + ".id", "Mesh ID is required.");
        else if (!meshIds.insert(mesh.id).second)
            error("UAF011", meshPath + ".id", "Mesh IDs must be unique.");

        for (std::size_t p = 0; p < mesh.primitives.size(); ++p) {
            const auto& primitive = mesh.primitives[p];
            const auto path = meshPath + ".primitives[" + std::to_string(p) + "]";
            if (primitive.id.empty())
                error("UAF015", path + ".id", "Primitive ID is required.");
            else if (!primitiveIds.insert(primitive.id).second)
                error("UAF016", path + ".id", "Primitive IDs must be unique across the document.");
            if (!primitive.materialId.empty() && materialIds.find(primitive.materialId) == materialIds.end())
                error("UAF017", path + ".materialId", "Material reference does not resolve.");
            for (const auto& [uvId, coordinates] : primitive.uvSets) {
                if (uvId.empty())
                    error("UAF018", path + ".uvSets", "UV set IDs must not be empty.");
                if (coordinates.size() != primitive.positions.size())
                    error("UAF019", path + ".uvSets." + uvId, "UV coordinate count must match positions count.");
            }
            for (auto index : primitive.indices) {
                if (index >= primitive.positions.size()) {
                    error("UAF012", path + ".indices", "Index references a vertex outside the position array.");
                    break;
                }
            }
            if (!primitive.normals.empty() && primitive.normals.size() != primitive.positions.size())
                error("UAF013", path + ".normals", "Normals count must match positions count when present.");
            if (!primitive.tangents.empty() && primitive.tangents.size() != primitive.positions.size())
                error("UAF025", path + ".tangents", "Tangents count must match positions count when present.");
            if (!primitive.skinWeights.empty() && primitive.skinWeights.size() != primitive.positions.size())
                error("UAF014", path + ".skinWeights", "Skin weight entries must match positions count.");
            if (!primitive.skinWeights.empty()) {
                const auto skeleton = jointsBySkeleton.find(primitive.skeletonId);
                if (primitive.skeletonId.empty() || skeleton == jointsBySkeleton.end())
                    error("UAF026", path + ".skeletonId", "Skinned primitives must reference an existing skeleton.");
                for (std::size_t v = 0; v < primitive.skinWeights.size(); ++v) {
                    double sum = 0.0;
                    for (const auto& influence : primitive.skinWeights[v]) {
                        if (!std::isfinite(influence.weight) || influence.weight < 0.0)
                            error("UAF027", path + ".skinWeights[" + std::to_string(v) + "]", "Skin weights must be finite and non-negative.");
                        sum += influence.weight;
                        if (skeleton != jointsBySkeleton.end() && skeleton->second.find(influence.jointId) == skeleton->second.end())
                            error("UAF028", path + ".skinWeights[" + std::to_string(v) + "]", "Skin influence references a joint outside the assigned skeleton.");
                    }
                    if (!primitive.skinWeights[v].empty() && sum <= 0.0)
                        error("UAF029", path + ".skinWeights[" + std::to_string(v) + "]", "A non-empty skin weight set must have a positive total weight.");
                }
            }
        }
    }

    std::set<std::string> nodeIds;
    for (std::size_t i = 0; i < document.nodes.size(); ++i) {
        const auto& node = document.nodes[i];
        const auto path = "nodes[" + std::to_string(i) + "]";
        if (node.id.empty()) error("UAF045", path + ".id", "Scene node ID is required.");
        else if (!nodeIds.insert(node.id).second) error("UAF046", path + ".id", "Scene node IDs must be unique.");
        if (!node.localTransform.empty() && node.localTransform.size() != 16)
            error("UAF047", path + ".localTransform", "A node local transform must contain exactly 16 column-major values.");
        if (!node.meshId.empty() && meshIds.find(node.meshId) == meshIds.end())
            error("UAF048", path + ".meshId", "Scene node mesh reference does not resolve.");
        if (!node.skeletonId.empty() && skeletonIds.find(node.skeletonId) == skeletonIds.end())
            error("UAF049", path + ".skeletonId", "Scene node skeleton reference does not resolve.");
    }
    for (std::size_t i = 0; i < document.nodes.size(); ++i) {
        const auto& node = document.nodes[i];
        if (!node.parentId.empty() && nodeIds.find(node.parentId) == nodeIds.end())
            error("UAF050", "nodes[" + std::to_string(i) + "].parentId", "Scene node parent reference does not resolve.");
        if (!node.parentId.empty() && node.parentId == node.id)
            error("UAF051", "nodes[" + std::to_string(i) + "].parentId", "A scene node cannot be its own parent.");
    }
    std::unordered_map<std::string, std::string> parentByNode;
    for (const auto& node : document.nodes) if (!node.id.empty()) parentByNode[node.id] = node.parentId;
    for (const auto& node : document.nodes) {
        std::set<std::string> chain;
        std::string current = node.id;
        while (!current.empty() && parentByNode.find(current) != parentByNode.end()) {
            if (!chain.insert(current).second) {
                error("UAF052", "nodes", "Scene node parent relationships must be acyclic.");
                break;
            }
            current = parentByNode[current];
        }
    }
    std::set<std::string> sceneIds;
    for (std::size_t i = 0; i < document.scenes.size(); ++i) {
        const auto& scene = document.scenes[i];
        const auto path = "scenes[" + std::to_string(i) + "]";
        if (scene.id.empty()) error("UAF053", path + ".id", "Scene ID is required.");
        else if (!sceneIds.insert(scene.id).second) error("UAF054", path + ".id", "Scene IDs must be unique.");
        std::set<std::string> roots;
        for (const auto& rootId : scene.rootNodeIds) {
            if (nodeIds.find(rootId) == nodeIds.end()) error("UAF055", path + ".rootNodeIds", "Scene root references an unknown node.");
            if (!roots.insert(rootId).second) error("UAF056", path + ".rootNodeIds", "Scene root node IDs must be unique.");
        }
    }
    if (!document.activeSceneId.empty() && sceneIds.find(document.activeSceneId) == sceneIds.end())
        error("UAF057", "activeSceneId", "Active scene reference does not resolve.");

    for (std::size_t i = 0; i < document.materials.size(); ++i) {
        for (const auto& [role, textureId] : document.materials[i].textureByRole) {
            if (textureIds.find(textureId) == textureIds.end())
                error("UAF037", "materials[" + std::to_string(i) + "].textureByRole." + role, "Texture reference does not resolve.");
        }
    }

    std::set<std::string> morphIds;
    for (std::size_t i = 0; i < document.morphTargets.size(); ++i) {
        const auto& morph = document.morphTargets[i];
        const auto path = "morphTargets[" + std::to_string(i) + "]";
        if (morph.id.empty())
            error("UAF038", path + ".id", "Morph target ID is required.");
        else if (!morphIds.insert(morph.id).second)
            error("UAF039", path + ".id", "Morph target IDs must be unique.");
        const MeshPrimitive* target = nullptr;
        for (const auto& mesh : document.meshes)
            for (const auto& primitive : mesh.primitives)
                if (primitive.id == morph.meshPrimitiveId) target = &primitive;
        if (!target)
            error("UAF040", path + ".meshPrimitiveId", "Morph target primitive reference does not resolve.");
        else {
            if (!morph.positionDeltas.empty() && morph.positionDeltas.size() != target->positions.size())
                error("UAF041", path + ".positionDeltas", "Position delta count must match target vertex count.");
            if (!morph.normalDeltas.empty() && morph.normalDeltas.size() != target->positions.size())
                error("UAF042", path + ".normalDeltas", "Normal delta count must match target vertex count.");
        }
    }

    for (std::size_t i = 0; i < document.expressions.size(); ++i) {
        for (const auto& [morphId, weight] : document.expressions[i].morphWeights) {
            if (morphIds.find(morphId) == morphIds.end())
                error("UAF043", "expressions[" + std::to_string(i) + "].morphWeights." + morphId, "Expression references an unknown morph target.");
            if (!std::isfinite(weight))
                error("UAF044", "expressions[" + std::to_string(i) + "].morphWeights." + morphId, "Expression weights must be finite.");
        }
    }



    for (std::size_t i = 0; i < document.slAnimations.size(); ++i) {
        const auto& animation = document.slAnimations[i];
        const auto path = "slAnimations[" + std::to_string(i) + "]";
        if (!std::isfinite(animation.duration) || animation.duration < 0.0f)
            error("UAF070", path + ".duration", "SL animation duration must be finite and non-negative.");
        const bool finiteLoop = std::isfinite(animation.loopInPoint) && std::isfinite(animation.loopOutPoint);
        if (!finiteLoop || animation.loopInPoint < 0.0f || animation.loopOutPoint < 0.0f ||
            animation.loopInPoint > animation.duration || animation.loopOutPoint > animation.duration ||
            (animation.loop != 0 && animation.loopInPoint > animation.loopOutPoint))
            error("UAF071", path + ".loop", "SL loop points must be finite, ordered and within the animation duration.");
        if (!std::isfinite(animation.easeInDuration) || !std::isfinite(animation.easeOutDuration) ||
            animation.easeInDuration < 0.0f || animation.easeOutDuration < 0.0f)
            error("UAF072", path + ".ease", "SL ease durations must be finite and non-negative.");
        std::set<std::string> jointNames;
        for (std::size_t j = 0; j < animation.joints.size(); ++j) {
            const auto& joint = animation.joints[j];
            const auto jointPath = path + ".joints[" + std::to_string(j) + "]";
            if (joint.name.empty()) error("UAF073", jointPath + ".name", "SL joint name is required.");
            else if (!jointNames.insert(joint.name).second)
                error("UAF074", jointPath + ".name", "SL joint names must be unique within one animation.");
        }
        for (std::size_t c = 0; c < animation.constraints.size(); ++c) {
            const auto& constraint = animation.constraints[c];
            const auto constraintPath = path + ".constraints[" + std::to_string(c) + "]";
            if (constraint.chainLength > animation.joints.size())
                error("UAF075", constraintPath + ".chainLength", "Constraint chain length cannot exceed the animation joint count.");
            const double values[] = {constraint.sourceOffset.x, constraint.sourceOffset.y, constraint.sourceOffset.z,
                constraint.targetOffset.x, constraint.targetOffset.y, constraint.targetOffset.z,
                constraint.targetDirection.x, constraint.targetDirection.y, constraint.targetDirection.z,
                constraint.easeInStart, constraint.easeInStop, constraint.easeOutStart, constraint.easeOutStop};
            for (double value : values) if (!std::isfinite(value)) {
                error("UAF076", constraintPath, "SL constraint values must be finite.");
                break;
            }
        }
    }

    return issues;
}

} // namespace uac
