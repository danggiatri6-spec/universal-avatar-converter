#include "core/AvatarValidation.h"
#include "conversion/ConversionReport.h"
#include "formats/FormatAdapter.h"

#include <cassert>
#include <iostream>

using namespace uac;

int main() {
    AvatarDocument document;
    document.id = "avatar-test";
    document.name = "Test Avatar";

    auto issues = validateAvatarDocument(document);
    assert(issues.empty());

    Mesh mesh;
    mesh.id = "mesh-body";
    MeshPrimitive primitive;
    primitive.id = "body-primitive";
    primitive.positions = {{0,0,0}, {1,0,0}, {0,1,0}};
    primitive.indices = {0,1,2};
    mesh.primitives.push_back(primitive);
    document.meshes.push_back(mesh);
    issues = validateAvatarDocument(document);
    assert(issues.empty());

    document.meshes[0].primitives[0].indices.push_back(9);
    issues = validateAvatarDocument(document);
    assert(!issues.empty());
    assert(issues.front().code == "UAF012");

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
