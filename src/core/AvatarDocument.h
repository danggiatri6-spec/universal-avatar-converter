#pragma once

#include <array>
#include <cstdint>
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
    std::map<std::string, std::string> extensions;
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

struct SlAnimRotationKey { std::uint16_t time{0}; std::array<std::uint16_t, 3> rotation{{0, 0, 0}}; };
struct SlAnimPositionKey { std::uint16_t time{0}; std::array<std::uint16_t, 3> position{{0, 0, 0}}; };
struct SlAnimJoint { std::string name; std::int32_t priority{0}; std::vector<SlAnimRotationKey> rotationKeys; std::vector<SlAnimPositionKey> positionKeys; };
struct SlAnimConstraint { std::uint8_t chainLength{0}; std::uint8_t type{0}; std::string sourceVolume; Vec3 sourceOffset; std::string targetVolume; Vec3 targetOffset; Vec3 targetDirection; float easeInStart{0}; float easeInStop{0}; float easeOutStart{0}; float easeOutStop{0}; };
struct SlAnimation { std::uint16_t version{1}; std::uint16_t subVersion{0}; std::int32_t basePriority{0}; float duration{0}; std::string emoteName; float loopInPoint{0}; float loopOutPoint{0}; std::int32_t loop{0}; float easeInDuration{0}; float easeOutDuration{0}; std::uint32_t handPose{0}; std::vector<SlAnimJoint> joints; std::vector<SlAnimConstraint> constraints; };

// Portable animation representation. Native format records remain stored separately
// so platform-specific metadata can be preserved during conversion.
enum class AnimationChannelPath { Translation, Rotation, Scale, MorphWeights };
struct AnimationVectorKey { double timeSeconds{0.0}; Vec3 value; };
struct AnimationQuaternionKey { double timeSeconds{0.0}; Vec4 value; };
struct AnimationScalarKey { double timeSeconds{0.0}; double value{0.0}; };
struct AnimationTrack {
    std::string id;
    std::string targetJointId;
    AnimationChannelPath path{AnimationChannelPath::Translation};
    std::vector<AnimationVectorKey> vectorKeys;
    std::vector<AnimationQuaternionKey> rotationKeys;
    std::vector<AnimationScalarKey> scalarKeys;
    std::map<std::string, std::string> extensions;
};
struct AnimationClip {
    std::string id;
    std::string name;
    double durationSeconds{0.0};
    double loopInSeconds{0.0};
    double loopOutSeconds{0.0};
    bool looping{false};
    double easeInSeconds{0.0};
    double easeOutSeconds{0.0};
    std::int32_t priority{0};
    std::vector<AnimationTrack> tracks;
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
    std::vector<SlAnimation> slAnimations;
    std::vector<AnimationClip> animations;
    // Namespaced payloads preserve source-format features not yet represented by UAF.
    std::map<std::string, std::string> extensions;
};

} // namespace uac
