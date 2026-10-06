#pragma once

#include <cstddef>
#include <cstdint>

namespace cr::patching {

size_t initBloPatches();

const char* bloSourceName(const char* pResourceName);
const void* patchBloResource(const char* pResourceName, const void* pData, uint32_t& rSize);

}  // namespace cr::patching
