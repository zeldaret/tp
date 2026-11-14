#include "cr/ui/saves.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/ui/collect_model.hpp"
#include "cr/ui/session.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "d/d_com_inf_game.h"
#include "d/d_kankyo.h"
#include "f_op/f_op_overlap_mng.h"
#include "f_op/f_op_scene_mng.h"
#include "f_pc/f_pc_manager.h"
#include "f_pc/f_pc_name.h"
#include "m_Do/m_Do_MemCard.h"
#include "m_Do/m_Do_MemCardRWmng.h"
#include "m_Do/m_Do_Reset.h"
#include "m_Do/m_Do_audio.h"

#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <future>
#include <optional>
#include <vector>

namespace cr::ui::saves {
    namespace {
        namespace fs = std::filesystem;

        using JsonWriter = rapidjson::Writer<rapidjson::StringBuffer>;

        constexpr std::string_view kExtension = ".gci";
        constexpr std::string_view kDefaultCardId = "gczelda2";
        constexpr size_t kGciHeaderSize = 0x40;
        constexpr size_t kCardPayloadSize = 0x8000;
        constexpr size_t kSlotsOffset = 8;
        constexpr size_t kSlotSize = 0xA94;
        constexpr size_t kSlotCount = 3;
        constexpr std::array<size_t, 2> kSectorOffsets = {0x4000, 0x6000};

        constexpr size_t kMaxLifeOffset = 0x000;
        constexpr size_t kRupeeOffset = 0x004;
        constexpr size_t kSelectEquipOffset = 0x013;
        constexpr size_t kDateIplOffset = 0x028;
        constexpr size_t kReturnStageOffset = 0x058;
        constexpr size_t kGetItemOffset = 0x0CC;
        constexpr size_t kFusedShadowOffset = 0x109;
        constexpr size_t kMirrorShardOffset = 0x10A;
        constexpr size_t kPoeSoulOffset = 0x10C;
        constexpr size_t kTotalTimeOffset = 0x1A8;
        constexpr size_t kPlayerNameOffset = 0x1B4;
        constexpr size_t kHorseNameOffset = 0x1C5;
        constexpr size_t kNameLength = 16;
        constexpr size_t kStageNameLength = 8;

        constexpr int64_t kTicksPerSecond = 40500000;
        constexpr int64_t kUnix2000Seconds = 946684800;
        constexpr int64_t kGcEpochMinSeconds = 31536000;

        constexpr u8 kRupeeItems[] = {
            dItemNo_GREEN_RUPEE_e, dItemNo_BLUE_RUPEE_e, dItemNo_YELLOW_RUPEE_e, dItemNo_RED_RUPEE_e,
            dItemNo_PURPLE_RUPEE_e, dItemNo_ORANGE_RUPEE_e, dItemNo_SILVER_RUPEE_e,
        };

        struct GearItem {
            u8 item;
            std::string_view key;
        };

        constexpr GearItem kGearItems[] = {
            {dItemNo_WOOD_STICK_e, "woodenSword"},   {dItemNo_SWORD_e, "ordonSword"},
            {dItemNo_MASTER_SWORD_e, "masterSword"}, {dItemNo_LIGHT_SWORD_e, "lightSword"},
            {dItemNo_WOOD_SHIELD_e, "woodenShield"}, {dItemNo_SHIELD_e, "ordonShield"},
            {dItemNo_HYLIA_SHIELD_e, "hylianShield"}, {dItemNo_WEAR_KOKIRI_e, "heroClothes"},
            {dItemNo_WEAR_ZORA_e, "zoraArmor"},       {dItemNo_ARMOR_e, "magicArmor"},
        };

        struct StageLabel {
            std::string_view prefix;
            std::string_view label;
        };

