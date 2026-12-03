#include "formats/SlLlmCodec.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <cstring>
#include <fstream>
#include <limits>

namespace uac {
namespace {
constexpr std::size_t kMaxFileBytes = 64u * 1024u * 1024u;
constexpr std::uint32_t kMaxMorphVertices = 1000000u;
constexpr std::uint32_t kMaxRemaps = 1000000u;
constexpr char kHeader[] = "Linden Binary Mesh 1.0";

class Reader {
public:
    explicit Reader(const std::vector<std::uint8_t>& b) : bytes(b) {}
    bool take(void* out, std::size_t n) {
        if (n > bytes.size() - offset) return false;
        if (n) std::memcpy(out, bytes.data() + offset, n);
        offset += n; return true;
    }
    bool u8(std::uint8_t& v) { return take(&v, 1); }
    bool u16(std::uint16_t& v) { std::uint8_t b[2]; if(!take(b,2)) return false; v=std::uint16_t(b[0]) | (std::uint16_t(b[1])<<8); return true; }
    bool u32(std::uint32_t& v) { std::uint8_t b[4]; if(!take(b,4)) return false; v=std::uint32_t(b[0]) | (std::uint32_t(b[1])<<8) | (std::uint32_t(b[2])<<16) | (std::uint32_t(b[3])<<24); return true; }
    bool i32(std::int32_t& v) { std::uint32_t u; if(!u32(u)) return false; std::memcpy(&v,&u,4); return true; }
    bool f32(float& v) { std::uint32_t u; if(!u32(u)) return false; std::memcpy(&v,&u,4); return std::isfinite(v); }
    bool vec2(Vec2& v) { float x,y; if(!f32(x)||!f32(y)) return false; v={x,y}; return true; }
    bool vec3(Vec3& v) { float x,y,z; if(!f32(x)||!f32(y)||!f32(z)) return false; v={x,y,z}; return true; }
    bool fixedString(std::size_t n, std::string& s) {
        std::vector<char> b(n); if(!take(b.data(),n)) return false;
        auto end=std::find(b.begin(),b.end(),'\0'); s.assign(b.begin(),end); return true;
    }
    std::size_t remaining() const { return bytes.size()-offset; }
private:
    const std::vector<std::uint8_t>& bytes; std::size_t offset{0};
};
}

SlLlmReadResult decodeSlLlm(const std::vector<std::uint8_t>& bytes, SlLlmMeshData& output) {
    auto fail=[](const std::string& e){ return SlLlmReadResult{false,e}; };
    if(bytes.size()<24+2+3*4*3+1+2) return fail("LLM file is shorter than the minimum header.");
    if(bytes.size()>kMaxFileBytes) return fail("LLM file exceeds the 64 MiB safety limit.");
    if(std::memcmp(bytes.data(),kHeader,sizeof(kHeader)-1)!=0) return fail("Invalid Linden Binary Mesh header.");
    Reader r(bytes);
    std::uint8_t header[24]; if(!r.take(header,sizeof(header))) return fail("Truncated LLM header.");
    SlLlmMeshData mesh;
    std::uint8_t weights=0, detail=0;
    if(!r.u8(weights)||!r.u8(detail)||weights>1||detail>1) return fail("Invalid or truncated LLM feature flags.");
    mesh.hasWeights=weights!=0; mesh.hasDetailTexCoords=detail!=0;
    if(!r.vec3(mesh.position)||!r.vec3(mesh.rotationRadians)||!r.u8(mesh.rotationOrder)||!r.vec3(mesh.scale))
        return fail("Truncated or non-finite LLM transform.");
    std::uint16_t vertexCount=0;
    if(!r.u16(vertexCount)) return fail("Missing LLM vertex count.");
    if(vertexCount==0) return fail("Base LLM mesh has no vertices.");
    mesh.positions.resize(vertexCount); mesh.normals.resize(vertexCount); mesh.binormals.resize(vertexCount);
    mesh.texCoords.resize(vertexCount);
    for(auto& v:mesh.positions) if(!r.vec3(v)) return fail("Truncated/non-finite LLM positions.");
    for(auto& v:mesh.normals) if(!r.vec3(v)) return fail("Truncated/non-finite LLM normals.");
    for(auto& v:mesh.binormals) if(!r.vec3(v)) return fail("Truncated/non-finite LLM binormals.");
    for(auto& v:mesh.texCoords) if(!r.vec2(v)) return fail("Truncated/non-finite LLM UV coordinates.");
    if(mesh.hasDetailTexCoords) {
        mesh.detailTexCoords.resize(vertexCount);
        for(auto& v:mesh.detailTexCoords) if(!r.vec2(v)) return fail("Truncated/non-finite LLM detail UV coordinates.");
    }
    if(mesh.hasWeights) {
        mesh.packedSkinWeights.resize(vertexCount);
        for(auto& v:mesh.packedSkinWeights) if(!r.f32(v)) return fail("Truncated/non-finite LLM skin weights.");
    }
    std::uint16_t faceCount=0;
    if(!r.u16(faceCount)) return fail("Missing LLM face count.");
    mesh.indices.reserve(static_cast<std::size_t>(faceCount)*3);
    for(std::uint32_t f=0;f<faceCount;++f) {
        for(int c=0;c<3;++c) {
            std::uint16_t idx=0;
            if(!r.u16(idx)) return fail("Truncated LLM triangle index array.");
            const auto signedIndex=static_cast<std::int16_t>(idx);
            if(signedIndex<0 || static_cast<std::uint16_t>(signedIndex)>=vertexCount)
                return fail("LLM triangle references a vertex outside the base mesh.");
            mesh.indices.push_back(static_cast<std::uint32_t>(signedIndex));
        }
    }
    if(mesh.hasWeights) {
        std::uint16_t jointCount=0;
        if(!r.u16(jointCount)) return fail("Missing LLM skin joint count.");
        mesh.skinJointNames.reserve(jointCount);
        for(std::uint16_t i=0;i<jointCount;++i) {
            std::string name; if(!r.fixedString(64,name)) return fail("Truncated LLM skin joint name.");
            mesh.skinJointNames.push_back(std::move(name));
        }
    }
    bool foundEnd=false;
    while(r.remaining()>=64) {
        std::string name; if(!r.fixedString(64,name)) return fail("Truncated LLM morph name.");
        if(name=="End Morphs") { foundEnd=true; break; }
        if(name.empty()) return fail("Empty LLM morph name before End Morphs marker.");
        std::int32_t count=0;
        if(!r.i32(count)||count<0||static_cast<std::uint32_t>(count)>kMaxMorphVertices)
            return fail("Invalid LLM morph vertex count.");
        SlLlmMorph morph; morph.name=std::move(name); morph.vertices.reserve(static_cast<std::size_t>(count));
        for(std::int32_t i=0;i<count;++i) {
            SlLlmMorphVertex mv;
            if(!r.u32(mv.vertexIndex)||mv.vertexIndex>=vertexCount||
               !r.vec3(mv.coordinate)||!r.vec3(mv.normal)||!r.vec3(mv.binormal)||!r.vec2(mv.uv))
                return fail("Invalid or truncated LLM morph vertex record.");
            morph.vertices.push_back(mv);
        }
        mesh.morphs.push_back(std::move(morph));
    }
    if(!foundEnd) return fail("Missing End Morphs marker in base LLM mesh.");
    if(r.remaining()==0) { output=std::move(mesh); return {true,{}}; }
    if(r.remaining()<4) return fail("Truncated LLM vertex remap count.");
    std::int32_t remapCount=0;
    if(!r.i32(remapCount)||remapCount<0||static_cast<std::uint32_t>(remapCount)>kMaxRemaps)
        return fail("Invalid LLM vertex remap count.");
    mesh.vertexRemaps.reserve(static_cast<std::size_t>(remapCount));
    for(std::int32_t i=0;i<remapCount;++i) {
        std::int32_t src=0,dst=0;
        if(!r.i32(src)||!r.i32(dst)||src<0||dst<0||static_cast<std::uint32_t>(src)>=vertexCount||static_cast<std::uint32_t>(dst)>=vertexCount)
            return fail("Invalid or truncated LLM vertex remap.");
        mesh.vertexRemaps.emplace_back(src,dst);
    }
    if(r.remaining()!=0) return fail("Unexpected trailing bytes after LLM vertex remaps.");
    output=std::move(mesh);
    return {true,{}};
}

SlLlmReadResult readSlLlmFile(const std::string& path, SlLlmMeshData& output) {
    std::ifstream file(path,std::ios::binary);
    if(!file) return {false,"Unable to open LLM file: "+path};
    file.seekg(0,std::ios::end); const auto end=file.tellg();
    if(end<0||static_cast<std::uint64_t>(end)>kMaxFileBytes) return {false,"LLM file exceeds the 64 MiB safety limit or has invalid size."};
    file.seekg(0,std::ios::beg);
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(end));
    if(!bytes.empty()&&!file.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size())))
        return {false,"Unable to read complete LLM file."};
    return decodeSlLlm(bytes,output);
}
} // namespace uac
