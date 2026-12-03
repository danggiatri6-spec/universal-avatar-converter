#include "core/AvatarValidation.h"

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

    std::cout << "UAF core tests passed\n";
    return 0;
}
