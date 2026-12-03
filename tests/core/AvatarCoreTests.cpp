#include "core/AvatarValidation.h"
#include "conversion/ConversionReport.h"
#include "formats/FormatAdapter.h"

#include <cassert>
#include <iostream>

using namespace uac;

static bool hasCode(const std::vector<ValidationIssue>& issues, const std::string& code) {
    for (const auto& issue : issues) if (issue.code == code) return true;
    return false;
}

int main() {
    AvatarDocument document;
    document.id = "avatar-test";
    document.name = "Test Avatar";

    assert(validateAvatarDocument(document).empty());

    Material material;
    material.id = "mat-body";
    document.materials.push_back(material);

    Texture texture;
    texture.id = "tex-base";
    texture.source.uri = "textures/body.png";
    document.textures.push_back(texture);
    document.materials[0].textureByRole["baseColor"] = "tex-base";

    Skeleton skeleton;
    skeleton.id = "skeleton-main";
    Joint root;
    root.id = "joint-root";
    root.localTransform = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    skeleton.joints.push_back(root);
    document.skeletons.push_back(skeleton);

    Mesh mesh;
    mesh.id = "mesh-body";
    MeshPrimitive primitive;
    primitive.id = "body-primitive";
    primitive.materialId = "mat-body";
    primitive.skeletonId = "skeleton-main";
    primitive.positions = {{0,0,0}, {1,0,0}, {0,1,0}};
    primitive.normals = {{0,0,1}, {0,0,1}, {0,0,1}};
    primitive.tangents = {{1,0,0,1}, {1,0,0,1}, {1,0,0,1}};
    primitive.indices = {0,1,2};
    primitive.uvSets["uv0"] = {{0,0}, {1,0}, {0,1}};
    primitive.skinWeights = {{{"joint-root", 1.0}}, {{"joint-root", 1.0}}, {{"joint-root", 1.0}}};
    mesh.primitives.push_back(primitive);
    document.meshes.push_back(mesh);

    MorphTarget morph;
    morph.id = "morph-smile";
    morph.name = "Smile";
    morph.meshPrimitiveId = "body-primitive";
    morph.positionDeltas = {{0,0,0}, {0,0,0}, {0,0,0}};
    document.morphTargets.push_back(morph);
    Expression expression;
    expression.id = "expression-happy";
    expression.morphWeights["morph-smile"] = 0.75;
    document.expressions.push_back(expression);

    assert(validateAvatarDocument(document).empty());

    document.meshes[0].primitives[0].indices.push_back(9);
    assert(hasCode(validateAvatarDocument(document), "UAF012"));
    document.meshes[0].primitives[0].indices = {0,1,2};

    document.meshes[0].primitives[0].materialId = "missing-material";
    assert(hasCode(validateAvatarDocument(document), "UAF017"));
    document.meshes[0].primitives[0].materialId = "mat-body";

    document.meshes[0].primitives[0].skinWeights[0][0].jointId = "missing-joint";
    assert(hasCode(validateAvatarDocument(document), "UAF028"));
    document.meshes[0].primitives[0].skinWeights[0][0].jointId = "joint-root";

    document.morphTargets[0].positionDeltas.pop_back();
    assert(hasCode(validateAvatarDocument(document), "UAF041"));
    document.morphTargets[0].positionDeltas.push_back({0,0,0});

    ConversionReport report;
    report.findings.push_back({ConversionDisposition::Preserved, "geometry", "meshes[0]", "meshes[0]", "Geometry retained."});
    report.findings.push_back({ConversionDisposition::Approximated, "material", "materials[0]", "materials[0]", "Shader graph simplified."});
    assert(report.hasLosses());
    assert(report.count(ConversionDisposition::Preserved) == 1);
    assert(report.count(ConversionDisposition::Approximated) == 1);

    FormatDescriptor descriptor;
    descriptor.id = "gltf";
    descriptor.name = "glTF 2.0";
    descriptor.extensions = {".gltf", ".glb"};
    descriptor.features.push_back({"skin", FeatureSupport::Full, FeatureSupport::Full, "Core skin support."});
    assert(descriptor.features.front().importSupport == FeatureSupport::Full);

    std::cout << "UAF core tests passed\n";
    return 0;
}