        constexpr StageLabel kStageLabels[] = {
            {"F_SP00", "Ordon Ranch"},
            {"F_SP102", "Bridge of Eldin"},
            {"F_SP103", "Ordon Village"},
            {"F_SP104", "Ordon Spring"},
            {"F_SP108", "Faron Woods"},
            {"F_SP109", "Kakariko Village"},
            {"F_SP110", "Death Mountain"},
            {"F_SP111", "Kakariko Graveyard"},
            {"F_SP112", "Zora's River"},
            {"F_SP113", "Zora's Domain"},
            {"F_SP114", "Snowpeak"},
            {"F_SP115", "Lake Hylia"},
            {"F_SP116", "Castle Town"},
            {"F_SP117", "Sacred Grove"},
            {"F_SP118", "Bulblin Camp"},
            {"F_SP121", "Hyrule Field"},
            {"F_SP122", "Castle Town Gates"},
            {"F_SP123", "Great Bridge of Hylia"},
            {"F_SP124", "Gerudo Desert"},
            {"F_SP125", "Mirror Chamber"},
            {"F_SP126", "Upper Zora's River"},
            {"F_SP127", "Fishing Pond"},
            {"F_SP128", "Hidden Village"},
            {"F_SP200", "Hyrule Field"},
            {"R_SP01", "Ordon Village"},
            {"R_SP107", "Hyrule Castle Sewers"},
            {"R_SP108", "Faron Woods"},
            {"R_SP109", "Kakariko Village"},
            {"R_SP110", "Death Mountain"},
            {"R_SP116", "Castle Town"},
            {"R_SP127", "Fishing Pond"},
            {"R_SP128", "Hidden Village"},
            {"R_SP160", "Castle Town"},
            {"R_SP161", "Castle Town"},
            {"R_SP209", "Renado's Sanctuary"},
            {"R_SP300", "Hyrule Castle"},
            {"R_SP301", "Hyrule Castle"},
            {"D_MN01", "Lakebed Temple"},
            {"D_MN04", "Goron Mines"},
            {"D_MN05", "Forest Temple"},
            {"D_MN06", "Temple of Time"},
            {"D_MN07", "City in the Sky"},
            {"D_MN08", "Palace of Twilight"},
            {"D_MN09", "Hyrule Castle"},
            {"D_MN10", "Arbiter's Grounds"},
            {"D_MN11", "Snowpeak Ruins"},
            {"D_SB01", "Cave of Ordeals"},
            {"D_SB02", "Kakariko Gorge Cavern"},
            {"D_SB03", "Lake Hylia Cavern"},
            {"D_SB04", "Goron Stockcave"},
            {"D_SB10", "Faron Woods Cave"},
            {"D_SB", "Grotto"},
        };

        struct SlotInfo {
            bool used = false;
            std::string name;
            std::string horseName;
            std::optional<std::string_view> location;
            double hours = 0.0;
            int rupees = 0;
            int hearts = 0;
            int heartPieces = 0;
            int fusedShadows = 0;
            int mirrorShards = 0;
            int poeSouls = 0;
            std::vector<std::string_view> gear;
            std::vector<std::string_view> equipped;
            std::optional<collectModel::Selection> model;
            int64_t lastPlayed = 0;
            int64_t savedTicks = 0;
        };

        struct CardInfo {
            std::string id;
            std::array<SlotInfo, kSlotCount> slots;
        };

        struct PendingLoad {
            bool active = false;
            bool requested = false;
            int slot = 0;
        };

        PendingLoad sPendingLoad;
        std::future<std::vector<CardInfo>> sNewestScan;
        std::future<std::vector<CardInfo>> sScan;
        std::optional<std::string> sListJson;
        std::vector<CardInfo> sCards;
        std::array<u8, SAVEFILE_SIZE> sCardBuffer = {};

        fs::path saveFolder() {
            return Paths::UserDirFolder(Config::paths.save_folder.value);
        }

        bool isValidId(std::string_view id) {
            if (id.empty() || id == "." || id == "..")
                return false;
            return id.find_first_of("/\\:") == std::string_view::npos;
        }

        std::string stripExtension(std::string_view name) {
            if (name.size() >= kExtension.size() &&
                name.compare(name.size() - kExtension.size(), kExtension.size(), kExtension) == 0)
                name.remove_suffix(kExtension.size());
            return std::string(name);
        }

        std::string fromUtf8Path(const fs::path &path) {
            const std::u8string text = path.u8string();
            return std::string(text.begin(), text.end());
        }

