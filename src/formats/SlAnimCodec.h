#pragma once
#include "core/AvatarDocument.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace uac {
struct SlAnimCodecLimits { std::size_t maxFileBytes{64u*1024u*1024u}; std::size_t maxStringBytes{4096}; std::size_t maxJoints{256}; std::size_t maxKeysPerCurve{1000000}; std::size_t maxConstraints{4096}; };
struct SlAnimCodecResult { bool success{false}; std::string error; };
SlAnimCodecResult decodeSlAnim(const std::vector<std::uint8_t>& bytes, SlAnimation& output, const SlAnimCodecLimits& limits = {});
SlAnimCodecResult encodeSlAnim(const SlAnimation& animation, std::vector<std::uint8_t>& output, const SlAnimCodecLimits& limits = {});
} // namespace uac
