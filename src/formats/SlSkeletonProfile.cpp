#include "formats/SlSkeletonProfile.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <utility>
#include <vector>

namespace uac {
namespace {
constexpr std::size_t kMaxXmlBytes = 8u * 1024u * 1024u;

bool readText(const std::string& path, std::string& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    file.seekg(0, std::ios::end);
    const auto size = file.tellg();
    if (size < 0 || static_cast<std::uint64_t>(size) > kMaxXmlBytes) return false;
    file.seekg(0, std::ios::beg);
    out.resize(static_cast<std::size_t>(size));
    return out.empty() || static_cast<bool>(file.read(&out[0], static_cast<std::streamsize>(out.size())));
}

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

bool parseAttributes(const std::string& tag, std::map<std::string, std::string>& attrs) {
    std::size_t p = tag.find_first_of(" \t\r\n");
    if (p == std::string::npos) return true;
    while (p < tag.size()) {
        while (p < tag.size() && std::isspace(static_cast<unsigned char>(tag[p]))) ++p;
        if (p >= tag.size() || tag[p] == '/' || tag[p] == '>') break;
        const std::size_t keyStart = p;
        while (p < tag.size() && (std::isalnum(static_cast<unsigned char>(tag[p])) || tag[p] == '_' || tag[p] == '-')) ++p;
        if (p == keyStart) return false;
        const std::string key = tag.substr(keyStart, p - keyStart);
        while (p < tag.size() && std::isspace(static_cast<unsigned char>(tag[p]))) ++p;
        if (p >= tag.size() || tag[p++] != '=') return false;
        while (p < tag.size() && std::isspace(static_cast<unsigned char>(tag[p]))) ++p;
        if (p >= tag.size() || (tag[p] != '"' && tag[p] != '\'')) return false;
        const char quote = tag[p++];
        const auto end = tag.find(quote, p);
        if (end == std::string::npos) return false;
        attrs[key] = tag.substr(p, end - p);
        p = end + 1;
    }
    return true;
}

bool parseVec3(const std::string& text, Vec3& out) {
    std::istringstream in(text);
    return static_cast<bool>(in >> out.x >> out.y >> out.z) && std::isfinite(out.x) &&
           std::isfinite(out.y) && std::isfinite(out.z);
}

std::vector<double> makeTransform(const Vec3& t, const Vec3& r, const Vec3& s) {
    // Linden skeleton rot values are Euler radians. Compose XYZ rotation and
    // store a column-major affine matrix, matching the UAF Joint contract.
    const double cx=std::cos(r.x*0.5), sx=std::sin(r.x*0.5);
    const double cy=std::cos(r.y*0.5), sy=std::sin(r.y*0.5);
    const double cz=std::cos(r.z*0.5), sz=std::sin(r.z*0.5);
    const double qw=cx*cy*cz + sx*sy*sz;
    const double qx=sx*cy*cz - cx*sy*sz;
    const double qy=cx*sy*cz + sx*cy*sz;
    const double qz=cx*cy*sz - sx*sy*cz;
    const double xx=qx*qx, yy=qy*qy, zz=qz*qz;
    const double xy=qx*qy, xz=qx*qz, yz=qy*qz;
    const double wx=qw*qx, wy=qw*qy, wz=qw*qz;
    return {
        (1-2*(yy+zz))*s.x, 2*(xy+wz)*s.x, 2*(xz-wy)*s.x, 0,
        2*(xy-wz)*s.y, (1-2*(xx+zz))*s.y, 2*(yz+wx)*s.y, 0,
        2*(xz+wy)*s.z, 2*(yz-wx)*s.z, (1-2*(xx+yy))*s.z, 0,
        t.x, t.y, t.z, 1
    };
}

std::string required(const std::map<std::string, std::string>& a, const char* key) {
    const auto it=a.find(key); return it==a.end()?std::string():it->second;
}
}

SlSkeletonLoadResult loadSlSkeletonXml(const std::string& xmlPath, Skeleton& output) {
    SlSkeletonLoadResult result;
    std::string xml;
    if (!readText(xmlPath, xml)) { result.error = "Unable to read SL skeleton XML or file exceeds 8 MiB."; return result; }
    if (xml.find("<linden_skeleton") == std::string::npos) {
        result.error = "Missing linden_skeleton root element."; return result;
    }

    Skeleton candidate;
    candidate.id = "secondlife-classic-skeleton";
    candidate.name = "Second Life Classic Avatar Skeleton";
    candidate.coordinateSystem = "Second Life viewer avatar coordinates";
    candidate.bindPoseDescription = "Linden avatar_skeleton.xml local joint transforms; inverse bind matrices are not provided by this XML.";

    std::vector<std::size_t> boneStack;
    std::size_t cursor=0;
    while ((cursor=xml.find('<', cursor)) != std::string::npos) {
        if (xml.compare(cursor, 4, "<!--") == 0) {
            const auto end=xml.find("-->", cursor+4);
            if (end==std::string::npos) { result.error="Unterminated XML comment."; return result; }
            cursor=end+3; continue;
        }
        const auto end=xml.find('>', cursor+1);
        if (end==std::string::npos) { result.error="Unterminated XML tag."; return result; }
        std::string tag=trim(xml.substr(cursor+1,end-cursor-1));
        cursor=end+1;
        if (tag.empty() || tag[0]=='?' || tag[0]=='!') continue;
        if (tag[0]=='/') {
            const auto name=trim(tag.substr(1));
            if (name=="bone") {
                if (boneStack.empty()) { result.error="Unexpected closing bone element."; return result; }
                boneStack.pop_back();
            }
            continue;
        }
        const bool selfClosing = !tag.empty() && tag.back()=='/';
        if (selfClosing) tag=trim(tag.substr(0,tag.size()-1));
        const auto space=tag.find_first_of(" \t\r\n");
        const std::string element=tag.substr(0,space);
        std::map<std::string,std::string> attrs;
        if (!parseAttributes(tag,attrs)) { result.error="Malformed XML attributes in "+element+" element."; return result; }

        if (element=="bone") {
            const std::string name=required(attrs,"name");
            if (name.empty()) { result.error="Bone element is missing its name."; return result; }
            Vec3 pos{}, rot{}, scale{1,1,1};
            if (!parseVec3(required(attrs,"pos"),pos) ||
                !parseVec3(required(attrs,"rot"),rot) ||
                !parseVec3(required(attrs,"scale"),scale)) {
                result.error="Bone "+name+" has invalid pos/rot/scale values."; return result;
            }
            Joint joint;
            joint.id="sl:"+name;
            joint.name=name;
            if (!boneStack.empty()) joint.parentId=candidate.joints[boneStack.back()].id;
            joint.localTransform=makeTransform(pos,rot,scale);
            candidate.joints.push_back(std::move(joint));
            const std::size_t index=candidate.joints.size()-1;
            const std::string aliases=required(attrs,"aliases");
            if (!aliases.empty()) candidate.extensions["org.secondlife.joint."+name+".aliases"]=aliases;
            const std::string support=required(attrs,"support");
            if (!support.empty()) candidate.extensions["org.secondlife.joint."+name+".support"]=support;
            const std::string pivot=required(attrs,"pivot");
            if (!pivot.empty()) candidate.extensions["org.secondlife.joint."+name+".pivot"]=pivot;
            ++result.stats.boneCount;
            if (!selfClosing) boneStack.push_back(index);
        } else if (element=="collision_volume") {
            const std::string name=required(attrs,"name");
            std::ostringstream record;
            for (const auto& item : attrs) record << item.first << "=" << item.second << ";";
            candidate.extensions["org.secondlife.collision_volume."+std::to_string(result.stats.collisionVolumeCount)+"."+name]=record.str();
            ++result.stats.collisionVolumeCount;
        } else if (element=="linden_skeleton") {
            const auto b=attrs.find("num_bones"), c=attrs.find("num_collision_volumes");
            try {
                if (b!=attrs.end()) result.stats.declaredBoneCount=static_cast<std::size_t>(std::stoul(b->second));
                if (c!=attrs.end()) result.stats.declaredCollisionVolumeCount=static_cast<std::size_t>(std::stoul(c->second));
            } catch (...) { result.error="Invalid declared skeleton element counts."; return result; }
        }
    }
    if (!boneStack.empty()) { result.error="Unclosed bone element in SL skeleton XML."; return result; }
    if (candidate.joints.empty()) { result.error="SL skeleton XML contains no bones."; return result; }
    if (result.stats.declaredBoneCount && result.stats.declaredBoneCount!=result.stats.boneCount) {
        result.error="Declared bone count does not match parsed bone elements."; return result;
    }
    if (result.stats.declaredCollisionVolumeCount &&
        result.stats.declaredCollisionVolumeCount!=result.stats.collisionVolumeCount) {
        result.error="Declared collision-volume count does not match parsed elements."; return result;
    }
    output=std::move(candidate);
    result.success=true;
    return result;
}

SlSkeletonLoadResult loadBuiltInSlAvatarProfile(const std::string& resourceDirectory, AvatarDocument& output) {
    SlSkeletonLoadResult result;
    const std::filesystem::path root(resourceDirectory);
    std::string manifest;
    if (!readText((root/"profile.json").string(),manifest)) {
        result.error="Unable to read SL profile.json or file exceeds 8 MiB."; return result;
    }
    if (manifest.find("secondlife.classic-avatar")==std::string::npos) {
        result.error="Unsupported or unrecognized built-in SL avatar profile manifest."; return result;
    }
    Skeleton skeleton;
    result=loadSlSkeletonXml((root/"avatar_skeleton.xml").string(),skeleton);
    if (!result.success) return result;
    AvatarDocument candidate;
    candidate.id="secondlife-classic-avatar-profile";
    candidate.name="Second Life Classic Avatar Profile";
    candidate.coordinateSystem="Second Life viewer avatar coordinates";
    candidate.unit="meter";
    candidate.provenance.sourceFormat="secondlife-avatar-profile";
    candidate.provenance.sourceApplication="Second Life Viewer";
    candidate.provenance.sourceVersion="599844c9423397ad3b282ba7c8018f1ba73f5d4f";
    candidate.provenance.sourceLicense="LGPL-2.1 (profile definition; verify each mesh asset separately)";
    candidate.extensions["org.secondlife.profile.skeleton.bone_count"]=std::to_string(result.stats.boneCount);
    candidate.extensions["org.secondlife.profile.skeleton.collision_volume_count"]=std::to_string(result.stats.collisionVolumeCount);
    candidate.skeletons.push_back(std::move(skeleton));
    candidate.extensions["org.secondlife.profile.manifest.json"]=manifest;
    candidate.extensions["org.secondlife.profile.id"]="secondlife.classic-avatar";
    candidate.extensions["org.secondlife.profile.version"]="1.0.0";
    output=std::move(candidate);
    return result;
}

} // namespace uac
