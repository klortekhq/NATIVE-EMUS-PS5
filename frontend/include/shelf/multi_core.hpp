#pragma once
#include <corehost/libretro_abi.hpp>
#include <span>
#include <string_view>
namespace shelf {
struct LinkedEngine { std::string_view system; corehost::lr::StaticApi api; bool verified; };
std::span<const LinkedEngine> linked_engines() noexcept;
}