        fs::path toUtf8Path(std::string_view text) {
            return fs::path(std::u8string(text.begin(), text.end()));
        }

        fs::path cardPath(std::string_view id) {
            return saveFolder() / toUtf8Path(std::string(id) + std::string(kExtension));
        }

        uint16_t readBE16(const uint8_t *p) {
            return static_cast<uint16_t>((p[0] << 8) | p[1]);
        }

        uint32_t readBE32(const uint8_t *p) {
            return (static_cast<uint32_t>(p[0]) << 24) | (static_cast<uint32_t>(p[1]) << 16) |
                   (static_cast<uint32_t>(p[2]) << 8) | p[3];
        }

        int countBits(uint8_t value, int bits) {
            int count = 0;
            for (int i = 0; i < bits; i++)
                count += (value >> i) & 1;
            return count;
        }

        bool itemFirstBit(const uint8_t *slot, u8 item) {
            return (readBE32(slot + kGetItemOffset + (item / 32) * 4) >> (item % 32)) & 1;
        }

        std::optional<std::string_view> gearKey(u8 item) {
            for (const GearItem &gear: kGearItems) {
                if (gear.item == item)
                    return gear.key;
            }
            return std::nullopt;
        }

        int64_t readBE64(const uint8_t *p) {
            uint64_t v = 0;
            for (int i = 0; i < 8; i++)
                v = (v << 8) | p[i];
            return static_cast<int64_t>(v);
        }

        bool slotChecksumValid(const uint8_t *slot) {
            uint32_t high = 0;
            uint32_t low = 0;
            for (size_t i = 0; i < kSlotSize - 8; i++) {
                high += slot[i];
                low += ~static_cast<uint32_t>(slot[i]);
            }
            const uint64_t expected = (static_cast<uint64_t>(high) << 32) | low;
            return static_cast<uint64_t>(readBE64(slot + kSlotSize - 8)) == expected;
        }

        std::string latin1ToUtf8(const uint8_t *p, size_t maxLength) {
            std::string out;
            for (size_t i = 0; i < maxLength && p[i] != 0; i++) {
                const uint8_t c = p[i];
                if (c < 0x20)
                    continue;
                if (c < 0x80) {
                    out += static_cast<char>(c);
                } else {
                    out += static_cast<char>(0xC0 | (c >> 6));
                    out += static_cast<char>(0x80 | (c & 0x3F));
                }
            }
            return out;
        }

        std::optional<std::string_view> stageLabel(const uint8_t *p) {
            char raw[kStageNameLength + 1] = {};
            std::memcpy(raw, p, kStageNameLength);
            const std::string_view stage(raw);
            if (stage.empty())
                return std::nullopt;
            for (const StageLabel &entry: kStageLabels) {
                if (stage.substr(0, entry.prefix.size()) == entry.prefix)
                    return entry.label;
            }
            return std::nullopt;
        }

        int64_t fileUnixSeconds(const fs::path &path) {
            std::error_code ec;
            const fs::file_time_type written = fs::last_write_time(path, ec);
            if (ec)
                return 0;
            const auto sinceNow = written - fs::file_time_type::clock::now();
            const auto systemTime = std::chrono::system_clock::now() +
                                    std::chrono::duration_cast<std::chrono::system_clock::duration>(sinceNow);
            return std::chrono::duration_cast<std::chrono::seconds>(systemTime.time_since_epoch()).count();
        }

        int64_t slotUnixSeconds(int64_t dateIpl, int64_t fileSeconds) {
            const int64_t seconds = dateIpl / kTicksPerSecond;
            if (seconds > kUnix2000Seconds)
                return seconds;
            if (seconds > kGcEpochMinSeconds)
                return seconds + kUnix2000Seconds;
            return fileSeconds;
        }

