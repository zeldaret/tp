#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace cr::assets::dvd {

bool mountDiscImage(const std::string& isoPath);
void mountExtractedUnswapped(const std::filesystem::path& rootOverride = {});
void unmount();
bool isMounted();
bool readBootHeader(void* out, size_t size);
bool readRawFile(const std::string& relPath, std::vector<uint8_t>& out);

} // namespace cr::assets::dvd
