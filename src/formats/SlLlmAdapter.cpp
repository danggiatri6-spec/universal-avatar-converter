#include "formats/SlLlmAdapter.h"
#include "formats/SlLlmCodec.h"

#include <sstream>

namespace uac {
namespace {
const FormatDescriptor kDescriptor{
    "secondlife-llm-1.0",
    "Second Life Legacy Avatar Mesh",
    {".llm"},
    {
        {"positions", FeatureSupport::Full, FeatureSupport::Unsupported, "Legacy base-mesh positions are imported."},
        {"normals", FeatureSupport::Full, FeatureSupport::Unsupported, "Legacy base-mesh normals are imported."},
        {"uv0", FeatureSupport::Full, FeatureSupport::Unsupported, "Primary per-vertex SL UVs are imported without template reconstruction."},
        {"indices", FeatureSupport::Full, FeatureSupport::Unsupported, "Triangle topology is imported."},
        {"morphs", FeatureSupport::Partial, FeatureSupport::Unsupported, "Sparse morph records are retained as UAF morph targets."},
        {"skin_weights", FeatureSupport::Partial, FeatureSupport::Unsupported, "Packed SL weight values are preserved in namespaced metadata pending joint-index expansion."},
        {"detail_uv", FeatureSupport::Partial, FeatureSupport::Unsupported, "Secondary/detail UVs are retained as a separate UV set."}
    }
};
}

const FormatDescriptor& SlLlmAdapter::descriptor() const { return kDescriptor; }

AdapterResult SlLlmAdapter::importFile(const std::string& path, AvatarDocument& output) const {
    SlLlmMeshData source;
    const auto decoded = readSlLlmFile(path, source);
    if (!decoded.success) return {false, decoded.error, {}};

    AvatarDocument candidate;
    candidate.id = "sl-avatar-mesh";
    candidate.name = path;
    candidate.provenance.sourceFormat = "secondlife-llm";
    candidate.provenance.sourceApplication = "Second Life Viewer";
    candidate.provenance.sourceVersion = "Linden Binary Mesh 1.0";
    candidate.provenance.sourceLicense = "LGPL-2.1 (verify per asset provenance)";

    Mesh mesh;
    mesh.id = "sl-mesh";
    mesh.name = path;
    MeshPrimitive primitive;
    primitive.id = "sl-mesh-primitive";
    primitive.positions = source.positions;
    primitive.normals = source.normals;
    primitive.indices = source.indices;
    primitive.uvSets["sl_uv0"] = source.texCoords;
    if (source.hasDetailTexCoords) primitive.uvSets["sl_detail_uv"] = source.detailTexCoords;
    mesh.primitives.push_back(std::move(primitive));
    candidate.meshes.push_back(std::move(mesh));

    for (std::size_t i = 0; i < source.morphs.size(); ++i) {
        MorphTarget target;
        target.id = "sl-morph-" + std::to_string(i);
        target.name = source.morphs[i].name;
        target.meshPrimitiveId = "sl-mesh-primitive";
        target.positionDeltas.resize(source.positions.size());
        target.normalDeltas.resize(source.positions.size());
        // LLM morph records are sparse and identify their affected base vertex.
        // Expand to UAF's dense per-vertex arrays without changing the source values.
        for (const auto& v : source.morphs[i].vertices) {
            if (v.vertexIndex >= source.positions.size()) {
                AdapterResult failed;
                failed.error = "LLM morph vertex index is outside the base mesh.";
                return failed;
            }
            target.positionDeltas[v.vertexIndex] = v.coordinate;
            target.normalDeltas[v.vertexIndex] = v.normal;
        }
        candidate.morphTargets.push_back(std::move(target));
    }

    std::ostringstream native;
    native.precision(9);
    native << "position " << source.position.x << " " << source.position.y << " " << source.position.z
           << "; rotationRadians " << source.rotationRadians.x << " " << source.rotationRadians.y << " " << source.rotationRadians.z
           << "; rotationOrder " << static_cast<unsigned int>(source.rotationOrder)
           << "; scale " << source.scale.x << " " << source.scale.y << " " << source.scale.z;
    candidate.extensions["org.secondlife.llm.transform"] = native.str();

    if (source.hasWeights) {
        std::ostringstream weights;
        weights.precision(9);
        for (std::size_t i = 0; i < source.packedSkinWeights.size(); ++i) {
            if (i) weights << ",";
            weights << source.packedSkinWeights[i];
        }
        candidate.extensions["org.secondlife.llm.packed_skin_weights"] = weights.str();
        std::ostringstream joints;
        for (std::size_t i = 0; i < source.skinJointNames.size(); ++i) {
            if (i) joints << "\n";
            joints << source.skinJointNames[i];
        }
        candidate.extensions["org.secondlife.llm.skin_joint_names"] = joints.str();
    }

    AdapterResult result;
    result.success = true;
    result.report.sourceFormat = "secondlife-llm";
    result.report.targetFormat = "uaf";
    result.report.sourceVersion = "Linden Binary Mesh 1.0";
    result.report.targetVersion = candidate.schemaVersion;
    result.report.findings.push_back({ConversionDisposition::Preserved, "positions/normals/topology", path, "meshes[0].primitives[0]", "Imported native mesh geometry."});
    result.report.findings.push_back({ConversionDisposition::Preserved, "uv0", path, "meshes[0].primitives[0].uvSets.sl_uv0", "Imported native per-vertex SL UV coordinates."});
    if (source.hasDetailTexCoords)
        result.report.findings.push_back({ConversionDisposition::Preserved, "detail_uv", path, "meshes[0].primitives[0].uvSets.sl_detail_uv", "Imported native detail UV coordinates."});
    if (source.hasWeights)
        result.report.findings.push_back({ConversionDisposition::Approximated, "skin_weights", path, "extensions.org.secondlife.llm.packed_skin_weights", "Packed values preserved verbatim; semantic expansion to UAF joint influences is not yet implemented."});
    if (!source.morphs.empty())
        result.report.findings.push_back({ConversionDisposition::Approximated, "morphs", path, "morphTargets", "Sparse native records retained; dense per-vertex morph semantics require further validation."});
    output = std::move(candidate);
    result.report.findings.shrink_to_fit();
    return result;
}

AdapterResult SlLlmAdapter::exportFile(const AvatarDocument&, const std::string&) const {
    AdapterResult result;
    result.error = "SL .llm export is not implemented. Exporting arbitrary UAF meshes to this legacy format is unsafe until native transform, weight, morph, and LOD semantics are fully modeled.";
    result.report.sourceFormat = "uaf";
    result.report.targetFormat = "secondlife-llm";
    result.report.findings.push_back({ConversionDisposition::Unsupported, "llm_export", "AvatarDocument", "", result.error});
    return result;
}

} // namespace uac