        SlotInfo readSlot(const std::vector<uint8_t> &payload, size_t index, int64_t fileSeconds) {
            SlotInfo info;
            const uint8_t *slot = nullptr;
            for (size_t sector: kSectorOffsets) {
                const uint8_t *candidate = payload.data() + sector + kSlotsOffset + index * kSlotSize;
                if (slotChecksumValid(candidate)) {
                    slot = candidate;
                    break;
                }
            }
            if (!slot || slot[kPlayerNameOffset] == 0)
                return info;

            info.used = true;
            info.name = latin1ToUtf8(slot + kPlayerNameOffset, kNameLength);
            info.horseName = latin1ToUtf8(slot + kHorseNameOffset, kNameLength);
            info.location = stageLabel(slot + kReturnStageOffset);
            info.rupees = readBE16(slot + kRupeeOffset);
            info.hearts = readBE16(slot + kMaxLifeOffset) / 5;
            info.heartPieces = readBE16(slot + kMaxLifeOffset) % 5;
            info.fusedShadows = countBits(slot[kFusedShadowOffset], 3);
            info.mirrorShards = countBits(slot[kMirrorShardOffset], 4);
            info.poeSouls = slot[kPoeSoulOffset];
            for (const GearItem &gear: kGearItems) {
                if (itemFirstBit(slot, gear.item))
                    info.gear.push_back(gear.key);
            }
            info.model = collectModel::selectionForSlot(slot);
            for (size_t i = 0; i < 3; i++) {
                if (std::optional<std::string_view> key = gearKey(slot[kSelectEquipOffset + i]))
                    info.equipped.push_back(*key);
            }
            const int64_t totalTicks = std::max<int64_t>(0, readBE64(slot + kTotalTimeOffset));
            info.hours = std::round(static_cast<double>(totalTicks) / kTicksPerSecond / 3600.0 * 100.0) / 100.0;
            info.savedTicks = readBE64(slot + kDateIplOffset);
            info.lastPlayed = slotUnixSeconds(info.savedTicks, fileSeconds);
            return info;
        }

        bool isRecognizedHeader(const uint8_t *header) {
            return header[0] == 'G' && header[1] == 'Z' && header[2] == '2' && header[4] == '0' && header[5] == '1';
        }

