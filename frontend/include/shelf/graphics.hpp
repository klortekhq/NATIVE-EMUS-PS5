#pragma once
#include "shelf/model.hpp"
namespace shelf {
// GPU backend support must come from the selected engine AND the console,
// not a registry label or upstream Windows/Linux build.
enum class GraphicsPath { unavailable, software_videoout, software_vulkan_present, native_vulkan };
struct GraphicsEvidence {
 bool native_adapter{}, software_frames{}, videoout_verified{};
 bool vulkan_device_verified{}, vulkan_present_verified{}, vulkan_engine_verified{};
 bool enhanced_verified{};
};
constexpr GraphicsPath graphics_path(const Target& t, Profile p, GraphicsEvidence e) noexcept {
 if(t.status=="metadata-only"||!e.native_adapter||(p==Profile::enhanced&&!e.enhanced_verified))return GraphicsPath::unavailable;
 const bool vk=e.vulkan_device_verified&&e.vulkan_present_verified;
 if((t.graphics=="hardware"||t.graphics=="mixed")&&vk&&e.vulkan_engine_verified)return GraphicsPath::native_vulkan;
 if(e.software_frames&&(t.graphics=="software"||t.graphics=="mixed")){
  if(vk)return GraphicsPath::software_vulkan_present;
  if(e.videoout_verified)return GraphicsPath::software_videoout;
 }
 return GraphicsPath::unavailable;
}
}
