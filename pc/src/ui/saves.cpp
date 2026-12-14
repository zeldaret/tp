#include "cr/ui/saves.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/ui/collect_model.hpp"
#include "cr/ui/session.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "d/d_com_inf_game.h"
#include "d/d_kankyo.h"
#include "d/d_meter2_info.h"
#include "f_op/f_op_overlap_mng.h"
#include "f_op/f_op_scene_mng.h"
#include "f_pc/f_pc_manager.h"
#include "f_pc/f_pc_name.h"
#include "m_Do/m_Do_MemCard.h"
#include "m_Do/m_Do_MemCardRWmng.h"
#include "m_Do/m_Do_Reset.h"
#include "m_Do/m_Do_audio.h"
#include "rainfall/mem/card.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <future>
#include <optional>
#include <vector>

namespace cr::ui::saves {
    namespace {
        namespace fs = std::filesystem;

        using Json = nlohmann::json;

        constexpr std::string_view kExtension = ".gci";
        constexpr std::string_view kDefaultCardId = "gczelda2";
        constexpr int kCardChannel = 0;
        constexpr int kMaxCardNumber = 999;
        constexpr size_t kNameLength = 16;
        constexpr size_t kMaxNameChars = 8;
        constexpr size_t kMaxCardIdChars = 24;
        constexpr size_t kStageNameLength = 8;
        constexpr u8 kFusedShadowCount = 3;
        constexpr u8 kMirrorShardCount = 4;
        constexpr int kEquipSlots[] = {COLLECT_CLOTHING, COLLECT_SWORD, COLLECT_SHIELD};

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

        constexpr std::string_view kReservedCardIds[] = {
            "CON",  "PRN",  "AUX",  "NUL",  "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7",
            "COM8", "COM9", "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9",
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
            std::array<SlotInfo, SAVEDATA_NUM> slots;
        };

        struct PendingLoad {
            bool active = false;
            bool requested = false;
            int slot = 0;
            bool fresh = false;
            FreshNames names;
        };

        PendingLoad sPendingLoad;
        std::future<std::vector<CardInfo>> sNewestScan;
        std::future<std::vector<CardInfo>> sScan;
        std::optional<std::string> sListJson;
        std::vector<CardInfo> sCards;
        std::array<u8, SAVEFILE_SIZE> sCardBuffer = {};
        std::string sLastError;

        fs::path saveFolder() {
            return Paths::UserDirFolder(Config::paths.save_folder.value);
        }