        std::optional<CardInfo> readCard(const fs::path &path) {
            std::ifstream in(path, std::ios::binary);
            if (!in)
                return std::nullopt;

            std::vector<uint8_t> bytes(kGciHeaderSize + kCardPayloadSize);
            in.read(reinterpret_cast<char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
            if (static_cast<size_t>(in.gcount()) != bytes.size() || !isRecognizedHeader(bytes.data()))
                return std::nullopt;

            const std::vector<uint8_t> payload(bytes.begin() + kGciHeaderSize, bytes.end());
            const int64_t fileSeconds = fileUnixSeconds(path);

            CardInfo card;
            card.id = fromUtf8Path(path.stem());
            for (size_t i = 0; i < kSlotCount; i++)
                card.slots[i] = readSlot(payload, i, fileSeconds);
            return card;
        }

        bool naturalLess(std::string_view a, std::string_view b) {
            size_t i = 0;
            size_t j = 0;
            while (i < a.size() && j < b.size()) {
                const bool digitA = a[i] >= '0' && a[i] <= '9';
                const bool digitB = b[j] >= '0' && b[j] <= '9';
                if (digitA && digitB) {
                    while (i < a.size() && a[i] == '0')
                        i++;
                    while (j < b.size() && b[j] == '0')
                        j++;
                    const size_t startA = i;
                    const size_t startB = j;
                    while (i < a.size() && a[i] >= '0' && a[i] <= '9')
                        i++;
                    while (j < b.size() && b[j] >= '0' && b[j] <= '9')
                        j++;
                    const std::string_view numA = a.substr(startA, i - startA);
                    const std::string_view numB = b.substr(startB, j - startB);
                    if (numA.size() != numB.size())
                        return numA.size() < numB.size();
                    if (numA != numB)
                        return numA < numB;
                    continue;
                }
                const char lowerA = (a[i] >= 'A' && a[i] <= 'Z') ? static_cast<char>(a[i] + 32) : a[i];
                const char lowerB = (b[j] >= 'A' && b[j] <= 'Z') ? static_cast<char>(b[j] + 32) : b[j];
                if (lowerA != lowerB)
                    return lowerA < lowerB;
                i++;
                j++;
            }
            return (a.size() - i) < (b.size() - j);
        }

        std::vector<fs::directory_entry> cardEntries() {
            std::vector<fs::directory_entry> entries;
            std::error_code ec;
            const fs::path folder = saveFolder();
            if (!fs::is_directory(folder, ec))
                return entries;

            for (const fs::directory_entry &entry: fs::directory_iterator(folder, ec)) {
                if (entry.is_regular_file(ec) && entry.path().extension() == kExtension)
                    entries.push_back(entry);
            }
            return entries;
        }

        std::vector<CardInfo> readNewestCard() {
            std::vector<CardInfo> cards;
            std::error_code ec;
            std::optional<fs::directory_entry> newest;
            fs::file_time_type newestTime{};
            for (const fs::directory_entry &entry: cardEntries()) {
                const fs::file_time_type written = entry.last_write_time(ec);
                if (!ec && (!newest || written > newestTime)) {
                    newest = entry;
                    newestTime = written;
                }
            }
            if (newest) {
                if (std::optional<CardInfo> card = readCard(newest->path()))
                    cards.push_back(std::move(*card));
            }
            return cards;
        }

        std::vector<CardInfo> readCards() {
            std::vector<CardInfo> cards;
            for (const fs::directory_entry &entry: cardEntries()) {
                if (std::optional<CardInfo> card = readCard(entry.path()))
                    cards.push_back(std::move(*card));
            }
            std::sort(cards.begin(), cards.end(),
                      [](const CardInfo &a, const CardInfo &b) { return naturalLess(a.id, b.id); });
            return cards;
        }

        std::string isoUtc(int64_t unixSeconds) {
            const int64_t days = unixSeconds >= 0 ? unixSeconds / 86400 : (unixSeconds - 86399) / 86400;
            const int64_t secondsOfDay = unixSeconds - days * 86400;
            const int64_t z = days + 719468;
            const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
            const int64_t dayOfEra = z - era * 146097;
            const int64_t yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 - dayOfEra / 146096) / 365;
            const int64_t dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
            const int64_t mp = (5 * dayOfYear + 2) / 153;
            const int64_t day = dayOfYear - (153 * mp + 2) / 5 + 1;
            const int64_t month = mp < 10 ? mp + 3 : mp - 9;
            const int64_t year = yearOfEra + era * 400 + (month <= 2 ? 1 : 0);

            char buffer[32];
            std::snprintf(buffer, sizeof(buffer), "%04lld-%02lld-%02lldT%02lld:%02lld:%02lldZ",
                          static_cast<long long>(year), static_cast<long long>(month), static_cast<long long>(day),
                          static_cast<long long>(secondsOfDay / 3600), static_cast<long long>(secondsOfDay / 60 % 60),
                          static_cast<long long>(secondsOfDay % 60));
            return buffer;
        }

        void writeString(JsonWriter &writer, std::string_view value) {
            writer.String(value.data(), static_cast<rapidjson::SizeType>(value.size()));
        }

