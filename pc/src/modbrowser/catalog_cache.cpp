#include "cr/modbrowser/catalog_cache.hpp"

#include <chrono>
#include <map>
#include <mutex>

namespace cr::modbrowser::cache {
    namespace {
        using Clock = std::chrono::steady_clock;

        constexpr auto freshFor = std::chrono::seconds(30);
        constexpr auto keptFor = std::chrono::minutes(5);

        template<typename T>
        struct Entry {
            T value;
            Clock::time_point stored;
        };

        std::mutex cacheMutex;
        std::map<std::string, Entry<Page>> pages;
        std::map<std::string, Entry<ModDetail>> mods;

        std::string queryKey(const Query &query) {
            std::string key = query.text + '\n' + query.category + '\n' + query.sort + '\n' + std::to_string(query.page) + '\n' +
                              std::to_string(query.perPage) + '\n' + (query.official ? "1" : "0");
            for (const std::string &label: query.labels)
                key += '\n' + label;
            return key;
        }

        template<typename T>
        const Entry<T> *lookUp(std::map<std::string, Entry<T>> &entries, const std::string &key) {
            const auto found = entries.find(key);
            if (found == entries.end())
                return nullptr;
            if (Clock::now() - found->second.stored > keptFor) {
                entries.erase(found);
                return nullptr;
            }
            return &found->second;
        }

        bool isFresh(Clock::time_point stored) {
            return Clock::now() - stored < freshFor;
        }
    }

    std::optional<CachedPage> page(const Query &query) {
        std::lock_guard lock(cacheMutex);
        const Entry<Page> *entry = lookUp(pages, queryKey(query));
        if (!entry)
            return std::nullopt;
        return CachedPage{entry->value, isFresh(entry->stored)};
    }

    void storePage(const Query &query, const Page &page) {
        std::lock_guard lock(cacheMutex);
        pages[queryKey(query)] = {page, Clock::now()};
    }

    std::optional<CachedMod> mod(const std::string &slug) {
        std::lock_guard lock(cacheMutex);
        const Entry<ModDetail> *entry = lookUp(mods, slug);
        if (!entry)
            return std::nullopt;
        return CachedMod{entry->value, isFresh(entry->stored)};
    }

    void storeMod(const std::string &slug, const ModDetail &mod) {
        std::lock_guard lock(cacheMutex);
        mods[slug] = {mod, Clock::now()};
    }
}
