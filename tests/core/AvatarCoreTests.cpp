#include "core/AvatarValidation.h"
#include "conversion/ConversionReport.h"
#include "formats/FormatAdapter.h"
#include "formats/SlAnimCodec.h"
#include "formats/SlAnimAdapter.h"
#include "formats/SlLlmCodec.h"
#include "formats/SlLlmAdapter.h"
#include "formats/SlSkeletonProfile.h"
#include "formats/SlAnimSkeletonBinding.h"
#include "formats/SlAnimDecodedTracks.h"
#include "formats/AnimationConversion.h"
#include "formats/BvhAdapter.h"
#include "formats/SkeletonMapping.h"
#ifdef UAC_ENABLE_GLTF
#include "formats/CgltfAdapter.h"
#endif

#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace uac;

static bool hasCode(const std::vector<ValidationIssue>& issues, const std::string& code) {
    for (const auto& issue : issues) if (issue.code == code) return true;
    return false;
}

#ifdef UAC_ENABLE_GLTF
static void appendU32(std::vector<unsigned char>& bytes, std::uint32_t value) {
    bytes.push_back(static_cast<unsigned char>(value & 0xff));
    bytes.push_back(static_cast<unsigned char>((value >> 8) & 0xff));
    bytes.push_back(static_cast<unsigned char>((value >> 16) & 0xff));
    bytes.push_back(static_cast<unsigned char>((value >> 24) & 0xff));
}

static void appendU16(std::vector<unsigned char>& bytes, std::uint16_t value) {
    bytes.push_back(static_cast<unsigned char>(value & 0xff));
    bytes.push_back(static_cast<unsigned char>((value >> 8) & 0xff));
}

static void appendFloat(std::vector<unsigned char>& bytes, float value) {
    unsigned char raw[sizeof(float)];
    std::memcpy(raw, &value, sizeof(float));
    bytes.insert(bytes.end(), raw, raw + sizeof(float));
}

