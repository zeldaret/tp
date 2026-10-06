#pragma once
/**
 * @file dat.hpp
 *
 * Byte swapper for the Twilight Princess `.dat` containers.
 *
 * `.dat` is a game-defined extension; the reader/writer dispatches on the
 * resource filename and byte-reverses the multi-byte fields of the known
 * tables. All multi-byte integers in file streams are big-endian.
 */

#include <cstdint>
#include <vector>

#include "esfa/interface/asset.hpp"
#include "esfa/interface/registry.hpp"

namespace cr::assets {

/// Whole-file payload for a `.dat` resource.
class DatFile : public esfa::interface::ParsedAsset {
public:
    std::vector<uint8_t> data;  ///<@nodoc
};

/// Registers the reader/writer for the Twilight Princess `.dat` resources
/// (`field.dat`, `portal.dat`, `event_list.dat`, `camtype.dat`, `camstyle.dat`,
/// `spec.dat`).
void RegisterDat(esfa::interface::Registry& registry);

} // namespace cr::assets