        void writeSlot(JsonWriter &writer, size_t index, const SlotInfo &slot) {
            writer.StartObject();
            writer.Key("index");
            writer.Uint(static_cast<unsigned>(index));
            writer.Key("empty");
            writer.Bool(!slot.used);
            writer.Key("name");
            if (slot.used)
                writeString(writer, slot.name);
            else
                writer.Null();
            writer.Key("horseName");
            if (slot.used)
                writeString(writer, slot.horseName);
            else
                writer.Null();
            writer.Key("location");
            if (slot.used && slot.location)
                writeString(writer, *slot.location);
            else
                writer.Null();
            writer.Key("hours");
            writer.Double(slot.used ? slot.hours : 0.0);
            writer.Key("rupees");
            writer.Int(slot.used ? slot.rupees : 0);
            writer.Key("hearts");
            writer.Int(slot.used ? slot.hearts : 0);
            writer.Key("heartPieces");
            writer.Int(slot.heartPieces);
            writer.Key("fusedShadows");
            writer.Int(slot.fusedShadows);
            writer.Key("mirrorShards");
            writer.Int(slot.mirrorShards);
            writer.Key("poeSouls");
            writer.Int(slot.poeSouls);
            writer.Key("gear");
            writer.StartArray();
            for (std::string_view key: slot.gear)
                writeString(writer, key);
            writer.EndArray();
            writer.Key("equipped");
            writer.StartArray();
            for (std::string_view key: slot.equipped)
                writeString(writer, key);
            writer.EndArray();
            writer.Key("collectModel");
            if (slot.used && slot.model) {
                writer.StartObject();
                writer.Key("model");
                writer.String(slot.model->kind == collectModel::Kind::Mirror ? "mirror" : "fusedShadow");
                writer.Key("pieces");
                writer.Int(slot.model->pieces);
                writer.EndObject();
            } else {
                writer.Null();
            }
            writer.Key("lastPlayedISO");
            if (slot.used && slot.lastPlayed > 0)
                writeString(writer, isoUtc(slot.lastPlayed));
            else
                writer.Null();
            writer.EndObject();
        }

        void writeFiles(JsonWriter &writer, const std::vector<CardInfo> &cards) {
            writer.StartArray();
            for (const CardInfo &card: cards) {
                writer.StartObject();
                writer.Key("id");
                writeString(writer, card.id);
                writer.Key("filename");
                writeString(writer, card.id + std::string(kExtension));
                writer.Key("slots");
                writer.StartArray();
                for (size_t i = 0; i < card.slots.size(); i++)
                    writeSlot(writer, i, card.slots[i]);
                writer.EndArray();
                writer.EndObject();
            }
            writer.EndArray();
        }

        bool setActiveSave(const std::string &id) {
            if (phase() != Phase::Boot)
                return false;
            if (Config::paths.active_save.value != id) {
                Config::paths.active_save.value = id;
                Config::WriteConfig();
            }
            return true;
        }

        std::string activeCardId() {
            const std::string stem = stripExtension(Config::paths.active_save.value);
            return stem.empty() ? std::string(kDefaultCardId) : stem;
        }

        bool readCardSlot(int slot) {
            mDoMemCd_Load();
            if (mDoMemCd_LoadSync(sCardBuffer.data(), static_cast<u32>(sCardBuffer.size()), 0) != 1)
                return false;
            u8 *data = sCardBuffer.data() + slot * SAVEDATA_SIZE;
            if (!mDoMemCdRWm_TestCheckSumGameData(data))
                return false;
            return reinterpret_cast<dSv_save_c *>(data)->getPlayer().getPlayerInfo().getPlayerName()[0] != 0;
        }

        void startCardSlot(int slot) {
            JKRExpHeap *msgHeap = dComIfGp_getMsgExpHeap();
            dMsgObject_c *msgObject = dComIfGp_getMsgObjectClass();
            dComIfGs_init();
            dComIfGp_itemDataInit();
            dComIfGp_setMsgExpHeap(msgHeap);
            dComIfGp_setMsgObjectClass(msgObject);
            dComIfGs_setNewFile(0);
            dComIfGs_setNoFile(0);

            dComIfGs_setCardToMemory(sCardBuffer.data(), slot);
            dComIfGs_setDataNum(static_cast<u8>(slot));

            dComIfGs_setSaveTotalTime(dComIfGs_getTotalTime());
            dComIfGs_setSaveStartTime(OSGetTime());
            mDoAud_bgmStop(45);
            for (u8 rupee: kRupeeItems)
                dComIfGs_offItemFirstBit(rupee);

            dComIfGs_gameStart();
            dComIfGp_offEnableNextStage();
            dKy_clear_game_init();
            dComIfGs_resetDan();
            dComIfGs_setRestartRoomParam(0);
        }

        bool isReady(const std::future<std::vector<CardInfo>> &scan) {
            return scan.valid() && scan.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
        }

        void publish(std::vector<CardInfo> cards) {
            rapidjson::StringBuffer buffer;
            JsonWriter writer(buffer);
            sCards = std::move(cards);
            writeFiles(writer, sCards);
            sListJson = buffer.GetString();
        }
    } // namespace