static std::filesystem::path writeTriangleGlb() {
    const std::string json =
        "{\"asset\":{\"version\":\"2.0\",\"generator\":\"UAC test fixture\"},"
        "\"buffers\":[{\"byteLength\":42}],"
        "\"bufferViews\":["
        "{\"buffer\":0,\"byteOffset\":0,\"byteLength\":36,\"target\":34962},"
        "{\"buffer\":0,\"byteOffset\":36,\"byteLength\":6,\"target\":34963}],"
        "\"accessors\":["
        "{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\",\"min\":[0,0,0],\"max\":[1,1,0]},"
        "{\"bufferView\":1,\"componentType\":5123,\"count\":3,\"type\":\"SCALAR\"}],"
        "\"meshes\":[{\"name\":\"Triangle\",\"primitives\":[{\"attributes\":{\"POSITION\":0},\"indices\":1,\"mode\":4}]}]}";

    std::vector<unsigned char> binary;
    const float vertices[] = {0,0,0, 1,0,0, 0,1,0};
    for (float value : vertices) appendFloat(binary, value);
    appendU16(binary, 0);
    appendU16(binary, 1);
    appendU16(binary, 2);

    std::string paddedJson = json;
    while (paddedJson.size() % 4 != 0) paddedJson.push_back(' ');
    while (binary.size() % 4 != 0) binary.push_back(0);

    std::vector<unsigned char> glb;
    const std::uint32_t totalLength = static_cast<std::uint32_t>(12 + 8 + paddedJson.size() + 8 + binary.size());
    appendU32(glb, 0x46546c67); // glTF
    appendU32(glb, 2);
    appendU32(glb, totalLength);
    appendU32(glb, static_cast<std::uint32_t>(paddedJson.size()));
    appendU32(glb, 0x4e4f534a); // JSON
    glb.insert(glb.end(), paddedJson.begin(), paddedJson.end());
    appendU32(glb, static_cast<std::uint32_t>(binary.size()));
    appendU32(glb, 0x004e4942); // BIN
    glb.insert(glb.end(), binary.begin(), binary.end());

    const auto path = std::filesystem::temp_directory_path() / "uac-triangle-fixture.glb";
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(glb.data()), static_cast<std::streamsize>(glb.size()));
    return path;
}
static std::filesystem::path writeSkinnedGlb() {
    const std::string json =
        "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":168}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":36},{\"buffer\":0,\"byteOffset\":36,\"byteLength\":12},{\"buffer\":0,\"byteOffset\":48,\"byteLength\":48},{\"buffer\":0,\"byteOffset\":96,\"byteLength\":6},{\"buffer\":0,\"byteOffset\":104,\"byteLength\":64}],"
        "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},{\"bufferView\":1,\"componentType\":5121,\"count\":3,\"type\":\"VEC4\"},{\"bufferView\":2,\"componentType\":5126,\"count\":3,\"type\":\"VEC4\"},{\"bufferView\":3,\"componentType\":5123,\"count\":3,\"type\":\"SCALAR\"},{\"bufferView\":4,\"componentType\":5126,\"count\":1,\"type\":\"MAT4\"}],"
        "\"nodes\":[{\"name\":\"Root\"},{\"name\":\"Body\",\"mesh\":0,\"skin\":0}],"
        "\"skins\":[{\"name\":\"Rig\",\"joints\":[0],\"inverseBindMatrices\":4}],"
        "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"JOINTS_0\":1,\"WEIGHTS_0\":2},\"indices\":3}]}],"
        "\"scenes\":[{\"nodes\":[0,1]}],\"scene\":0}";
    std::vector<unsigned char> binary;
    const float vertices[] = {0,0,0,1,0,0,0,1,0};
    for (float v : vertices) appendFloat(binary,v);
    for (int i=0;i<3;++i) { binary.push_back(0); binary.push_back(0); binary.push_back(0); binary.push_back(0); }
    for (int i=0;i<3;++i) { appendFloat(binary,1); appendFloat(binary,0); appendFloat(binary,0); appendFloat(binary,0); }
    appendU16(binary,0); appendU16(binary,1); appendU16(binary,2);
    while (binary.size()<104) binary.push_back(0);
    const float identity[] = {1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    for (float v : identity) appendFloat(binary,v);
    std::string paddedJson=json;
    while (paddedJson.size()%4) paddedJson.push_back(' ');
    std::vector<unsigned char> glb;
    appendU32(glb,0x46546c67); appendU32(glb,2);
    appendU32(glb,static_cast<std::uint32_t>(12+8+paddedJson.size()+8+binary.size()));
    appendU32(glb,static_cast<std::uint32_t>(paddedJson.size())); appendU32(glb,0x4e4f534a);
    glb.insert(glb.end(),paddedJson.begin(),paddedJson.end());
    appendU32(glb,static_cast<std::uint32_t>(binary.size())); appendU32(glb,0x004e4942);
    glb.insert(glb.end(),binary.begin(),binary.end());
    const auto path=std::filesystem::temp_directory_path()/"uac-skinned-fixture.glb";
    std::ofstream file(path,std::ios::binary);
    file.write(reinterpret_cast<const char*>(glb.data()),static_cast<std::streamsize>(glb.size()));
    return path;
}

#endif

