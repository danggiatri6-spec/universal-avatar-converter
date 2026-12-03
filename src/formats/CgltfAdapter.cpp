#include "formats/CgltfAdapter.h"

#include "core/AvatarValidation.h"
#include "cgltf.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <string>
#include <set>
#include <unordered_map>
#include <vector>

namespace uac {
namespace {

std::string objectId(const char* prefix, std::size_t index) {
    return std::string(prefix) + "-" + std::to_string(index);
}

void addFinding(ConversionReport& report, ConversionDisposition disposition,
                const std::string& feature, const std::string& source,
                const std::string& target, const std::string& explanation) {
    report.findings.push_back({disposition, feature, source, target, explanation});
}

bool readVec2(const cgltf_accessor* accessor, std::vector<Vec2>& output) {
    if (!accessor || cgltf_num_components(accessor->type) != 2) return false;
    output.resize(accessor->count);
    cgltf_float value[2]{};
    for (cgltf_size i = 0; i < accessor->count; ++i) {
        if (!cgltf_accessor_read_float(accessor, i, value, 2)) return false;
        output[i] = {value[0], value[1]};
    }
    return true;
}

bool readVec3(const cgltf_accessor* accessor, std::vector<Vec3>& output) {
    if (!accessor || cgltf_num_components(accessor->type) != 3) return false;
    output.resize(accessor->count);
    cgltf_float value[3]{};
    for (cgltf_size i = 0; i < accessor->count; ++i) {
        if (!cgltf_accessor_read_float(accessor, i, value, 3)) return false;
        output[i] = {value[0], value[1], value[2]};
    }
    return true;
}

bool readVec4(const cgltf_accessor* accessor, std::vector<Vec4>& output) {
    if (!accessor || cgltf_num_components(accessor->type) != 4) return false;
    output.resize(accessor->count);
    cgltf_float value[4]{};
    for (cgltf_size i = 0; i < accessor->count; ++i) {
        if (!cgltf_accessor_read_float(accessor, i, value, 4)) return false;
        output[i] = {value[0], value[1], value[2], value[3]};
    }
    return true;
}

std::vector<double> nodeLocalMatrix(const cgltf_node* node) {
    if (node && node->has_matrix) return std::vector<double>(node->matrix, node->matrix + 16);
    const double x=node?node->rotation[0]:0, y=node?node->rotation[1]:0, z=node?node->rotation[2]:0, w=node?node->rotation[3]:1;
    const double sx=node?node->scale[0]:1, sy=node?node->scale[1]:1, sz=node?node->scale[2]:1;
    const double tx=node?node->translation[0]:0, ty=node?node->translation[1]:0, tz=node?node->translation[2]:0;
    return {(1-2*(y*y+z*z))*sx,(2*(x*y+z*w))*sx,(2*(x*z-y*w))*sx,0,
      (2*(x*y-z*w))*sy,(1-2*(x*x+z*z))*sy,(2*(y*z+x*w))*sy,0,
      (2*(x*z+y*w))*sz,(2*(y*z-x*w))*sz,(1-2*(x*x+y*y))*sz,0,tx,ty,tz,1};
}

std::string textureId(const cgltf_data* data, const cgltf_texture* texture) {
    if (!texture) return {};
    return objectId("texture", static_cast<std::size_t>(cgltf_texture_index(data, texture)));
}

void addTextureReference(const cgltf_data* data, const cgltf_texture_view& view,
                         const std::string& role, Material& material) {
    if (view.texture) {
        material.textureByRole[role] = textureId(data, view.texture);
        material.scalarProperties[role + ".texCoord"] = static_cast<double>(view.texcoord);
        if (view.has_transform) {
            material.extensions["KHR_texture_transform." + role] =
                "offset=" + std::to_string(view.transform.offset[0]) + "," +
                std::to_string(view.transform.offset[1]) + ";rotation=" +
                std::to_string(view.transform.rotation) + ";scale=" +
                std::to_string(view.transform.scale[0]) + "," +
                std::to_string(view.transform.scale[1]);
        }
    }
}

} // namespace

CgltfAdapter::CgltfAdapter() {
    descriptor_.id = "gltf-2.0";
    descriptor_.name = "glTF 2.0 / GLB";
    descriptor_.extensions = {".gltf", ".glb"};
    descriptor_.features = {
        {"positions", FeatureSupport::Full, FeatureSupport::Unsupported, "Import supported; export is not implemented yet."},
        {"normals-tangents", FeatureSupport::Full, FeatureSupport::Unsupported, "Import supported; export is not implemented yet."},
        {"indices", FeatureSupport::Full, FeatureSupport::Unsupported, "Import supported; export is not implemented yet."},
        {"uv-sets", FeatureSupport::Full, FeatureSupport::Unsupported, "All TEXCOORD_n sets are imported."},
        {"pbr-materials", FeatureSupport::Partial, FeatureSupport::Unsupported, "Metallic-roughness factors and texture references are imported."},
        {"morph-targets", FeatureSupport::Full, FeatureSupport::Unsupported, "POSITION and NORMAL deltas are imported."},
        {"skins", FeatureSupport::Partial, FeatureSupport::Unsupported, "Joint hierarchy, inverse bind matrices and vertex influences are imported; scene-node transforms and differently skinned mesh instances remain limited."},
        {"animations", FeatureSupport::Unsupported, FeatureSupport::Unsupported, "Animation import is a subsequent milestone."}
    };
}

const FormatDescriptor& CgltfAdapter::descriptor() const {
    return descriptor_;
}

AdapterResult CgltfAdapter::importFile(const std::string& path, AvatarDocument& output) const {
    AdapterResult result;
    result.report.sourceFormat = descriptor_.id;
    result.report.targetFormat = "uaf";
    result.report.targetVersion = "0.1.0";

    const auto extension = std::filesystem::path(path).extension().string();
    if (extension != ".glb" && extension != ".GLB" &&
        extension != ".gltf" && extension != ".GLTF") {
        result.error = "Expected a .glb or .gltf file.";
        return result;
    }

    cgltf_options options{};
    cgltf_data* data = nullptr;
    const auto parseResult = cgltf_parse_file(&options, path.c_str(), &data);
    if (parseResult != cgltf_result_success || !data) {
        result.error = "Unable to parse glTF/GLB input (cgltf error " +
                       std::to_string(static_cast<int>(parseResult)) + ").";
        return result;
    }

    const auto cleanup = [&data]() { if (data) cgltf_free(data); };
    const auto bufferResult = cgltf_load_buffers(&options, data, path.c_str());
    if (bufferResult != cgltf_result_success) {
        result.error = "Unable to load one or more glTF buffers.";
        cleanup();
        return result;
    }
    if (cgltf_validate(data) != cgltf_result_success) {
        result.error = "The glTF document failed structural validation.";
        cleanup();
        return result;
    }

    AvatarDocument imported;
    imported.id = std::filesystem::path(path).stem().string();
    if (imported.id.empty()) imported.id = "imported-avatar";
    imported.name = imported.id;
    imported.provenance.sourceFormat = data->file_type == cgltf_file_type_glb ? "glb" : "gltf";
    imported.provenance.sourceApplication = data->asset.generator ? data->asset.generator : "";
    imported.provenance.sourceVersion = data->asset.version ? data->asset.version : "";
    result.report.sourceVersion = imported.provenance.sourceVersion;

    std::unordered_map<const cgltf_material*, std::string> materialIds;
    for (cgltf_size i = 0; i < data->materials_count; ++i) {
        const auto& source = data->materials[i];
        Material material;
        material.id = objectId("material", i);
        material.name = source.name ? source.name : material.id;
        materialIds[&source] = material.id;

        if (source.has_pbr_metallic_roughness) {
            const auto& pbr = source.pbr_metallic_roughness;
            material.scalarProperties["baseColor.r"] = pbr.base_color_factor[0];
            material.scalarProperties["baseColor.g"] = pbr.base_color_factor[1];
            material.scalarProperties["baseColor.b"] = pbr.base_color_factor[2];
            material.scalarProperties["baseColor.a"] = pbr.base_color_factor[3];
            material.scalarProperties["metallicFactor"] = pbr.metallic_factor;
            material.scalarProperties["roughnessFactor"] = pbr.roughness_factor;
            addTextureReference(data, pbr.base_color_texture, "baseColor", material);
            addTextureReference(data, pbr.metallic_roughness_texture, "metallicRoughness", material);
        }
        addTextureReference(data, source.normal_texture, "normal", material);
        addTextureReference(data, source.occlusion_texture, "occlusion", material);
        addTextureReference(data, source.emissive_texture, "emissive", material);
        material.scalarProperties["alphaCutoff"] = source.alpha_cutoff;
        material.scalarProperties["doubleSided"] = source.double_sided ? 1.0 : 0.0;
        material.scalarProperties["unlit"] = source.unlit ? 1.0 : 0.0;
        imported.materials.push_back(std::move(material));

        if (source.has_pbr_specular_glossiness || source.has_clearcoat ||
            source.has_transmission || source.has_volume || source.has_sheen ||
            source.has_iridescence || source.has_anisotropy) {
            addFinding(result.report, ConversionDisposition::Unsupported, "advanced-material-extension",
                       "materials[" + std::to_string(i) + "]", "",
                       "Advanced glTF material extensions are not yet represented by UAF core fields.");
        }
    }

    for (cgltf_size i = 0; i < data->textures_count; ++i) {
        const auto& source = data->textures[i];
        Texture texture;
        texture.id = objectId("texture", i);
        texture.name = source.name ? source.name : texture.id;
        const cgltf_image* image = source.image;
        if (!image && source.has_basisu) image = source.basisu_image;
        if (!image && source.has_webp) image = source.webp_image;
        if (image) {
            texture.source.uri = image->uri ? image->uri : "";
            texture.source.mediaType = image->mime_type ? image->mime_type : "";
            if (image->buffer_view) {
                texture.source.uri = "embedded-buffer-view://" +
                    std::to_string(cgltf_buffer_view_index(data, image->buffer_view));
                addFinding(result.report, ConversionDisposition::Unsupported, "embedded-image-bytes",
                           "images[" + std::to_string(cgltf_image_index(data, image)) + "]", "",
                           "Embedded image payload extraction is not implemented yet; the image reference is retained.");
            }
        }
        imported.textures.push_back(std::move(texture));
    }

    std::unordered_map<const cgltf_skin*, std::string> skeletonIds;
    std::unordered_map<const cgltf_skin*, std::unordered_map<const cgltf_node*, std::string>> jointIdsBySkin;
    std::unordered_map<const cgltf_mesh*, const cgltf_skin*> skinByMesh;
    std::set<const cgltf_mesh*> ambiguousSkinnedMeshes;
    for (cgltf_size s=0; s<data->skins_count; ++s) {
        const auto& sourceSkin=data->skins[s]; Skeleton skeleton;
        skeleton.id=objectId("skeleton",s); skeleton.name=sourceSkin.name?sourceSkin.name:skeleton.id;
        skeleton.coordinateSystem="glTF right-handed";
        skeleton.bindPoseDescription="Inverse bind matrices imported from glTF.";
        skeletonIds[&sourceSkin]=skeleton.id;
        for (cgltf_size j=0; j<sourceSkin.joints_count; ++j) {
            const auto* sourceJoint=sourceSkin.joints[j]; Joint joint;
            joint.id=objectId((skeleton.id+"-joint").c_str(),j);
            joint.name=sourceJoint&&sourceJoint->name?sourceJoint->name:joint.id;
            joint.localTransform=nodeLocalMatrix(sourceJoint);
            jointIdsBySkin[&sourceSkin][sourceJoint]=joint.id;
            if (sourceSkin.inverse_bind_matrices) {
                cgltf_float matrix[16]{};
                if (cgltf_accessor_read_float(sourceSkin.inverse_bind_matrices,j,matrix,16)) joint.inverseBindMatrix.assign(matrix,matrix+16);
                else addFinding(result.report,ConversionDisposition::Unsupported,"inverse-bind-matrix","skins["+std::to_string(s)+"].inverseBindMatrices["+std::to_string(j)+"]","","An inverse bind matrix could not be decoded.");
            }
            skeleton.joints.push_back(std::move(joint));
        }
        for (std::size_t j=0;j<skeleton.joints.size();++j) {
            const auto* sourceJoint=sourceSkin.joints[j];
            if (sourceJoint&&sourceJoint->parent) {
                const auto p=jointIdsBySkin[&sourceSkin].find(sourceJoint->parent);
                if (p!=jointIdsBySkin[&sourceSkin].end()) skeleton.joints[j].parentId=p->second;
            }
        }
        imported.skeletons.push_back(std::move(skeleton));
    }
    for (cgltf_size n=0;n<data->nodes_count;++n) {
        const auto& node=data->nodes[n]; if (!node.mesh||!node.skin) continue;
        const auto it=skinByMesh.find(node.mesh);
        if (it==skinByMesh.end()) skinByMesh[node.mesh]=node.skin;
        else if (it->second!=node.skin) ambiguousSkinnedMeshes.insert(node.mesh);
    }
    for (const auto* mesh:ambiguousSkinnedMeshes)
        addFinding(result.report,ConversionDisposition::Unsupported,"multiple-skin-instances","mesh","","A mesh used by different skins is ambiguous; influences are not assigned to an arbitrary skeleton.");

    for (cgltf_size m = 0; m < data->meshes_count; ++m) {
        const auto& sourceMesh = data->meshes[m];
        Mesh mesh;
        mesh.id = objectId("mesh", m);
        mesh.name = sourceMesh.name ? sourceMesh.name : mesh.id;

        for (cgltf_size p = 0; p < sourceMesh.primitives_count; ++p) {
            const auto& sourcePrimitive = sourceMesh.primitives[p];
            const auto primitivePath = "meshes[" + std::to_string(m) + "].primitives[" + std::to_string(p) + "]";
            MeshPrimitive primitive;
            primitive.id = objectId(mesh.id.c_str(), p);
            if (sourcePrimitive.material) {
                const auto found = materialIds.find(sourcePrimitive.material);
                if (found != materialIds.end()) primitive.materialId = found->second;
            }

            bool hasPosition = false;
            const cgltf_skin* assignedSkin = nullptr;
            const auto skinFound = skinByMesh.find(&sourceMesh);
            if (skinFound != skinByMesh.end() && ambiguousSkinnedMeshes.find(&sourceMesh) == ambiguousSkinnedMeshes.end()) {
                assignedSkin = skinFound->second;
                primitive.skeletonId = skeletonIds[assignedSkin];
            }
            std::map<cgltf_size, const cgltf_accessor*> jointAccessors;
            std::map<cgltf_size, const cgltf_accessor*> weightAccessors;
            for (cgltf_size a = 0; a < sourcePrimitive.attributes_count; ++a) {
                const auto& attribute = sourcePrimitive.attributes[a];
                if (attribute.type == cgltf_attribute_type_position) {
                    hasPosition = readVec3(attribute.data, primitive.positions);
                    if (!hasPosition) {
                        result.error = "Invalid POSITION accessor at " + primitivePath + ".";
                        cleanup();
                        return result;
                    }
                } else if (attribute.type == cgltf_attribute_type_normal) {
                    if (!readVec3(attribute.data, primitive.normals)) {
                        result.error = "Invalid NORMAL accessor at " + primitivePath + ".";
                        cleanup();
                        return result;
                    }
                } else if (attribute.type == cgltf_attribute_type_tangent) {
                    if (!readVec4(attribute.data, primitive.tangents)) {
                        result.error = "Invalid TANGENT accessor at " + primitivePath + ".";
                        cleanup();
                        return result;
                    }
                } else if (attribute.type == cgltf_attribute_type_texcoord) {
                    std::vector<Vec2> coordinates;
                    if (!readVec2(attribute.data, coordinates)) {
                        result.error = "Invalid TEXCOORD accessor at " + primitivePath + ".";
                        cleanup();
                        return result;
                    }
                    primitive.uvSets["TEXCOORD_" + std::to_string(attribute.index)] = std::move(coordinates);
                } else if (attribute.type == cgltf_attribute_type_color) {
                    addFinding(result.report, ConversionDisposition::Unsupported, "vertex-colors",
                               primitivePath + ".attributes.COLOR_" + std::to_string(attribute.index), "",
                               "Vertex color attributes are not represented in the current UAF core model.");
                } else if (attribute.type == cgltf_attribute_type_joints) {
                    jointAccessors[attribute.index] = attribute.data;
                } else if (attribute.type == cgltf_attribute_type_weights) {
                    weightAccessors[attribute.index] = attribute.data;
                } else if (attribute.type == cgltf_attribute_type_custom) {
                    addFinding(result.report, ConversionDisposition::Unsupported, "custom-vertex-attribute",
                               primitivePath + ".attributes." + (attribute.name ? attribute.name : "custom"), "",
                               "Custom vertex attributes are not represented in UAF core fields.");
                }
            }
            if (!hasPosition) {
                result.error = "Primitive is missing a valid POSITION accessor at " + primitivePath + ".";
                cleanup();
                return result;
            }

            if (!jointAccessors.empty() || !weightAccessors.empty()) {
                if (!assignedSkin) {
                    addFinding(result.report, ConversionDisposition::Unsupported, "skinning-attributes", primitivePath + ".attributes", "", "Vertex skin attributes have no unambiguous node/skin association; influences were not assigned.");
                } else if (jointAccessors.size() != weightAccessors.size()) {
                    addFinding(result.report, ConversionDisposition::Unsupported, "incomplete-skin-attributes", primitivePath + ".attributes", "", "JOINTS_n and WEIGHTS_n sets do not match; influences were not imported.");
                } else {
                    bool valid = true;
                    for (const auto& item : jointAccessors) {
                        auto wi = weightAccessors.find(item.first);
                        if (!item.second || wi == weightAccessors.end() || !wi->second ||
                            cgltf_num_components(item.second->type) != 4 ||
                            cgltf_num_components(wi->second->type) != 4 ||
                            item.second->count != primitive.positions.size() ||
                            wi->second->count != primitive.positions.size()) valid = false;
                    }
                    if (!valid) { result.error = "Invalid or mismatched JOINTS_n/WEIGHTS_n accessors at " + primitivePath + "."; cleanup(); return result; }
                    const auto& jointMap = jointIdsBySkin[assignedSkin];
                    primitive.skinWeights.resize(primitive.positions.size());
                    bool normalized = false;
                    for (std::size_t v = 0; v < primitive.positions.size(); ++v) {
                        auto& influences = primitive.skinWeights[v];
                        double sum = 0.0;
                        for (const auto& item : jointAccessors) {
                            const auto set = item.first;
                            const auto* ja = item.second;
                            const auto* wa = weightAccessors[set];
                            cgltf_float weights[4]{};
                            if (!cgltf_accessor_read_float(wa, v, weights, 4)) { result.error = "Unable to decode WEIGHTS accessor at " + primitivePath + "."; cleanup(); return result; }
                            cgltf_uint jointIndices[4]{};
                            if (!cgltf_accessor_read_uint(ja, v, jointIndices, 4)) { result.error = "Unable to decode JOINTS accessor at " + primitivePath + "."; cleanup(); return result; }
                            for (cgltf_size k = 0; k < 4; ++k) {
                                const auto ji = jointIndices[k];
                                if (weights[k] <= 0.0f) continue;
                                if (ji >= assignedSkin->joints_count) { result.error = "JOINTS accessor references a joint outside the assigned skin at " + primitivePath + "."; cleanup(); return result; }
                                const auto* node = assignedSkin->joints[ji];
                                const auto id = jointMap.find(node);
                                if (id == jointMap.end()) { result.error = "Skin joint mapping failed at " + primitivePath + "."; cleanup(); return result; }
                                influences.push_back({id->second, static_cast<double>(weights[k])});
                                sum += weights[k];
                            }
                        }
                        if (sum > 0.0 && std::abs(sum - 1.0) > 1e-5) {
                            for (auto& influence : influences) influence.weight /= sum;
                            normalized = true;
                        }
                    }
                    if (normalized) addFinding(result.report, ConversionDisposition::Converted, "skin-weight-normalization",
                        primitivePath + ".attributes.WEIGHTS_n", primitivePath + ".skinWeights",
                        "Per-vertex weights were normalized to a total of 1.0.");
                }
            }

            if (sourcePrimitive.indices) {
                primitive.indices.reserve(sourcePrimitive.indices->count);
                for (cgltf_size i = 0; i < sourcePrimitive.indices->count; ++i)
                    primitive.indices.push_back(static_cast<unsigned int>(cgltf_accessor_read_index(sourcePrimitive.indices, i)));
            } else {
                primitive.indices.resize(primitive.positions.size());
                for (std::size_t i = 0; i < primitive.indices.size(); ++i)
                    primitive.indices[i] = static_cast<unsigned int>(i);
            }

            if (sourcePrimitive.type != cgltf_primitive_type_triangles) {
                addFinding(result.report, ConversionDisposition::Unsupported, "primitive-topology",
                           primitivePath, "", "Only triangle-list topology is represented by the current UAF mesh model.");
            }

            for (cgltf_size t = 0; t < sourcePrimitive.targets_count; ++t) {
                MorphTarget morph;
                morph.id = objectId((primitive.id + "-morph").c_str(), t);
                morph.name = sourceMesh.target_names && t < sourceMesh.target_names_count && sourceMesh.target_names[t]
                    ? sourceMesh.target_names[t] : morph.id;
                morph.meshPrimitiveId = primitive.id;
                for (cgltf_size a = 0; a < sourcePrimitive.targets[t].attributes_count; ++a) {
                    const auto& attribute = sourcePrimitive.targets[t].attributes[a];
                    if (attribute.type == cgltf_attribute_type_position) {
                        if (!readVec3(attribute.data, morph.positionDeltas)) {
                            result.error = "Invalid morph POSITION accessor at " + primitivePath + ".";
                            cleanup();
                            return result;
                        }
                    } else if (attribute.type == cgltf_attribute_type_normal) {
                        if (!readVec3(attribute.data, morph.normalDeltas)) {
                            result.error = "Invalid morph NORMAL accessor at " + primitivePath + ".";
                            cleanup();
                            return result;
                        }
                    } else {
                        addFinding(result.report, ConversionDisposition::Unsupported, "morph-attribute",
                                   primitivePath + ".targets[" + std::to_string(t) + "]", "",
                                   "Morph tangent and custom attributes are not represented in UAF core fields.");
                    }
                }
                imported.morphTargets.push_back(std::move(morph));
            }

            mesh.primitives.push_back(std::move(primitive));
        }
        imported.meshes.push_back(std::move(mesh));
    }


    // Preserve the general scene graph separately from the skeleton joint hierarchy.
    std::unordered_map<const cgltf_node*, std::string> sceneNodeIds;
    for (cgltf_size n = 0; n < data->nodes_count; ++n)
        sceneNodeIds[&data->nodes[n]] = objectId("node", n);
    for (cgltf_size n = 0; n < data->nodes_count; ++n) {
        const auto& sourceNode = data->nodes[n];
        SceneNode node;
        node.id = sceneNodeIds[&sourceNode];
        node.name = sourceNode.name ? sourceNode.name : node.id;
        node.localTransform = nodeLocalMatrix(&sourceNode);
        if (sourceNode.parent) node.parentId = sceneNodeIds[sourceNode.parent];
        if (sourceNode.mesh) {
            const auto meshIndex = static_cast<std::size_t>(sourceNode.mesh - data->meshes);
            if (meshIndex < data->meshes_count) node.meshId = objectId("mesh", meshIndex);
        }
        if (sourceNode.skin) {
            const auto skeleton = skeletonIds.find(sourceNode.skin);
            if (skeleton != skeletonIds.end()) node.skeletonId = skeleton->second;
        }
        imported.nodes.push_back(std::move(node));
    }
    for (cgltf_size s = 0; s < data->scenes_count; ++s) {
        const auto& sourceScene = data->scenes[s];
        Scene scene;
        scene.id = objectId("scene", s);
        scene.name = sourceScene.name ? sourceScene.name : scene.id;
        for (cgltf_size n = 0; n < sourceScene.nodes_count; ++n) {
            const auto found = sceneNodeIds.find(sourceScene.nodes[n]);
            if (found != sceneNodeIds.end()) scene.rootNodeIds.push_back(found->second);
        }
        imported.scenes.push_back(std::move(scene));
        if (data->scene == &sourceScene) imported.activeSceneId = objectId("scene", s);
    }

    if (data->animations_count > 0)
        addFinding(result.report, ConversionDisposition::Unsupported, "animations", "animations", "",
                   "Animation clips are not represented in the current UAF core model.");

    if (data->cameras_count > 0)
        addFinding(result.report, ConversionDisposition::Unsupported, "cameras", "cameras", "",
                   "Camera data is not represented in the current UAF core model.");
    for (cgltf_size i = 0; i < data->extensions_used_count; ++i) {
        addFinding(result.report, ConversionDisposition::Unsupported, "gltf-extension",
                   data->extensions_used[i], "", "This glTF extension is not interpreted by this importer.");
    }

    const auto issues = validateAvatarDocument(imported);
    if (!issues.empty()) {
        result.error = "Imported data failed UAF validation: " + issues.front().code +
                       " at " + issues.front().path + " (" + issues.front().message + ")";
        cleanup();
        return result;
    }

    output = std::move(imported);
    result.success = true;
    cleanup();
    return result;
}

AdapterResult CgltfAdapter::exportFile(const AvatarDocument&, const std::string&) const {
    AdapterResult result;
    result.report.sourceFormat = "uaf";
    result.report.targetFormat = descriptor_.id;
    result.error = "glTF/GLB export is not implemented yet; this adapter currently supports import only.";
    return result;
}

} // namespace uac
