#pragma once

#include "core/AvatarDocument.h"

#include <cstdint>
#include <string>
#include <vector>

namespace uac {

struct SlLlmMorphVertex {
    std::uint32_t vertexIndex{0};
    Vec3 coordinate;
    Vec3 normal;
    Vec3 binormal;
    Vec2 uv;
};

struct SlLlmMorph {
    std::string name;
    std::vector<SlLlmMorphVertex> vertices;
};

struct SlLlmMeshData {
    bool hasWeights{false};
    bool hasDetailTexCoords{false};
    Vec3 position;
    Vec3 rotationRadians;
    std::uint8_t rotationOrder{0};
    Vec3 scale{1.0, 1.0, 1.0};
    std::vector<Vec3> positions;
    std::vector<Vec3> normals;
    std::vector<Vec3> binormals;
    std::vector<Vec2> texCoords;
    std::vector<Vec2> detailTexCoords;
    // SL packs joint index and interpolation fraction into the integral/fractional
    // portions of this float. Preserve it verbatim until the expanded joint list
    // semantics have been resolved against the skeleton.
    std::vector<float> packedSkinWeights;
    std::vector<std::uint32_t> indices;
    std::vector<std::string> skinJointNames;
    std::vector<SlLlmMorph> morphs;
    std::vector<std::pair<std::int32_t, std::int32_t>> vertexRemaps;
};

struct SlLlmReadResult {
    bool success{false};
    std::string error;
};

SlLlmReadResult readSlLlmFile(const std::string& path, SlLlmMeshData& output);
SlLlmReadResult decodeSlLlm(const std::vector<std::uint8_t>& bytes, SlLlmMeshData& output);

} // namespace uac