        bool fail(std::string message) {
            LOG_WARN("save start refused: {}", message);
            sLastError = std::move(message);
            return false;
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

        int countFusedShadows(const dSv_player_collect_c &collect) {
            int count = 0;
            for (u8 piece = 0; piece < kFusedShadowCount; piece++)
                count += collect.isCollectCrystal(piece) ? 1 : 0;
            return count;
        }

        int countMirrorShards(const dSv_player_collect_c &collect) {
            int count = 0;
            for (u8 piece = 0; piece < kMirrorShardCount; piece++)
                count += collect.isCollectMirror(piece) ? 1 : 0;
            return count;
        }

        std::optional<std::string_view> gearKey(u8 item) {
            for (const GearItem &gear: kGearItems) {
                if (gear.item == item)
                    return gear.key;
            }
            return std::nullopt;
        }

        std::string latin1ToUtf8(const char *text, size_t maxLength) {
            std::string out;
            for (size_t index = 0; index < maxLength && text[index] != 0; index++) {
                const uint8_t character = static_cast<uint8_t>(text[index]);
                if (character < 0x20)
                    continue;
                if (character < 0x80) {
                    out += static_cast<char>(character);
                } else {
                    out += static_cast<char>(0xC0 | (character >> 6));
                    out += static_cast<char>(0x80 | (character & 0x3F));
                }
            }
            return out;
        }

        std::optional<std::string_view> stageLabel(const char *name) {
            const std::string_view stage(name, strnlen(name, kStageNameLength));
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

        int64_t slotUnixSeconds(OSTime dateIpl, int64_t fileSeconds) {
            const int64_t seconds = dateIpl / OS_TIMER_CLOCK;
            if (seconds > kUnix2000Seconds)
                return seconds;
            if (seconds > kGcEpochMinSeconds)
                return seconds + kUnix2000Seconds;
            return fileSeconds;
        }

        SlotInfo readSlot(u8 *data, int64_t fileSeconds) {
            SlotInfo info;
            dSv_player_c &player = reinterpret_cast<dSv_save_c *>(data)->getPlayer();
            const char *playerName = player.getPlayerInfo().getPlayerName();
            if (!mDoMemCdRWm_TestCheckSumGameData(data) || playerName[0] == 0)
                return info;

            const dSv_player_status_a_c &status = player.getPlayerStatusA();
            const dSv_player_collect_c &collect = player.getCollect();
            info.used = true;
            info.name = latin1ToUtf8(playerName, kNameLength);
            info.horseName = latin1ToUtf8(player.getPlayerInfo().getHorseName(), kNameLength);
            info.location = stageLabel(player.getPlayerReturnPlace().getName());
            info.rupees = status.getRupee();
            info.hearts = status.getMaxLife() / 5;
            info.heartPieces = status.getMaxLife() % 5;
            info.fusedShadows = countFusedShadows(collect);
            info.mirrorShards = countMirrorShards(collect);
            info.poeSouls = collect.getPohNum();
            for (const GearItem &gear: kGearItems) {
                if (player.getGetItem().isFirstBit(gear.item))
                    info.gear.push_back(gear.key);
            }
            info.model = collectModel::selectionForSlot(data);
            for (int equipSlot: kEquipSlots) {
                if (std::optional<std::string_view> key = gearKey(status.getSelectEquip(equipSlot)))
                    info.equipped.push_back(*key);
            }
            const OSTime totalTicks = std::max<OSTime>(0, player.getPlayerInfo().getTotalTime());
            info.hours = std::round(OSTicksToSeconds(totalTicks) / 3600.0 * 100.0) / 100.0;
            info.savedTicks = player.getPlayerStatusB().getDateIpl();
            info.lastPlayed = slotUnixSeconds(info.savedTicks, fileSeconds);
            return info;
        }

        std::optional<CardInfo> readCard(const std::string &id) {
            rainfall::card::File file;
            const std::string fileName = id + std::string(kExtension);
            if (rainfall::card::GetBackend().open(kCardChannel, fileName, file) != rainfall::card::Result::Ok ||
                file.data.size() < CARD_FILE_SIZE)
                return std::nullopt;

            std::array<u8, SAVEFILE_SIZE> saves = {};
            mDoMemCdRWm_RestoreImage(file.data.data(), saves.data());
            const int64_t fileSeconds = fileUnixSeconds(cardPath(id));

            CardInfo card;
            card.id = id;
            for (size_t index = 0; index < card.slots.size(); index++)
                card.slots[index] = readSlot(saves.data() + index * SAVEDATA_SIZE, fileSeconds);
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
                if (std::optional<CardInfo> card = readCard(fromUtf8Path(newest->path().stem())))
                    cards.push_back(std::move(*card));
            }
            return cards;
        }

        std::vector<CardInfo> readCards() {
            std::vector<CardInfo> cards;
            for (const fs::directory_entry &entry: cardEntries()) {
                if (std::optional<CardInfo> card = readCard(fromUtf8Path(entry.path().stem())))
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

        Json optionalText(bool present, const std::string &value) {
            return present ? Json(value) : Json(nullptr);
        }

        Json slotJson(size_t index, const SlotInfo &slot) {
            Json model = nullptr;
            if (slot.used && slot.model) {
                model = {
                    {"model", slot.model->kind == collectModel::Kind::Mirror ? "mirror" : "fusedShadow"},
                    {"pieces", slot.model->pieces},
                };
            }

            return {
                {"index", index},
                {"empty", !slot.used},
                {"name", optionalText(slot.used, slot.name)},
                {"horseName", optionalText(slot.used, slot.horseName)},
                {"location", slot.used && slot.location ? Json(*slot.location) : Json(nullptr)},
                {"hours", slot.used ? slot.hours : 0.0},
                {"rupees", slot.used ? slot.rupees : 0},
                {"hearts", slot.used ? slot.hearts : 0},
                {"heartPieces", slot.heartPieces},
                {"fusedShadows", slot.fusedShadows},
                {"mirrorShards", slot.mirrorShards},
                {"poeSouls", slot.poeSouls},
                {"gear", slot.gear},
                {"equipped", slot.equipped},
                {"collectModel", model},
                {"lastPlayedISO", slot.used && slot.lastPlayed > 0 ? Json(isoUtc(slot.lastPlayed)) : Json(nullptr)},
            };
        }

        Json filesJson(const std::vector<CardInfo> &cards) {
            Json files = Json::array();
            for (const CardInfo &card: cards) {
                Json slots = Json::array();
                for (size_t index = 0; index < card.slots.size(); index++)
                    slots.push_back(slotJson(index, card.slots[index]));
                files.push_back({{"id", card.id}, {"filename", card.id + std::string(kExtension)}, {"slots", std::move(slots)}});
            }
            return files;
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

        bool cardExists(std::string_view id) {
            std::error_code ec;
            return fs::exists(cardPath(id), ec);
        }

        std::optional<int> firstFreeSlot(const std::string &id) {
            if (!cardExists(id))
                return 0;
            const std::optional<CardInfo> card = readCard(id);
            if (!card)
                return std::nullopt;
            for (int slot = 0; slot < SAVEDATA_NUM; slot++) {
                if (!card->slots[slot].used)
                    return slot;
            }
            return std::nullopt;
        }

        std::optional<std::string> unusedCardId() {
            if (!cardExists(kDefaultCardId))
                return std::string(kDefaultCardId);
            for (int number = 2; number <= kMaxCardNumber; number++) {
                std::string id = std::string(kDefaultCardId) + "_" + std::to_string(number);
                if (!cardExists(id))
                    return id;
            }
            return std::nullopt;
        }

        bool isSaveFolderWritable() {
            std::error_code ec;
            const fs::path folder = saveFolder();
            fs::create_directories(folder, ec);
            return !ec && Paths::IsDirectoryWritable(folder);
        }

        bool startFresh(const std::string &id, int slot, const FreshNames &names) {
            if (!isSaveFolderWritable())
                return fail("The saves folder cannot be written to");
            if (!setActiveSave(id))
                return fail("A game is already running");
            sPendingLoad = {.active = true, .slot = slot, .fresh = true, .names = names};
            return true;
        }

        bool startFreshCard(const FreshNames &names) {
            const std::optional<std::string> id = unusedCardId();
            if (!id)
                return fail("There is no free save file name left");
            return startFresh(*id, 0, names);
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

        // d_file_select.cpp::dFile_select_c::_create
        // keeps the msg heap + object
        void nameSceneCreate() {
            JKRExpHeap *msgHeap = dComIfGp_getMsgExpHeap();
            dMsgObject_c *msgObject = dComIfGp_getMsgObjectClass();
            dComIfGs_init();
            dComIfGp_itemDataInit();
            dComIfGp_setMsgExpHeap(msgHeap);
            dComIfGp_setMsgObjectClass(msgObject);
            dComIfGs_setNewFile(0);
            dComIfGs_setNoFile(0);
        }

        // d_file_select.cpp::dFile_select_c::menuSelectStart
        void menuSelectStart(int slot) {
            dComIfGs_setCardToMemory(sCardBuffer.data(), slot);
            dComIfGs_setDataNum(static_cast<u8>(slot));
        }

        // d_s_name.cpp::dScnName_c::brightCheck
        void brightCheckEnd() {
            dComIfGs_setSaveTotalTime(dComIfGs_getTotalTime());
            dComIfGs_setSaveStartTime(OSGetTime());
            mDoAud_bgmStop(45);
            for (u8 rupee: kRupeeItems)
                dComIfGs_offItemFirstBit(rupee);
        }

        // d_s_name.cpp::dScnName_c::changeGameScene
        // scene change hypermechanics
        void changeGameScene() {
            dComIfGs_gameStart();
            dComIfGp_offEnableNextStage();
            dKy_clear_game_init();
            dComIfGs_resetDan();
            dComIfGs_setRestartRoomParam(0);
        }

        void startCardSlot(int slot) {
            nameSceneCreate();
            menuSelectStart(slot);
            brightCheckEnd();
            changeGameScene();
        }

        bool isNameCharacter(char character) {
            return (character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z') ||
                   (character >= '0' && character <= '9') || character == ' ' || character == ',' || character == '.';
        }

        std::string trimSpaces(const std::string &text) {
            const size_t first = text.find_first_not_of(' ');
            if (first == std::string::npos)
                return {};
            return text.substr(first, text.find_last_not_of(' ') - first + 1);
        }

        std::string cleanName(std::string_view name) {
            std::string kept;
            for (char character: name) {
                if (isNameCharacter(character))
                    kept.push_back(character);
            }
            std::string clean = trimSpaces(kept);
            if (clean.size() > kMaxNameChars)
                clean = trimSpaces(clean.substr(0, kMaxNameChars));
            return clean;
        }

        bool isCardIdCharacter(char character) {
            return isNameCharacter(character) || character == '_' || character == '-';
        }

        std::string upperCased(std::string_view text) {
            std::string upper(text);
            for (char &character: upper) {
                if (character >= 'a' && character <= 'z')
                    character = static_cast<char>(character - 32);
            }
            return upper;
        }

        bool isReservedCardId(std::string_view id) {
            const std::string device = upperCased(trimSpaces(std::string(id.substr(0, id.find('.')))));
            return std::find(std::begin(kReservedCardIds), std::end(kReservedCardIds), device) != std::end(kReservedCardIds);
        }

        bool isCardIdTaken(std::string_view id) {
            if (cardExists(id))
                return true;
            const std::string wanted = upperCased(id);
            for (const fs::directory_entry &entry: cardEntries()) {
                if (upperCased(fromUtf8Path(entry.path().stem())) == wanted)
                    return true;
            }
            return false;
        }

        std::optional<std::string> cardIdProblem(std::string_view id) {
            if (id.empty())
                return "The save file needs a name";
            if (id.size() > kMaxCardIdChars)
                return "That save file name is too long";
            if (!std::all_of(id.begin(), id.end(), isCardIdCharacter))
                return "That save file name has characters that cannot be used";
            if (id.front() == '.' || id.back() == '.' || isReservedCardId(id))
                return "That save file name cannot be used";
            if (isCardIdTaken(id))
                return "A save file with that name already exists";
            return std::nullopt;
        }

        void applyName(std::string_view chosen, u32 messageId, const char *fallback, void (*apply)(const char *)) {
            const std::string clean = cleanName(chosen);
            if (!clean.empty()) {
                apply(clean.c_str());
                return;
            }
            char name[32] = {};
            dMeter2Info_getString(messageId, name, nullptr);
            apply(name[0] != 0 ? name : fallback);
        }

        void startFreshSlot(int slot, const FreshNames &names) {
            nameSceneCreate();
            applyName(names.player, 0x382, "Link", [](const char *name) { dComIfGs_setPlayerName(name); });
            applyName(names.horse, 899, "Epona", [](const char *name) { dComIfGs_setHorseName(name); });
            dComIfGs_setDataNum(static_cast<u8>(slot));
            brightCheckEnd();
            changeGameScene();
            dComIfGp_setNextStage("F_SP108", 21, 1, 13);
        }

        bool isReady(const std::future<std::vector<CardInfo>> &scan) {
            return scan.valid() && scan.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
        }

        void publish(std::vector<CardInfo> cards) {
            sCards = std::move(cards);
            sListJson = filesJson(sCards).dump(-1, ' ', false, Json::error_handler_t::replace);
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
        if (phase() != Phase::Boot)
            return fail("A game is already running");
        const std::string stem = stripExtension(id);
        if (slot < 0 || slot >= SAVEDATA_NUM || !isValidId(stem))
            return fail("That quest log does not exist");
        const std::optional<CardInfo> card = readCard(stem);
        if (!card)
            return fail("That save file cannot be read");
        if (!card->slots[slot].used)
            return fail("That quest log is empty");
        if (!setActiveSave(stem))
            return fail("A game is already running");
        sPendingLoad = {.active = true, .slot = slot};
        return true;
    }

    bool requestNew(const FreshNames &names) {
        if (phase() != Phase::Boot)
            return fail("A game is already running");
        const std::string id = activeCardId();
        if (const std::optional<int> slot = firstFreeSlot(id))
            return startFresh(id, *slot, names);
        return startFreshCard(names);
    }

    bool requestNewInSlot(std::string_view id, int slot, const FreshNames &names) {
        if (phase() != Phase::Boot)
            return fail("A game is already running");
        const std::string stem = stripExtension(id);
        if (slot < 0 || slot >= SAVEDATA_NUM || !isValidId(stem))
            return fail("That quest log does not exist");
        if (cardExists(stem)) {
            const std::optional<CardInfo> card = readCard(stem);
            if (!card)
                return fail("That save file cannot be read");
            if (card->slots[slot].used)
                return fail("That quest log is already in use");
        }
        return startFresh(stem, slot, names);
    }

    bool requestNewCard(const FreshNames &names, std::string_view fileName) {
        if (phase() != Phase::Boot)
            return fail("A game is already running");
        const std::string id = stripExtension(trimSpaces(std::string(fileName)));
        if (id.empty())
            return startFreshCard(names);
        if (std::optional<std::string> problem = cardIdProblem(id))
            return fail(std::move(*problem));
        return startFresh(id, 0, names);
    }

    std::string lastError() {
        return sLastError;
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
        const bool fresh = sPendingLoad.fresh;
        if (!fresh && !readCardSlot(slot)) {
            LOG_WARN("save load: slot {} of {} is unreadable, staying on the title screen", slot, activeCardId());
            sPendingLoad = {};
            return false;
        }
        if (!fopScnM_ChangeReq(scene, fpcNm_PLAY_SCENE_e, 0, 5))
            return false;
        sPendingLoad.active = false;
        sPendingLoad.requested = true;
        return true;
    }

    void applyPendingLoad() {
        if (!sPendingLoad.requested)
            return;
        if (sPendingLoad.fresh)
            startFreshSlot(sPendingLoad.slot, sPendingLoad.names);
        else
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