    void rescan() {
        if (sNewestScan.valid() || sScan.valid())
            return;
        sNewestScan = std::async(std::launch::async, readNewestCard);
        sScan = std::async(std::launch::async, readCards);
    }

    bool finishScan() {
        if (isReady(sNewestScan)) {
            std::vector<CardInfo> newest = sNewestScan.get();
            if (sScan.valid()) {
                publish(std::move(newest));
                return true;
            }
        }
        if (isReady(sScan)) {
            publish(sScan.get());
            return true;
        }
        return false;
    }

    std::string listJson() {
        return sListJson.value_or("null");
    }

    bool hasAny() {
        for (const CardInfo &card: readCards()) {
            for (const SlotInfo &slot: card.slots) {
                if (slot.used)
                    return true;
            }
        }
        return false;
    }

    bool requestContinue() {
        if (phase() != Phase::Boot)
            return false;
        const std::vector<CardInfo> cards = sListJson ? sCards : readNewestCard();
        const CardInfo *newestCard = nullptr;
        size_t newestSlot = 0;
        for (const CardInfo &card: cards) {
            for (size_t i = 0; i < card.slots.size(); i++) {
                if (card.slots[i].used && (!newestCard || card.slots[i].lastPlayed > newestCard->slots[newestSlot].lastPlayed)) {
                    newestCard = &card;
                    newestSlot = i;
                }
            }
        }
        if (!newestCard || !setActiveSave(newestCard->id))
            return false;
        sPendingLoad = {.active = true, .slot = static_cast<int>(newestSlot)};
        return true;
    }

    bool requestLoad(std::string_view id, int slot) {
        if (phase() != Phase::Boot || slot < 0 || slot >= static_cast<int>(kSlotCount))
            return false;
        const std::string stem = stripExtension(id);
        if (!isValidId(stem))
            return false;
        const std::optional<CardInfo> card = readCard(cardPath(stem));
        if (!card || !card->slots[slot].used || !setActiveSave(stem))
            return false;
        sPendingLoad = {.active = true, .slot = slot};
        return true;
    }

    void cancelPendingLoad() {
        sPendingLoad = {};
    }

    bool hasPendingLoad() {
        return sPendingLoad.active || sPendingLoad.requested;
    }

    void tickPendingLoad() {
        if (!sPendingLoad.active || phase() != Phase::Game || mDoRst::isReset() || fopOvlpM_IsPeek())
            return;
        base_process_class *opening = fpcM_SearchByName(fpcNm_OPENING_SCENE_e);
        if (!opening || fpcM_IsCreating(fpcM_GetID(opening)))
            return;
        scene_class *scene = fopScnM_SearchByID(fpcM_GetID(opening));
        if (scene)
            startPendingLoad(scene);
    }

    bool startPendingLoad(scene_class *scene) {
        if (sPendingLoad.requested)
            return true;
        if (!sPendingLoad.active || !scene || phase() != Phase::Game || mDoRst::isReset())
            return false;
        const int slot = sPendingLoad.slot;
        if (!readCardSlot(slot)) {
            LOG_WARN("save load: slot {} of {} is unreadable, staying on the title screen", slot, activeCardId());
            sPendingLoad = {};
            return false;
        }
        if (!fopScnM_ChangeReq(scene, fpcNm_PLAY_SCENE_e, 0, 5))
            return false;
        sPendingLoad = {.requested = true, .slot = slot};
        return true;
    }

    void applyPendingLoad() {
        if (!sPendingLoad.requested)
            return;
        startCardSlot(sPendingLoad.slot);
        sPendingLoad = {};
    }

    bool deleteFile(std::string_view id) {
        const std::string stem = stripExtension(id);
        if (!isValidId(stem))
            return false;
        if (phase() != Phase::Boot && stem == stripExtension(Config::paths.active_save.value))
            return false;
        std::error_code ec;
        const fs::path path = cardPath(stem);
        if (!fs::is_regular_file(path, ec))
            return false;
        return fs::remove(path, ec);
    }
} // namespace cr::ui::saves
