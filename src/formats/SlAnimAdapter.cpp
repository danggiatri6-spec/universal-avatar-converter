#include "SlAnimAdapter.h"
#include <fstream>
#include <iterator>
namespace uac {
const FormatDescriptor& SlAnimAdapter::descriptor() const {
    static const FormatDescriptor d{
        "secondlife-anim-1.0", "Second Life animation 1.0", {".anim"},
        {{"metadata",FeatureSupport::Full,FeatureSupport::Full,"Loop/ease/hand pose/emote and priorities."},
         {"joint-keyframes",FeatureSupport::Full,FeatureSupport::Full,"Quantized per-joint rotation and position keys."},
         {"constraints",FeatureSupport::Full,FeatureSupport::Full,"Native constraint records retained."},
         {"skeleton-mapping",FeatureSupport::Unsupported,FeatureSupport::Unsupported,"Joint-name mapping is a separate conversion stage."}}};
    return d;
}
AdapterResult SlAnimAdapter::importFile(const std::string& path, AvatarDocument& output) const {
    AdapterResult result; result.report.sourceFormat=descriptor().id; result.report.sourceVersion="1.0";
    std::ifstream file(path,std::ios::binary);
    if(!file){result.error="Unable to open SL animation file.";return result;}
    file.seekg(0,std::ios::end);const auto length=file.tellg();
    if(length<0||static_cast<std::uint64_t>(length)>limits_.maxFileBytes){result.error="SL animation file exceeds configured size limit.";return result;}
    file.seekg(0,std::ios::beg);std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
    if(!bytes.empty()&&!file.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()))){result.error="Unable to read complete SL animation file.";return result;}
    SlAnimation animation;const auto decoded=decodeSlAnim(bytes,animation,limits_);
    if(!decoded.success){result.error=decoded.error;return result;}
    output.slAnimations.push_back(std::move(animation));result.success=true;
    result.report.findings.push_back({ConversionDisposition::Preserved,"sl-animation","file",".slAnimations","Native SL animation fields imported without flattening."});
    return result;
}
AdapterResult SlAnimAdapter::exportFile(const AvatarDocument& document,const std::string& path) const {
    AdapterResult result;result.report.targetFormat=descriptor().id;result.report.targetVersion="1.0";
    if(document.slAnimations.size()!=1){result.error="SL .anim export requires exactly one native SL animation in the document.";return result;}
    std::vector<std::uint8_t> bytes;const auto encoded=encodeSlAnim(document.slAnimations.front(),bytes,limits_);
    if(!encoded.success){result.error=encoded.error;return result;}
    std::ofstream file(path,std::ios::binary|std::ios::trunc);
    if(!file){result.error="Unable to create SL animation output file.";return result;}
    if(!bytes.empty())file.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
    if(!file){result.error="Failed while writing SL animation output file.";return result;}
    result.success=true;result.report.findings.push_back({ConversionDisposition::Preserved,"sl-animation",".slAnimations","file","Native SL animation fields exported without flattening."});
    return result;
}
} // namespace uac
