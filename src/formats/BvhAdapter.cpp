#include "formats/BvhAdapter.h"
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cmath>
#include <fstream>
#include <iterator>
#include <sstream>
#include <set>
#include <utility>
#include <vector>
namespace uac {
namespace {
struct Tokenizer {
 std::vector<std::string> t; std::size_t p{0};
 explicit Tokenizer(const std::string& s) {
  std::string cur;
  for(std::size_t i=0;i<s.size();) {
   if(std::isspace(static_cast<unsigned char>(s[i]))) { if(!cur.empty()){t.push_back(cur);cur.clear();} ++i; continue; }
   if(s[i]=='#') { if(!cur.empty()){t.push_back(cur);cur.clear();} while(i<s.size()&&s[i]!='\n')++i; continue; }
   if(s[i]=='{'||s[i]=='}') { if(!cur.empty()){t.push_back(cur);cur.clear();} t.emplace_back(1,s[i++]); continue; }
   cur.push_back(s[i++]);
  }
  if(!cur.empty())t.push_back(cur);
 }
 bool has()const{return p<t.size();}
 std::string take(){return has()?t[p++]:std::string{};}
 bool accept(const std::string& x){if(has()&&t[p]==x){++p;return true;}return false;}
 bool expect(const std::string& x,std::string& e){if(accept(x))return true;e="Expected '"+x+"' in BVH.";return false;}
 bool number(double& v){if(!has())return false;try{std::size_t n=0;v=std::stod(t[p],&n);if(n!=t[p].size()||!std::isfinite(v))return false;++p;return true;}catch(...){return false;}}
};
struct Node {std::string name,parent;Vec3 offset;std::vector<std::string> channels;std::vector<std::size_t> channelIndices;};
Vec4 mulQ(const Vec4&a,const Vec4&b){return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};}
Vec4 axisQ(char axis,double deg){const double h=deg*3.14159265358979323846/360.0,s=std::sin(h),c=std::cos(h);if(axis=='X')return{s,0,0,c};if(axis=='Y')return{0,s,0,c};return{0,0,s,c};}
std::vector<double> matrix(const Vec3& p){return {1,0,0,0,0,1,0,0,0,0,1,0,p.x,p.y,p.z,1};}
}
BvhParseResult parseBvhText(const std::string& text,const BvhImportOptions& opt){
 BvhParseResult out; if(!std::isfinite(opt.unitScaleToMeters)||opt.unitScaleToMeters<=0){out.error="BVH unit scale must be finite and positive.";return out;}
 if(text.size()>opt.maxInputBytes){out.error="BVH input exceeds the configured byte limit.";return out;}
 Tokenizer z(text); if(!z.expect("HIERARCHY",out.error))return out;
 if(!z.expect("ROOT",out.error))return out;
 std::vector<Node> nodes; std::size_t totalChannels=0; std::set<std::string> nodeNames;
 auto parseNode=[&](auto&& self,const std::string& name,const std::string& parent)->bool{
  if(nodes.size()>=opt.maxJoints){out.error="BVH joint limit exceeded.";return false;}
  if(name.empty()||!nodeNames.insert(name).second){out.error="BVH joint names must be non-empty and unique.";return false;}
  Node n;n.name=name;n.parent=parent;const std::size_t idx=nodes.size();nodes.push_back(n);
  if(!z.expect("{",out.error))return false;
  while(z.has()&&z.t[z.p]!="}") {
   const std::string key=z.take();
   if(key=="OFFSET"){double x,y,v;if(!z.number(x)||!z.number(y)||!z.number(v)){out.error="Invalid BVH OFFSET.";return false;}nodes[idx].offset={x,y,v};}
   else if(key=="CHANNELS"){double count;if(!z.number(count)||count<0||count>opt.maxChannelsPerJoint||std::floor(count)!=count){out.error="Invalid BVH channel count.";return false;}for(int c=0;c<static_cast<int>(count);++c){if(!z.has()){out.error="Truncated BVH CHANNELS.";return false;}auto ch=z.take();if(ch!="Xposition"&&ch!="Yposition"&&ch!="Zposition"&&ch!="Xrotation"&&ch!="Yrotation"&&ch!="Zrotation"){out.error="Unsupported BVH channel: "+ch;return false;}nodes[idx].channels.push_back(ch);nodes[idx].channelIndices.push_back(totalChannels++);}}
   else if(key=="JOINT"){if(!z.has()){out.error="Missing BVH joint name.";return false;}if(!self(self,z.take(),name))return false;}
   else if(key=="End"){if(!z.expect("Site",out.error)||!z.expect("{",out.error))return false;if(nodes.size()>=opt.maxJoints){out.error="BVH joint limit exceeded by End Site.";return false;}Node end;end.name=name+"_EndSite";if(!nodeNames.insert(end.name).second){out.error="BVH End Site name collides with another joint.";return false;}end.parent=name;double x,y,v;if(!z.expect("OFFSET",out.error)||!z.number(x)||!z.number(y)||!z.number(v)||!z.expect("}",out.error)){out.error="Invalid BVH End Site.";return false;}end.offset={x,y,v};nodes.push_back(end);}
   else {out.error="Unexpected BVH hierarchy token: "+key;return false;}
  }
  return z.expect("}",out.error);
 };
 if(!z.has()){out.error="Missing BVH root name.";return out;}const auto rootName=z.take();if(!parseNode(parseNode,rootName,""))return out;
 if(!z.expect("MOTION",out.error))return out;
 if(!z.expect("Frames:",out.error)){return out;}double frameCount;if(!z.number(frameCount)||frameCount<0||frameCount>opt.maxFrames||std::floor(frameCount)!=frameCount){out.error="Invalid BVH frame count.";return out;}
 if(!z.expect("Frame",out.error)||!z.expect("Time:",out.error))return out;double frameTime;if(!z.number(frameTime)||frameTime<=0){out.error="Invalid BVH frame time.";return out;}
 if(totalChannels!=0 && static_cast<std::size_t>(frameCount)>opt.maxTotalMotionValues/totalChannels){out.error="BVH motion data exceeds the configured value limit.";return out;}
 out.skeleton.id="bvh:skeleton";out.skeleton.name="BVH Skeleton";out.skeleton.coordinateSystem=opt.coordinateSystem;out.skeleton.bindPoseDescription="BVH OFFSET hierarchy";
 for(const auto& n:nodes){Joint j;j.id="bvh:"+n.name;j.name=n.name;j.parentId=n.parent.empty()?"":"bvh:"+n.parent;j.localTransform=matrix({n.offset.x*opt.unitScaleToMeters,n.offset.y*opt.unitScaleToMeters,n.offset.z*opt.unitScaleToMeters});out.skeleton.joints.push_back(std::move(j));}
 out.animation.id="bvh:motion";out.animation.name="BVH Motion";out.animation.durationSeconds=frameCount>0?(frameCount-1)*frameTime:0;
 std::vector<std::vector<AnimationQuaternionKey>> rotations(nodes.size());std::vector<std::vector<AnimationVectorKey>> translations(nodes.size());
 for(std::size_t f=0;f<static_cast<std::size_t>(frameCount);++f){
  const double time=f*frameTime;
  for(std::size_t ni=0;ni<nodes.size();++ni){const auto& n=nodes[ni];if(n.channels.empty())continue;Vec3 pos{0,0,0};Vec4 q{0,0,0,1};bool hasPos=false,hasRot=false;
   for(const auto& ch:n.channels){double v;if(!z.number(v)){out.error="BVH motion data is truncated or non-numeric.";return out;}
    if(ch=="Xposition"){pos.x=v*opt.unitScaleToMeters;hasPos=true;}else if(ch=="Yposition"){pos.y=v*opt.unitScaleToMeters;hasPos=true;}else if(ch=="Zposition"){pos.z=v*opt.unitScaleToMeters;hasPos=true;}
    else {q=mulQ(q,axisQ(ch[0],v));hasRot=true;}
   }
   if(hasRot){const double l=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);q.x/=l;q.y/=l;q.z/=l;q.w/=l;rotations[ni].push_back({time,q});}
   if(hasPos)translations[ni].push_back({time,pos});
  }
 }
 if(z.has()){out.error="Unexpected trailing tokens after BVH motion.";return out;}
 for(std::size_t i=0;i<nodes.size();++i){if(!rotations[i].empty()){AnimationTrack t;t.id=out.animation.id+":"+out.skeleton.joints[i].id+":rotation";t.targetJointId=out.skeleton.joints[i].id;t.path=AnimationChannelPath::Rotation;t.rotationKeys=std::move(rotations[i]);out.animation.tracks.push_back(std::move(t));}if(!translations[i].empty()){AnimationTrack t;t.id=out.animation.id+":"+out.skeleton.joints[i].id+":translation";t.targetJointId=out.skeleton.joints[i].id;t.path=AnimationChannelPath::Translation;t.vectorKeys=std::move(translations[i]);out.animation.tracks.push_back(std::move(t));}}
 out.animation.extensions["org.bvh.frame_time_seconds"]=std::to_string(frameTime);
 out.animation.extensions["org.bvh.frame_count"]=std::to_string(frameCount);
 out.skeleton.extensions["org.bvh.unit_scale_to_meters"]=std::to_string(opt.unitScaleToMeters);
 out.success=true;return out;
}
const FormatDescriptor& BvhAdapter::descriptor()const{static const FormatDescriptor d{"bvh","Biovision Hierarchy", {".bvh"},{{"skeleton",FeatureSupport::Full,FeatureSupport::Unsupported,"Hierarchy and offsets import; export not implemented."},{"animation",FeatureSupport::Partial,FeatureSupport::Unsupported,"Position and Euler rotation channels import to UAF."}}};return d;}
AdapterResult BvhAdapter::importFile(const std::string& path,AvatarDocument& output)const{
 AdapterResult r;std::ifstream f(path,std::ios::binary);if(!f){r.error="Unable to open BVH file.";return r;}f.seekg(0,std::ios::end);const auto fileSize=f.tellg();if(fileSize<0||static_cast<std::uint64_t>(fileSize)>BvhImportOptions{}.maxInputBytes){r.error="BVH input exceeds the configured byte limit.";return r;}f.seekg(0,std::ios::beg);std::string s((std::istreambuf_iterator<char>(f)),{});auto parsed=parseBvhText(s);if(!parsed.success){r.error=parsed.error;return r;}
 output.skeletons.push_back(std::move(parsed.skeleton));output.animations.push_back(std::move(parsed.animation));r.success=true;return r;
}
AdapterResult BvhAdapter::exportFile(const AvatarDocument&,const std::string&)const{AdapterResult r;r.error="BVH export is not implemented yet; import is supported.";return r;}
} // namespace uac
