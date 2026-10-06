#pragma once
/**
 * @file dat.hpp
 *
 * Byte swapper for Courage-Reborn `.dat` files.
 *
 * `.dat` is a catch-all extension whose layout depends entirely on the game, so
 * this registration is intentionally kept out of gcesfa's default format set
 * and lives with the game instead. The tables below describe the Twilight
 * Princess resources that need swapping.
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
/// (`field.dat`, `portal.dat`, `event_list.dat`, `camtype.dat`, `camstyle.dat`).
void RegisterDat(esfa::interface::Registry& registry);

} // namespace cr::assets
