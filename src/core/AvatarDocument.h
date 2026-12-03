#pragma once

#include <map>
#include <string>
#include <vector>

namespace uac {

struct Vec2 { double x{0.0}; double y{0.0}; };
struct Vec3 { double x{0.0}; double y{0.0}; double z{0.0}; };
struct Vec4 { double x{0.0}; double y{0.0}; double z{0.0}; double w{1.0}; };

struct AssetReference {
    std::string uri;
    std::string mediaType;
    std::string sha256;
};

struct Texture {
    std::string id;
    std::string name;
    std::string role; // baseColor, normal, roughness, metallic, occlusion, emissive, custom
    AssetReference source;
    int width{0};
    int height{0};
    std::string colorSpace;
};

struct UvSet {
    std::string id;
    std::string name;
    std::vector<Vec2> coordinates; // One UV coordinate per vertex in the owning primitive.
};

struct Material {
    std::string id;
    std::string name;
    std::map<std::string, std::string> textureByRole;
    std::map<std::string, double> scalarProperties;
    std::map<std::string, std::string> extensions;
};

struct VertexInfluence {
    std::string jointId;
    double weight{0.0};
};

struct MeshPrimitive {
    std::string id;
    std::string materialId;
    std::string skeletonId; // Required when skinWeights are present.
    std::vector<Vec3> positions;
    std::vector<Vec3> normals;
    std::vector<Vec4> tangents;
    std::vector<unsigned int> indices;
    std::map<std::string, std::vector<Vec2>> uvSets;
    std::vector<std::vector<VertexInfluence>> skinWeights;
};

struct Mesh {
    std::string id;
    std::string name;
    std::vector<MeshPrimitive> primitives;
};

struct Joint {
    std::string id;
    std::string name;
    std::string parentId;
    // Column-major 4x4 matrices, represented explicitly as 16 values.
    std::vector<double> localTransform;
    std::vector<double> inverseBindMatrix;
};

struct Skeleton {
    std::string id;
    std::string name;
    std::vector<Joint> joints;
    std::string coordinateSystem;
    std::string bindPoseDescription;
};

struct SceneNode {
    std::string id;
    std::string name;
    std::string parentId;
    std::string meshId;
    std::string skeletonId;
    // Column-major 4x4 local transform relative to parent.
    std::vector<double> localTransform;
    std::map<std::string, std::string> extensions;
};

struct Scene {
    std::string id;
    std::string name;
    std::vector<std::string> rootNodeIds;
};

struct MorphTarget {
    std::string id;
    std::string name;
    std::string meshPrimitiveId;
    std::vector<Vec3> positionDeltas;
    std::vector<Vec3> normalDeltas;
};

struct Expression {
    std::string id;
    std::string name;
    std::map<std::string, double> morphWeights;
    std::map<std::string, std::string> extensions;
};

struct Provenance {
    std::string sourceFormat;
    std::string sourceApplication;
    std::string sourceVersion;
    std::string sourceAssetId;
    std::string sourceLicense;
};

struct AvatarDocument {
    std::string schemaVersion{"0.1.0"};
    std::string id;
    std::string name;
    std::string unit{"meter"};
    std::string coordinateSystem{"right-handed"};
    Provenance provenance;
    std::vector<Mesh> meshes;
    std::vector<Material> materials;
    std::vector<Texture> textures;
    std::vector<Skeleton> skeletons;
    std::vector<SceneNode> nodes;
    std::vector<Scene> scenes;
    std::string activeSceneId;
    std::vector<MorphTarget> morphTargets;
    std::vector<Expression> expressions;
    // Namespaced payloads preserve source-format features not yet represented by UAF.
    std::map<std::string, std::string> extensions;
};

} // namespace uac
