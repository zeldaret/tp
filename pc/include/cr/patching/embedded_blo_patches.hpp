#pragma once

#include <span>
#include <string_view>

namespace cr::patching {

std::span<const std::string_view> embeddedBloPatches();

}  // namespace cr::patching
