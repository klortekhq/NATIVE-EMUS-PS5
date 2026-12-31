#pragma once
#include "shelf/model.hpp"
#include <cstdint>
#include <vector>
#include <string_view>
namespace shelf {
struct Presentation;
struct Image { unsigned width{},height{};std::vector<std::uint32_t> pixels; };
Image load_ppm(std::string_view path); // bounded P6, optional own local cover; no artwork embedded
using CoverLookup = const Image*(*)(std::string_view,void*);
Image render(const Library&,const Image* selected_cover=nullptr,unsigned width=960,unsigned height=540,Evidence evidence={},CoverLookup lookup=nullptr,void* state=nullptr,const Presentation* presentation=nullptr);
bool write_ppm(const Image&,std::string_view path);
}
