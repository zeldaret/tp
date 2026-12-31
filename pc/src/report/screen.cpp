#include "cr/report/screen.hpp"

#include "cr/ui/game_textures.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "rainfall/render/rf/renderer.h"

#include <atomic>
#include <future>
#include <mutex>
#include <utility>

namespace cr::report::screen {
    namespace {
        constexpr int maxWidth = 1920;

        std::mutex imageMutex;
        std::vector<std::uint8_t> image;
        std::atomic<int> changes{0};
        std::atomic<int> captures{0};
        std::atomic<bool> changed{false};
        std::future<void> encoder;

        void replaceImage(std::vector<std::uint8_t> bytes) {
            {
                std::lock_guard lock(imageMutex);
                image = std::move(bytes);
            }
            changed = true;
            ++changes;
        }

        void encode(int capture, const ui::gameTextures::Image &frame) {
            ui::gameTextures::Image smaller = ui::gameTextures::shrink(frame, maxWidth);
            for (std::size_t index = 3; index < smaller.rgba.size(); index += 4)
                smaller.rgba[index] = 0xFF;
            std::vector<std::uint8_t> bytes = ui::gameTextures::encodePng(smaller);
            if (capture == captures)
                replaceImage(std::move(bytes));
        }

        void onCaptured(const unsigned char *rgba, int width, int height, void *) {
            if (!rgba || width <= 0 || height <= 0)
                return;
            const std::size_t size = static_cast<std::size_t>(width) * height * 4;
            ui::gameTextures::Image frame{width, height, std::vector<std::uint8_t>(rgba, rgba + size)};
            encoder = std::async(std::launch::async, [capture = captures.load(), frame = std::move(frame)] { encode(capture, frame); });
        }
    }

    void capture() {
        ++captures;
        replaceImage({});
        if (!rainfall::renderer::requestScreenshot(&onCaptured, nullptr))
            LOG_WARN("no picture for a bug report: the renderer is busy or cannot capture");
    }

    std::vector<std::uint8_t> png() {
        std::lock_guard lock(imageMutex);
        return image;
    }

    int revision() {
        return changes;
    }

    bool takeChanged() {
        return changed.exchange(false);
    }
}