int main() {
    AvatarDocument document;
    document.id = "avatar-test";
    document.name = "Test Avatar";
    assert(validateAvatarDocument(document).empty());

    AvatarDocument sceneValidation;
    sceneValidation.id = "scene-validation";
    SceneNode sceneNodeA; sceneNodeA.id = "node-a"; sceneNodeA.parentId = "node-b";
    SceneNode sceneNodeB; sceneNodeB.id = "node-b"; sceneNodeB.parentId = "node-a";
    sceneValidation.nodes = {sceneNodeA, sceneNodeB};
    Scene sceneRecord; sceneRecord.id = "scene-main"; sceneRecord.rootNodeIds = {"missing-node"};
    sceneValidation.scenes.push_back(sceneRecord);
    sceneValidation.activeSceneId = "missing-scene";
    const auto sceneIssues = validateAvatarDocument(sceneValidation);
    assert(hasCode(sceneIssues, "UAF052"));
    assert(hasCode(sceneIssues, "UAF055"));
    assert(hasCode(sceneIssues, "UAF057"));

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

#ifdef UAC_ENABLE_GLTF
    CgltfAdapter gltf;
    assert(gltf.descriptor().id == "gltf-2.0");
    const auto fixture = writeTriangleGlb();
    AvatarDocument imported;
    const auto importResult = gltf.importFile(fixture.string(), imported);
    assert(importResult.success);
    assert(imported.meshes.size() == 1);
    assert(imported.meshes[0].primitives.size() == 1);
    assert(imported.meshes[0].primitives[0].positions.size() == 3);
    assert(imported.meshes[0].primitives[0].indices.size() == 3);
    assert(imported.meshes[0].primitives[0].indices[2] == 2);
    std::filesystem::remove(fixture);

    const auto skinnedFixture = writeSkinnedGlb();
    AvatarDocument skinned;
    const auto skinResult = gltf.importFile(skinnedFixture.string(), skinned);
    assert(skinResult.success);
    assert(skinned.skeletons.size() == 1);
    assert(skinned.skeletons[0].joints.size() == 1);
    assert(skinned.skeletons[0].joints[0].inverseBindMatrix.size() == 16);
    assert(skinned.nodes.size() == 2);
    assert(skinned.nodes[1].meshId == skinned.meshes[0].id);
    assert(skinned.nodes[1].skeletonId == skinned.skeletons[0].id);
    assert(skinned.scenes.size() == 1);
    assert(skinned.activeSceneId == skinned.scenes[0].id);
    assert(skinned.scenes[0].rootNodeIds.size() == 2);
    assert(skinned.meshes[0].primitives[0].skeletonId == skinned.skeletons[0].id);
    assert(skinned.meshes[0].primitives[0].skinWeights.size() == 3);
    assert(skinned.meshes[0].primitives[0].skinWeights[0].size() == 1);
    assert(skinned.meshes[0].primitives[0].skinWeights[0][0].jointId == skinned.skeletons[0].joints[0].id);
    assert(skinned.meshes[0].primitives[0].skinWeights[0][0].weight == 1.0);
    assert(validateAvatarDocument(skinned).empty());
    std::filesystem::remove(skinnedFixture);

    AvatarDocument rejected;
    const auto exportResult = gltf.exportFile(imported, "not-written.glb");
    assert(!exportResult.success);
    assert(!exportResult.error.empty());
#endif

    SlAnimation sl; sl.duration=1.5f; sl.basePriority=300; sl.loopInPoint=0.25f; sl.loopOutPoint=1.25f; sl.loop=1; sl.easeInDuration=0.1f; sl.easeOutDuration=0.2f; sl.handPose=2;
    SlAnimJoint sj; sj.name="mPelvis"; sj.priority=4; sj.rotationKeys.push_back({32768,{{1000,2000,3000}}}); sj.positionKeys.push_back({65535,{{32768,32768,32768}}}); sl.joints.push_back(sj);
    SlAnimConstraint sc; sc.chainLength=1; sc.sourceVolume="source"; sc.targetVolume="target"; sc.targetDirection={0,1,0}; sl.constraints.push_back(sc);
    std::vector<std::uint8_t> slBytes; assert(encodeSlAnim(sl,slBytes).success); assert(slBytes.size()>12 && slBytes[4]==44 && slBytes[5]==1 && slBytes[6]==0 && slBytes[7]==0); SlAnimation slRead; assert(decodeSlAnim(slBytes,slRead).success);
    assert(slRead.duration==sl.duration && slRead.basePriority==300 && slRead.loop==1 && slRead.joints.size()==1 && slRead.joints[0].rotationKeys[0].rotation[2]==3000);
    assert(slRead.constraints.size()==1 && slRead.constraints[0].targetVolume=="target");
    assert(decodeSlAnimTime(65535,slRead.duration)==slRead.duration); const auto decodedRot=decodeSlAnimRotation({{32768,32768,32768}}); assert(decodedRot.w>0.99); const auto decodedPos=decodeSlAnimPosition({{32768,32768,32768}}); assert(std::abs(decodedPos.x)<0.001); std::vector<std::uint8_t> slAgain; assert(encodeSlAnim(slRead,slAgain).success && slAgain==slBytes);
    auto slTruncated=slBytes; slTruncated.pop_back(); assert(!decodeSlAnim(slTruncated,slRead).success); auto slTrailing=slBytes; slTrailing.push_back(0); assert(!decodeSlAnim(slTrailing,slRead).success);
    SlAnimAdapter slAdapter; assert(slAdapter.descriptor().id=="secondlife-anim-1.0");
    AvatarDocument slDocument; slDocument.slAnimations.push_back(sl);
    const auto slPath=std::filesystem::temp_directory_path()/"uac-sl-animation-test.anim";
    assert(slAdapter.exportFile(slDocument,slPath.string()).success); AvatarDocument slImported;
    assert(slAdapter.importFile(slPath.string(),slImported).success && slImported.slAnimations.size()==1);
    assert(slImported.slAnimations[0].joints[0].name=="mPelvis"); std::filesystem::remove(slPath);
    AvatarDocument slValidationDoc; slValidationDoc.id="sl-validation"; slValidationDoc.slAnimations.push_back(sl);
    assert(validateAvatarDocument(slValidationDoc).empty());
    slValidationDoc.slAnimations[0].loopOutPoint=sl.duration+1.0f;
    assert(hasCode(validateAvatarDocument(slValidationDoc),"UAF071"));

    std::vector<std::uint8_t> llmBytes;
    auto u8=[&](std::uint8_t v){llmBytes.push_back(v);};
    auto u16=[&](std::uint16_t v){u8(static_cast<std::uint8_t>(v));u8(static_cast<std::uint8_t>(v>>8));};
    auto u32=[&](std::uint32_t v){for(int i=0;i<4;++i)u8(static_cast<std::uint8_t>(v>>(i*8)));};
    auto f32=[&](float v){std::uint32_t u;std::memcpy(&u,&v,4);u32(u);};
    auto v3=[&](float x,float y,float z){f32(x);f32(y);f32(z);};
    auto v2=[&](float x,float y){f32(x);f32(y);};
    const char magic[]="Linden Binary Mesh 1.0";
    llmBytes.insert(llmBytes.end(),magic,magic+24);
    u8(0);u8(0);v3(0,0,0);v3(0,0,0);u8(0);v3(1,1,1);u16(3);
    v3(0,0,0);v3(1,0,0);v3(0,1,0);
    v3(0,0,1);v3(0,0,1);v3(0,0,1);
    v3(1,0,0);v3(1,0,0);v3(1,0,0);
    v2(0.1f,0.2f);v2(0.9f,0.2f);v2(0.1f,0.8f);
    u16(1);u16(0);u16(1);u16(2);
    const char marker[]="End Morphs";
    llmBytes.insert(llmBytes.end(),marker,marker+sizeof(marker)-1);
    llmBytes.resize(llmBytes.size()+64-(sizeof(marker)-1),0);
    u32(0);
    SlLlmMeshData llmMesh;
    assert(decodeSlLlm(llmBytes,llmMesh).success);
    assert(llmMesh.positions.size()==3 && llmMesh.indices.size()==3);
    assert(llmMesh.texCoords.size()==3 && std::abs(llmMesh.texCoords[2].y-0.8)<0.0001);

    const auto llmPath=std::filesystem::temp_directory_path()/"uac-sl-base-mesh.llm";
    { std::ofstream out(llmPath,std::ios::binary); out.write(reinterpret_cast<const char*>(llmBytes.data()),static_cast<std::streamsize>(llmBytes.size())); }
    SlLlmAdapter llmAdapter;
    assert(llmAdapter.descriptor().id=="secondlife-llm-1.0");
    AvatarDocument slMeshDocument;
    const auto llmImport=llmAdapter.importFile(llmPath.string(),slMeshDocument);
    assert(llmImport.success);
    assert(slMeshDocument.meshes.size()==1);
    assert(slMeshDocument.meshes[0].primitives[0].positions.size()==3);
    assert(slMeshDocument.meshes[0].primitives[0].uvSets.at("sl_uv0").size()==3);
    assert(!llmAdapter.exportFile(slMeshDocument,"unsupported.llm").success);
    std::filesystem::remove(llmPath);

    auto badLlm=llmBytes;badLlm.pop_back();assert(!decodeSlLlm(badLlm,llmMesh).success);
    badLlm=llmBytes;badLlm[0]='X';assert(!decodeSlLlm(badLlm,llmMesh).success);

    Skeleton slSkeleton;
    const auto slSkeletonResult = loadSlSkeletonXml(
        (std::filesystem::path(UAC_SOURCE_DIR) / "resources/sl/avatar_skeleton.xml").string(), slSkeleton);
    assert(slSkeletonResult.success);
    assert(slSkeletonResult.stats.boneCount == 133);
    assert(slSkeletonResult.stats.collisionVolumeCount == 26);
    assert(slSkeleton.joints.size() == 133);
    assert(slSkeleton.joints.front().name == "mPelvis");
    assert(!slSkeleton.joints.front().localTransform.empty());
    assert(!slSkeleton.extensions.empty());

    const auto bvhForMapping = parseBvhText(
        "HIERARCHY ROOT Hips { OFFSET 0 0 0 CHANNELS 3 Zrotation Xrotation Yrotation "
        "JOINT Spine { OFFSET 0 10 0 CHANNELS 3 Zrotation Xrotation Yrotation "
        "JOINT Head { OFFSET 0 10 0 CHANNELS 3 Zrotation Xrotation Yrotation } } } "
        "MOTION Frames: 1 Frame Time: 0.0333333 0 0 0 0 0 0 0 0 0");
    assert(bvhForMapping.success);
    const auto slMappingProfile = makeBvhToSlClassicMappingProfile();
    AnimationClip bvhClipWithTranslation = bvhForMapping.animation;
    AnimationTrack rootTranslation;
    rootTranslation.id = "root-translation";
    rootTranslation.targetJointId = "bvh:Hips";
    rootTranslation.path = AnimationChannelPath::Translation;
    rootTranslation.vectorKeys.push_back({0.0, {0.1, 0.0, 0.0}});
    bvhClipWithTranslation.tracks.push_back(rootTranslation);
    const auto mappedBvhClip = mapAnimationClipJoints(
        bvhClipWithTranslation, bvhForMapping.skeleton, slSkeleton, slMappingProfile);
    assert(mappedBvhClip.success);
    assert(mappedBvhClip.mappedClip.tracks.size() == 3);
    assert(mappedBvhClip.mappedClip.tracks[0].targetJointId == "sl:mPelvis");
    assert(mappedBvhClip.mappedClip.extensions.at("org.uac.skeleton_mapping.rest_pose_correction") == "not-applied");
    assert(mappedBvhClip.mappedClip.extensions.at("org.uac.skeleton_mapping.translation_policy") == "omitted-until-target-policy");
    assert(mappedBvhClip.unsupportedSourceChannels.size() == 1);

    Skeleton retargetSource;
    retargetSource.id = "retarget-source";
    retargetSource.coordinateSystem = "test-right-handed";
    Joint sourcePelvis;
    sourcePelvis.id = "src:pelvis";
    sourcePelvis.name = "Hips";
    sourcePelvis.localTransform = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    retargetSource.joints.push_back(sourcePelvis);
    Skeleton retargetTarget;
    retargetTarget.id = "retarget-target";
    retargetTarget.coordinateSystem = "test-right-handed";
    Joint targetPelvis;
    targetPelvis.id = "dst:pelvis";
    targetPelvis.name = "Pelvis";
    targetPelvis.localTransform = {0,1,0,0, -1,0,0,0, 0,0,1,0, 0,0,0,1};
    retargetTarget.joints.push_back(targetPelvis);
    SkeletonMappingProfile retargetProfile;
    retargetProfile.id = "unit-test-bind-pose-correction";
    retargetProfile.sourceJointToTargetJoint["Hips"] = "Pelvis";
    retargetProfile.applyRestPoseCorrection = true;
    AnimationClip neutralClip;
    AnimationTrack neutralRotation;
    neutralRotation.id = "neutral-rotation";
    neutralRotation.targetJointId = "src:pelvis";
    neutralRotation.path = AnimationChannelPath::Rotation;
    neutralRotation.rotationKeys.push_back({0.0, {0.0, 0.0, 0.0, 1.0}});
    neutralClip.tracks.push_back(neutralRotation);
    const auto correctedClip = mapAnimationClipJoints(
        neutralClip, retargetSource, retargetTarget, retargetProfile);
    assert(correctedClip.success);
    assert(correctedClip.mappedClip.tracks.size() == 1);
    const auto correctedQ = correctedClip.mappedClip.tracks[0].rotationKeys[0].value;
    assert(std::abs(correctedQ.z - 0.70710678118) < 1e-5);
    assert(std::abs(correctedQ.w - 0.70710678118) < 1e-5);
    assert(correctedClip.mappedClip.extensions.at("org.uac.skeleton_mapping.rest_pose_correction") == "applied");

    SlAnimation bindTestAnimation;
    SlAnimJoint bindPelvis; bindPelvis.name = "mPelvis";
    SlAnimJoint bindUnknown; bindUnknown.name = "mFutureJoint";
    bindTestAnimation.joints = {bindPelvis, bindUnknown};
    const auto binding = bindSlAnimationToSkeleton(bindTestAnimation, slSkeleton);
    assert(binding.success);
    assert(!binding.complete());
    assert(binding.bindings.size() == 1);
    assert(binding.bindings[0].skeletonJointId == "sl:mPelvis");
    assert(binding.unmatchedAnimationJoints.size() == 1);
    assert(binding.unmatchedAnimationJoints[0] == "mFutureJoint");

    SlAnimation decodedAnimation;
    decodedAnimation.duration = 2.0f;
    SlAnimJoint decodedPelvis; decodedPelvis.name = "mPelvis"; decodedPelvis.priority = 6;
    decodedPelvis.rotationKeys = {
        {32768, {{32768,32768,32768}}},
        {32768, {{40000,32768,32768}}},
        {65535, {{32768,32768,32768}}}
    };
    decodedPelvis.positionKeys = {
        {65535, {{32768,32768,32768}}},
        {0, {{32768,32768,32768}}}
    };
    SlAnimJoint decodedUnknown; decodedUnknown.name = "mNotInSkeleton";
    decodedAnimation.joints = {decodedPelvis, decodedUnknown};
    const auto decodedTracks = decodeSlAnimationTracks(decodedAnimation, slSkeleton);
    assert(decodedTracks.success);
    assert(decodedTracks.tracks.size() == 1);
    assert(decodedTracks.tracks[0].targetJointId == "sl:mPelvis");
    assert(decodedTracks.tracks[0].priority == 6);
    assert(decodedTracks.tracks[0].rotations.size() == 2); // Duplicate time is last-key-wins.
    assert(decodedTracks.tracks[0].rotations[0].timeSeconds <= decodedTracks.tracks[0].rotations[1].timeSeconds);
    assert(decodedTracks.tracks[0].positions.size() == 2);
    assert(decodedTracks.unmatchedJointNames.size() == 1);

    const std::string bvhFixture =
        "HIERARCHY ROOT Hips { OFFSET 0 0 0 CHANNELS 6 Xposition Yposition Zposition Zrotation Xrotation Yrotation "
        "JOINT Chest { OFFSET 0 10 0 CHANNELS 3 Zrotation Xrotation Yrotation End Site { OFFSET 0 5 0 } } } "
        "MOTION Frames: 2 Frame Time: 0.5 "
        "0 0 0 0 0 0 0 0 0 "
        "1 2 3 90 0 0 0 0 0";
    const auto bvh = parseBvhText(bvhFixture);
    assert(bvh.success);
    assert(bvh.skeleton.joints.size() == 3);
    assert(bvh.skeleton.joints[0].name == "Hips");
    assert(bvh.skeleton.joints[1].parentId == "bvh:Hips");
    assert(bvh.animation.durationSeconds == 0.5);
    assert(bvh.animation.tracks.size() == 3);
    assert(bvh.animation.tracks[0].path == AnimationChannelPath::Rotation);
    assert(bvh.animation.tracks[1].path == AnimationChannelPath::Translation);
    assert(bvh.animation.tracks[1].vectorKeys.size() == 2);
    assert(std::abs(bvh.animation.tracks[1].vectorKeys[1].value.x - 0.01) < 1e-9);
    const auto badBvh = parseBvhText("HIERARCHY ROOT Broken { OFFSET 0 0 0 CHANNELS 1 Xrotation } MOTION Frames: 1 Frame Time: 0.1");
    assert(!badBvh.success);

    const auto duplicateBvh = parseBvhText(
        "HIERARCHY ROOT Hips { OFFSET 0 0 0 CHANNELS 0 "
        "JOINT Arm { OFFSET 0 1 0 CHANNELS 0 } "
        "JOINT Arm { OFFSET 0 -1 0 CHANNELS 0 } } "
        "MOTION Frames: 0 Frame Time: 0.0333333");
    assert(!duplicateBvh.success);
    BvhImportOptions tightJointLimit;
    tightJointLimit.maxJoints = 2;
    assert(!parseBvhText(bvhFixture, tightJointLimit).success);
    BvhImportOptions tightMotionLimit;
    tightMotionLimit.maxTotalMotionValues = 2;
    assert(!parseBvhText(bvhFixture, tightMotionLimit).success);
    BvhImportOptions tightInputLimit;
    tightInputLimit.maxInputBytes = 8;
    assert(!parseBvhText(bvhFixture, tightInputLimit).success);

    const auto portableClip = convertSlAnimationToUaf(
        decodedAnimation, slSkeleton, "clip-test", "SL Test Clip");
    assert(portableClip.success);
    assert(portableClip.clip.id == "clip-test");
    assert(portableClip.clip.durationSeconds == decodedAnimation.duration);
    assert(portableClip.clip.tracks.size() == 2);
    assert(portableClip.clip.tracks[0].targetJointId == "sl:mPelvis");
    assert(portableClip.clip.tracks[0].path == AnimationChannelPath::Rotation);
    assert(portableClip.clip.tracks[0].rotationKeys.size() == 2);
    assert(portableClip.clip.tracks[1].path == AnimationChannelPath::Translation);
    assert(portableClip.clip.tracks[1].vectorKeys.size() == 2);
    assert(portableClip.unmatchedJointNames.size() == 1);



    AvatarDocument slProfile;
    const auto slProfileResult = loadBuiltInSlAvatarProfile(
        (std::filesystem::path(UAC_SOURCE_DIR) / "resources/sl").string(), slProfile);
    assert(slProfileResult.success);
    assert(slProfile.skeletons.size() == 1);
    assert(slProfile.skeletons[0].joints.size() == 133);
    assert(slProfile.extensions.at("org.secondlife.profile.id") == "secondlife.classic-avatar");
    assert(validateAvatarDocument(slProfile).empty());

    std::cout << "UAF core tests passed\n";
    return 0;
}
