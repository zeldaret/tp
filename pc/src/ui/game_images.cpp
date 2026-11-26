#include "cr/ui/game_images.hpp"

#include "JSystem/JKernel/JKRExpHeap.h"
#include "cr/ui/item_icons.hpp"
#include "cr/ui/layout_images.hpp"
#include "m_Do/m_Do_ext.h"

#include <mutex>
#include <set>
#include <unordered_map>
#include <utility>

namespace cr::ui::gameImages {
    namespace {
        constexpr std::string_view kSuffix = ".png";

        struct Producer {
            std::string_view prefix;
            std::vector<BuiltImage> (*build)(JKRHeap *heap, const std::vector<std::string> &names);
        };

        constexpr Producer kProducers[] = {
            {layoutImages::kPrefix, layoutImages::build},
            {itemIcons::kPrefix, itemIcons::build},
        };

        std::mutex mutex;
        std::unordered_map<std::string, std::vector<std::uint8_t>> images;
        std::set<std::string> pending;
        std::vector<std::string> finished;

        const Producer *producerFor(std::string_view path) {
            if (!path.ends_with(kSuffix))
                return nullptr;
            for (const Producer &producer: kProducers) {
                if (path.starts_with(producer.prefix))
                    return &producer;
            }
            return nullptr;
        }

        std::string nameOf(const Producer &producer, std::string_view path) {
            path.remove_prefix(producer.prefix.size());
            path.remove_suffix(kSuffix.size());
            return std::string(path);
        }

        std::string pathOf(const Producer &producer, const std::string &name) {
            return std::string(producer.prefix) + name + std::string(kSuffix);
        }

        std::vector<std::string> namesFor(const Producer &producer, const std::set<std::string> &paths) {
            std::vector<std::string> names;
            for (const std::string &path: paths) {
                if (producerFor(path) == &producer)
                    names.push_back(nameOf(producer, path));
            }
            return names;
        }

        void store(const Producer &producer, const std::vector<std::string> &names, std::vector<BuiltImage> built) {
            std::lock_guard lock(mutex);
            for (const std::string &name: names) {
                std::string path = pathOf(producer, name);
                images.try_emplace(path);
                finished.push_back(std::move(path));
            }
            for (BuiltImage &image: built)
                images[pathOf(producer, image.name)] = std::move(image.png);
        }
    }

    bool handles(std::string_view path) {
        return producerFor(path) != nullptr;
    }

    bool read(std::string_view path, std::vector<std::uint8_t> &png) {
        if (!handles(path))
            return false;

        std::lock_guard lock(mutex);
        const auto cached = images.find(std::string(path));
        if (cached == images.end()) {
            pending.emplace(path);
            return false;
        }

        if (cached->second.empty())
            return false;

        png = cached->second;
        return true;
    }

    bool buildPending() {
        JKRHeap *heap = mDoExt_getArchiveHeap();
        if (!heap)
            return false;

        std::set<std::string> paths;
        {
            std::lock_guard lock(mutex);
            paths.swap(pending);
        }
        if (paths.empty())
            return false;

        JKRHeap *previous = JKRHeap::getCurrentHeap();
        heap->becomeCurrentHeap();
        for (const Producer &producer: kProducers) {
            const std::vector<std::string> names = namesFor(producer, paths);
            if (!names.empty())
                store(producer, names, producer.build(heap, names));
        }
        JKRHeap::setCurrentHeap(previous);
        return true;
    }

    std::vector<std::string> takeFinished() {
        std::lock_guard lock(mutex);
        return std::exchange(finished, {});
    }
}
