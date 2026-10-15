/**
 * @file dat.cpp
 *
 * In-place byte swapper for the Twilight Princess `.dat` containers.
 *
 * All multi-byte integers in file streams are big-endian:
 *
 *  - `field.dat`      - field map header plus stage, region and room tables
 *  - `portal.dat`     - portal warp table
 *  - `event_list.dat` - event actor, staff, cut, data and word tables
 *  - `camtype.dat`    - camera type table
 *  - `camstyle.dat`   - camera style table
 *  - `spec.dat`       - special parameters
 */

#include "cr/boot/assets/formats/dat.hpp"

#include <algorithm>
#include <any>
#include <cctype>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "esfa/interface/asset.hpp"
#include "esfa/interface/registry.hpp"
#include "esfa/processing/binary/reader.hpp"
#include "esfa/processing/binary/writer.hpp"
#include "esfa/processing/stream/stream.hpp"
#include "gcesfa/utils/writer_utils.hpp"

namespace {

using gcesfa::utils::ReadBE32;
using gcesfa::utils::WriteBytes;

struct DatFieldSwap {
    uint32_t offset;
    uint8_t width;
};

struct DatTableLayout {
    uint32_t stride;
    const DatFieldSwap* fields;
    size_t fieldCount;
};

const DatFieldSwap kFieldsStage[] = { {0x0A, 2}, {0x0C, 4}, {0x10, 4} };

const DatFieldSwap kFieldsRegion[] = {
    {0x02, 2}, {0x04, 4}, {0x08, 4}, {0x0C, 4}, {0x10, 4},
    {0x14, 4}, {0x18, 4}, {0x1C, 4}, {0x20, 4}, {0x24, 4}
};

const DatFieldSwap kFieldsPortal[] = { {0x0C, 2}, {0x10, 4}, {0x14, 4}, {0x18, 4} };

const DatFieldSwap kFieldsEvEvent[] = {
    {0x20, 4}, {0x24, 4}, {0x28, 4},
    {0x2C, 4}, {0x30, 4}, {0x34, 4}, {0x38, 4}, {0x3C, 4},
    {0x40, 4}, {0x44, 4}, {0x48, 4}, {0x4C, 4}, {0x50, 4},
    {0x54, 4}, {0x58, 4}, {0x5C, 4}, {0x60, 4}, {0x64, 4},
    {0x68, 4}, {0x6C, 4}, {0x70, 4}, {0x74, 4}, {0x78, 4},
    {0x7C, 4}, {0x80, 4}, {0x84, 4},
    {0x88, 4}, {0x8C, 4}, {0x90, 4},
    {0x96, 2},
    {0x98, 4}, {0x9C, 4}, {0xA0, 4}, {0xA4, 4}, {0xA8, 4}
};

const DatFieldSwap kFieldsEvStaff[] = {
    {0x20, 4}, {0x24, 4}, {0x28, 4}, {0x2C, 4}, {0x30, 4},
    {0x34, 2}, {0x36, 2}, {0x38, 4}, {0x3C, 4}
};

const DatFieldSwap kFieldsEvCut[] = {
    {0x20, 4}, {0x24, 4}, {0x28, 4}, {0x2C, 4},
    {0x30, 4}, {0x34, 4}, {0x38, 4}, {0x3C, 4}
};

const DatFieldSwap kFieldsEvData[] = {
    {0x20, 4}, {0x24, 4}, {0x28, 4}, {0x2C, 4}, {0x30, 4}
};

const DatFieldSwap kFieldsEvWord[] = { {0x00, 4} };

const DatFieldSwap kFieldsCamType[] = {
    {0x18, 2}, {0x1A, 2}, {0x1C, 2}, {0x1E, 2}, {0x20, 2}, {0x22, 2},
    {0x24, 2}, {0x26, 2}, {0x28, 2}, {0x2A, 2}, {0x2C, 2}, {0x2E, 2},
    {0x30, 2}, {0x32, 2}, {0x34, 2}, {0x36, 2}, {0x38, 2}, {0x3A, 2},
    {0x3C, 2}, {0x3E, 2}, {0x40, 2}, {0x42, 2}
};

const DatFieldSwap kFieldsCamStyle[] = {
    {0x00, 4}, {0x04, 2}, {0x06, 2},
    {0x08, 4}, {0x0C, 4}, {0x10, 4}, {0x14, 4}, {0x18, 4}, {0x1C, 4}, {0x20, 4},
    {0x24, 4}, {0x28, 4}, {0x2C, 4}, {0x30, 4}, {0x34, 4}, {0x38, 4}, {0x3C, 4},
    {0x40, 4}, {0x44, 4}, {0x48, 4}, {0x4C, 4}, {0x50, 4}, {0x54, 4}, {0x58, 4},
    {0x5C, 4}, {0x60, 4}, {0x64, 4}, {0x68, 4}, {0x6C, 4}, {0x70, 4}, {0x74, 4}
};

template <typename T, size_t N>
constexpr size_t FieldCount(const T (&)[N])
{
    return N;
}

void SwapInPlace(uint8_t* p, uint8_t width)
{
    for (uint8_t i = 0; i < width / 2; ++i) {
        std::swap(p[i], p[width - 1 - i]);
    }
}

bool SwapAt(std::vector<uint8_t>& data, size_t offset, uint8_t width)
{
    if (offset + width > data.size()) {
        return false;
    }
    SwapInPlace(data.data() + offset, width);
    return true;
}

bool SwapCountedTable(std::vector<uint8_t>& data, uint32_t tableOffset, const DatTableLayout& layout)
{
    if (tableOffset >= data.size()) {
        return false;
    }

    const uint32_t count = data[tableOffset];
    const size_t base = static_cast<size_t>(tableOffset) + 4;

    if (base + static_cast<size_t>(count) * layout.stride > data.size()) {
        return false;
    }

    for (uint32_t e = 0; e < count; ++e) {
        const size_t entry = base + static_cast<size_t>(e) * layout.stride;
        for (size_t f = 0; f < layout.fieldCount; ++f) {
            SwapInPlace(data.data() + entry + layout.fields[f].offset, layout.fields[f].width);
        }
    }

    return true;
}

bool CheckSpan(const std::vector<uint8_t>& data, uint32_t offset, uint32_t count, uint32_t stride)
{
    if (count == 0) {
        return true;
    }
    if (count > 0x7FFFFFFFu || offset > data.size()) {
        return false;
    }
    return static_cast<uint64_t>(count) * stride <= data.size() - offset;
}

void SwapArray(std::vector<uint8_t>& data, uint32_t offset, uint32_t count, const DatTableLayout& layout)
{
    if (layout.fields == nullptr || layout.fieldCount == 0) {
        return;
    }
    for (uint32_t e = 0; e < count; ++e) {
        const size_t entry = static_cast<size_t>(offset) + static_cast<size_t>(e) * layout.stride;
        for (size_t f = 0; f < layout.fieldCount; ++f) {
            SwapInPlace(data.data() + entry + layout.fields[f].offset, layout.fields[f].width);
        }
    }
}

bool SwapRoomTable(std::vector<uint8_t>& data, uint32_t tableOffset)
{
    if (tableOffset >= data.size()) {
        return false;
    }

    const uint32_t count = data[tableOffset];
    size_t entry = static_cast<size_t>(tableOffset) + 4;

    for (uint32_t e = 0; e < count; ++e) {
        if (entry + 0x0B > data.size()) {
            return false;
        }

        const uint32_t roomCount = data[entry + 0x0A];
        size_t stride = 0x0B + static_cast<size_t>(roomCount);
        if ((roomCount % 2) == 0) {
            stride += 1;
        }

        if (entry + stride > data.size()) {
            return false;
        }

        SwapInPlace(data.data() + entry + 0x08, 2);
        entry += stride;
    }

    return true;
}

bool SwapFieldDat(std::vector<uint8_t>& data)
{
    if (data.size() < 0x18) {
        return false;
    }

    const uint32_t stageOffset = ReadBE32(data.data() + 0x04);
    const uint32_t regionOffset = ReadBE32(data.data() + 0x08);
    const uint32_t virtualOffset = ReadBE32(data.data() + 0x0C);
    const uint32_t roomOffset = ReadBE32(data.data() + 0x10);

    if (stageOffset >= data.size() || regionOffset >= data.size() ||
        virtualOffset >= data.size() || roomOffset >= data.size()) {
        return false;
    }

    for (uint32_t i = 0; i < 5; ++i) {
        SwapAt(data, static_cast<size_t>(i) * 4, 4);
    }

    SwapAt(data, 0x14, 2);
    SwapAt(data, 0x16, 2);

    const bool stageOk = SwapCountedTable(data, stageOffset, {0x14, kFieldsStage, 3});
    const bool regionOk = SwapCountedTable(data, regionOffset, {0x28, kFieldsRegion, 10});
    const bool roomOk = SwapRoomTable(data, roomOffset);

    return stageOk && regionOk && roomOk;
}

bool SwapPortalDat(std::vector<uint8_t>& data)
{
    if (data.size() < 0x0C) {
        return false;
    }

    const uint32_t count = data[0x08];
    if (0x0C + static_cast<size_t>(count) * 0x1C > data.size()) {
        return false;
    }

    for (uint32_t e = 0; e < count; ++e) {
        const size_t entry = 0x0C + static_cast<size_t>(e) * 0x1C;
        for (const DatFieldSwap& fld : kFieldsPortal) {
            SwapInPlace(data.data() + entry + fld.offset, fld.width);
        }
    }

    return true;
}

bool SwapEventListDat(std::vector<uint8_t>& data)
{
    if (data.size() < 0x40) {
        return false;
    }

    const uint32_t tops[7] = {
        ReadBE32(data.data() + 0x00), ReadBE32(data.data() + 0x08),
        ReadBE32(data.data() + 0x10), ReadBE32(data.data() + 0x18),
        ReadBE32(data.data() + 0x20), ReadBE32(data.data() + 0x28),
        ReadBE32(data.data() + 0x30)
    };

    const uint32_t nums[7] = {
        ReadBE32(data.data() + 0x04), ReadBE32(data.data() + 0x0C),
        ReadBE32(data.data() + 0x14), ReadBE32(data.data() + 0x1C),
        ReadBE32(data.data() + 0x24), ReadBE32(data.data() + 0x2C),
        ReadBE32(data.data() + 0x34)
    };

    const DatTableLayout layouts[7] = {
        {0xB0, kFieldsEvEvent, FieldCount(kFieldsEvEvent)},
        {0x50, kFieldsEvStaff, FieldCount(kFieldsEvStaff)},
        {0x50, kFieldsEvCut, FieldCount(kFieldsEvCut)},
        {0x40, kFieldsEvData, FieldCount(kFieldsEvData)},
        {0x04, kFieldsEvWord, FieldCount(kFieldsEvWord)},
        {0x04, kFieldsEvWord, FieldCount(kFieldsEvWord)},
        {0x01, nullptr, 0}
    };

    for (uint32_t c = 0; c < 7; ++c) {
        if (!CheckSpan(data, tops[c], nums[c], layouts[c].stride)) {
            return false;
        }
    }

    for (uint32_t i = 0; i < 14; ++i) {
        SwapAt(data, static_cast<size_t>(i) * 4, 4);
    }

    for (uint32_t c = 0; c < 7; ++c) {
        SwapArray(data, tops[c], nums[c], layouts[c]);
    }

    return true;
}

bool SwapCamTypeDat(std::vector<uint8_t>& data)
{
    if (data.size() < 0x08) {
        return false;
    }

    const uint32_t count = ReadBE32(data.data() + 0x04);
    if (!CheckSpan(data, 0x08, count, 0x44)) {
        return false;
    }

    SwapAt(data, 0x04, 4);
    SwapArray(data, 0x08, count, {0x44, kFieldsCamType, FieldCount(kFieldsCamType)});

    return true;
}

bool SwapCamStyleDat(std::vector<uint8_t>& data)
{
    if (data.size() < 0x08) {
        return false;
    }

    const uint32_t count = ReadBE32(data.data() + 0x04);
    if (!CheckSpan(data, 0x08, count, 0x78)) {
        return false;
    }

    SwapAt(data, 0x04, 4);
    SwapArray(data, 0x08, count, {0x78, kFieldsCamStyle, FieldCount(kFieldsCamStyle)});

    return true;
}

bool SwapSpecDat(std::vector<uint8_t>& data)
{
    if (data.size() == 20) {
        SwapAt(data, 0, 4);
        SwapAt(data, 4, 4);
        SwapAt(data, 8, 4);
        return true;
    }

    if (data.size() >= 2) {
        SwapInPlace(data.data() + 0x00, 2);
    }
    if (data.size() >= 4) {
        SwapInPlace(data.data() + 0x02, 2);
    }

    size_t pos = 0x04;
    while (pos + 4 <= data.size()) {
        const uint32_t header = ReadBE32(data.data() + pos);
        const uint8_t blockType = static_cast<uint8_t>((header >> 24) & 0xFF);
        const uint32_t blockSize = header & 0x00FFFFFFu;

        SwapInPlace(data.data() + pos, 4);

        if (blockType == 0) {
            return true;
        }

        const size_t payload = pos + 4;
        if (payload + blockSize > data.size()) {
            return false;
        }

        if (blockType == 1 || blockType == 2 || blockType == 4) {
            if ((blockSize % 4) != 0) {
                return false;
            }
            for (size_t off = 0; off < blockSize; off += 4) {
                SwapInPlace(data.data() + payload + off, 4);
            }
        }

        pos = payload + blockSize;
    }

    return true;
}

std::string ResourceName(const esfa::interface::AssetMeta& meta)
{
    std::string name = meta.sourceFile.filename().string();
    if (name.empty()) {
        name = meta.name;
    }
    const size_t slash = name.find_last_of("/\\");
    if (slash != std::string::npos) {
        name.erase(0, slash + 1);
    }
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return name;
}

std::shared_ptr<esfa::interface::ParsedAsset> ParseDat(
    esfa::binary::Reader& reader,
    const esfa::interface::AssetMeta& meta,
    std::any& /*ctx*/)
{
    auto dat = std::make_shared<cr::assets::DatFile>();

    dat->data.resize(meta.size);
    if (meta.size > 0) {
        reader.Seek(0, esfa::stream::SeekOffsetType::Start);
        reader.Read(reinterpret_cast<char*>(dat->data.data()), static_cast<int32_t>(meta.size));
    }

    if (reader.GetEndianness() == esfa::bit::Endianness::Native) {
        return dat;
    }

    const std::string name = ResourceName(meta);

    bool handled = true;
    if (name == "field.dat") {
        handled = SwapFieldDat(dat->data);
    } else if (name == "portal.dat") {
        handled = SwapPortalDat(dat->data);
    } else if (name == "event_list.dat") {
        handled = SwapEventListDat(dat->data);
    } else if (name == "camtype.dat") {
        handled = SwapCamTypeDat(dat->data);
    } else if (name == "camstyle.dat") {
        handled = SwapCamStyleDat(dat->data);
    } else if (name == "spec.dat") {
        handled = SwapSpecDat(dat->data);
    }

    if (!handled) {
        throw std::runtime_error("ParseDat: malformed field map data in '" + name + "'");
    }

    return dat;
}

void ExportDat(
    esfa::binary::Writer& writer,
    std::shared_ptr<esfa::interface::ParsedAsset> asset,
    std::any& /*ctx*/)
{
    auto dat = std::static_pointer_cast<cr::assets::DatFile>(asset);
    WriteBytes(writer, dat->data.data(), dat->data.size());
}

} // namespace

namespace cr::assets {

void RegisterDat(esfa::interface::Registry& registry)
{
    registry.RegisterReader("dat", ParseDat);
    registry.RegisterWriter("dat", ExportDat);
}

} // namespace cr::assets
