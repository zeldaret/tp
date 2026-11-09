#include "cr/ui/layout_images.hpp"

#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "cr/ui/game_textures.hpp"
#include "m_Do/m_Do_ext.h"

#include <algorithm>
#include <cmath>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>

namespace cr::ui::layoutImages {
    namespace {
        constexpr float kScale = 2.0f;
        constexpr u32 kScreenFlags = 0x20000;
        constexpr int kPictureType = 18;

        struct Request {
            std::string archive;
            std::string screen;
            std::string pane;
        };

        struct Color {
            float r = 0.0f;
            float g = 0.0f;
            float b = 0.0f;
            float a = 0.0f;
        };

        struct Point {
            float x = 0.0f;
            float y = 0.0f;
        };

        struct Piece {
            float left = 0.0f;
            float top = 0.0f;
            float width = 0.0f;
            float height = 0.0f;
            Point texCoords[4];
            Color black;
            Color white;
            const gameTextures::Image *texture = nullptr;
        };

        struct Canvas {
            float left = 0.0f;
            float top = 0.0f;
            int width = 0;
            int height = 0;
            std::vector<Color> pixels;
        };

        struct PictureFields : J2DPicture {
            static const JGeometry::TVec2<s16> *texCoords(const J2DPicture &picture) {
                return picture.*(&PictureFields::field_0x10a);
            }
        };

        using TextureCache = std::unordered_map<const ResTIMG *, gameTextures::Image>;

        std::mutex mutex;
        std::unordered_map<std::string, std::vector<std::uint8_t>> images;
        std::set<std::string> pending;
        std::vector<std::string> finished;

        std::optional<Request> parseRequest(std::string_view path) {
            if (!path.starts_with(kPrefix) || !path.ends_with(".png"))
                return std::nullopt;

            path.remove_prefix(kPrefix.size());
            path.remove_suffix(std::string_view(".png").size());

            const size_t first = path.find('/');
            const size_t last = path.rfind('/');
            if (first == std::string_view::npos || first == last)
                return std::nullopt;

            Request request{
                std::string(path.substr(0, first)),
                std::string(path.substr(first + 1, last - first - 1)),
                std::string(path.substr(last + 1)),
            };
            if (request.pane.empty() || request.pane.size() > 8)
                return std::nullopt;
            return request;
        }

        u64 paneTag(std::string_view name) {
            u64 tag = 0;
            for (const char character: name)
                tag = tag << 8 | static_cast<u8>(character);
            return tag;
        }

        Color toColor(const GXColor &color) {
            return {color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f};
        }

        Color mix(const Color &from, const Color &to, float amount) {
            return {
                from.r + (to.r - from.r) * amount,
                from.g + (to.g - from.g) * amount,
                from.b + (to.b - from.b) * amount,
                from.a + (to.a - from.a) * amount,
            };
        }

        Point mix(const Point &from, const Point &to, float amount) {
            return {from.x + (to.x - from.x) * amount, from.y + (to.y - from.y) * amount};
        }

        Color texel(const gameTextures::Image &image, int x, int y) {
            const size_t index = (static_cast<size_t>(std::clamp(y, 0, image.height - 1)) * image.width +
                                  std::clamp(x, 0, image.width - 1)) * 4;
            return toColor(GXColor{image.rgba[index], image.rgba[index + 1], image.rgba[index + 2], image.rgba[index + 3]});
        }

        Color sample(const gameTextures::Image &image, Point uv) {
            const float x = uv.x * image.width - 0.5f;
            const float y = uv.y * image.height - 0.5f;
            const int left = static_cast<int>(std::floor(x));
            const int top = static_cast<int>(std::floor(y));
            const Color upper = mix(texel(image, left, top), texel(image, left + 1, top), x - left);
            const Color lower = mix(texel(image, left, top + 1), texel(image, left + 1, top + 1), x - left);
            return mix(upper, lower, y - top);
        }

        const gameTextures::Image *loadTexture(const J2DPicture &picture, TextureCache &cache) {
            const JUTTexture *texture = picture.getTexture(0);
            if (!texture || !texture->getTexInfo())
                return nullptr;

            const ResTIMG *info = texture->getTexInfo();
            auto entry = cache.find(info);
            if (entry == cache.end())
                entry = cache.emplace(info, gameTextures::decode(info)).first;
            return entry->second.rgba.empty() ? nullptr : &entry->second;
        }

        std::optional<Piece> readPiece(J2DPicture &picture, float originX, float originY, TextureCache &cache) {
            const gameTextures::Image *texture = loadTexture(picture, cache);
            if (!texture)
                return std::nullopt;

            const JGeometry::TBox2<f32> &bounds = picture.getBounds();
            Piece piece;
            piece.left = originX + bounds.i.x;
            piece.top = originY + bounds.i.y;
            piece.width = bounds.f.x - bounds.i.x;
            piece.height = bounds.f.y - bounds.i.y;
            piece.black = toColor(picture.getBlack());
            piece.white = toColor(picture.getWhite());
            piece.texture = texture;

            const JGeometry::TVec2<s16> *texCoords = PictureFields::texCoords(picture);
            for (int corner = 0; corner < 4; corner++)
                piece.texCoords[corner] = {texCoords[corner].x / 256.0f, texCoords[corner].y / 256.0f};
            return piece;
        }

        void collectPieces(J2DPane &pane, float originX, float originY, TextureCache &cache, std::vector<Piece> &pieces) {
            const float x = originX + pane.getTranslateX();
            const float y = originY + pane.getTranslateY();

            if (pane.getTypeID() == kPictureType) {
                if (std::optional<Piece> piece = readPiece(static_cast<J2DPicture &>(pane), x, y, cache))
                    pieces.push_back(*piece);
            }

            for (J2DPane *child = pane.getFirstChildPane(); child; child = child->getNextChildPane()) {
                if (child->isVisible())
                    collectPieces(*child, x, y, cache, pieces);
            }
        }

        Canvas makeCanvas(const std::vector<Piece> &pieces) {
            float left = pieces.front().left;
            float top = pieces.front().top;
            float right = left;
            float bottom = top;
            for (const Piece &piece: pieces) {
                left = std::min(left, piece.left);
                top = std::min(top, piece.top);
                right = std::max(right, piece.left + piece.width);
                bottom = std::max(bottom, piece.top + piece.height);
            }

            Canvas canvas{left, top};
            canvas.width = static_cast<int>(std::ceil((right - left) * kScale));
            canvas.height = static_cast<int>(std::ceil((bottom - top) * kScale));
            canvas.pixels.resize(static_cast<size_t>(canvas.width) * canvas.height);
            return canvas;
        }

        Point texCoordAt(const Piece &piece, float across, float down) {
            return mix(mix(piece.texCoords[0], piece.texCoords[1], across), mix(piece.texCoords[2], piece.texCoords[3], across), down);
        }

        Color tint(const Piece &piece, const Color &shade) {
            return {
                piece.black.r + (piece.white.r - piece.black.r) * shade.r,
                piece.black.g + (piece.white.g - piece.black.g) * shade.g,
                piece.black.b + (piece.white.b - piece.black.b) * shade.b,
                piece.black.a + (piece.white.a - piece.black.a) * shade.a,
            };
        }

        void blend(Color &target, const Color &source) {
            const float alpha = std::clamp(source.a, 0.0f, 1.0f);
            target.r = source.r * alpha + target.r * (1.0f - alpha);
            target.g = source.g * alpha + target.g * (1.0f - alpha);
            target.b = source.b * alpha + target.b * (1.0f - alpha);
            target.a = alpha + target.a * (1.0f - alpha);
        }

        void drawPiece(const Piece &piece, Canvas &canvas) {
            const int startX = std::max(0, static_cast<int>(std::floor((piece.left - canvas.left) * kScale)));
            const int startY = std::max(0, static_cast<int>(std::floor((piece.top - canvas.top) * kScale)));
            const int endX = std::min(canvas.width, static_cast<int>(std::ceil((piece.left + piece.width - canvas.left) * kScale)));
            const int endY = std::min(canvas.height, static_cast<int>(std::ceil((piece.top + piece.height - canvas.top) * kScale)));

            for (int pixelY = startY; pixelY < endY; pixelY++) {
                const float down = ((pixelY + 0.5f) / kScale + canvas.top - piece.top) / piece.height;
                for (int pixelX = startX; pixelX < endX; pixelX++) {
                    const float across = ((pixelX + 0.5f) / kScale + canvas.left - piece.left) / piece.width;
                    const Color shade = sample(*piece.texture, texCoordAt(piece, across, down));
                    blend(canvas.pixels[static_cast<size_t>(pixelY) * canvas.width + pixelX], tint(piece, shade));
                }
            }
        }

        u8 toByte(float value) {
            return static_cast<u8>(std::lround(std::clamp(value, 0.0f, 1.0f) * 255.0f));
        }

        gameTextures::Image toImage(const Canvas &canvas) {
            gameTextures::Image image{canvas.width, canvas.height, {}};
            image.rgba.reserve(canvas.pixels.size() * 4);
            for (const Color &pixel: canvas.pixels) {
                const float coverage = pixel.a > 0.0f ? pixel.a : 1.0f;
                image.rgba.push_back(toByte(pixel.r / coverage));
                image.rgba.push_back(toByte(pixel.g / coverage));
                image.rgba.push_back(toByte(pixel.b / coverage));
                image.rgba.push_back(toByte(pixel.a));
            }
            return image;
        }

        std::vector<std::uint8_t> renderPane(J2DPane &pane) {
            TextureCache cache;
            std::vector<Piece> pieces;
            collectPieces(pane, 0.0f, 0.0f, cache, pieces);
            if (pieces.empty())
                return {};

            Canvas canvas = makeCanvas(pieces);
            for (const Piece &piece: pieces)
                drawPiece(piece, canvas);
            return gameTextures::encodePng(toImage(canvas));
        }

        std::vector<std::uint8_t> render(JKRHeap *heap, const Request &request) {
            const std::string archivePath = "/res/Layout/" + request.archive + ".arc";
            JKRArchive *archive = JKRArchive::mount(archivePath.c_str(), JKRArchive::MOUNT_MEM, heap, JKRArchive::MOUNT_DIRECTION_TAIL);
            if (!archive) {
                LOG_WARN("Could not mount {}", archivePath);
                return {};
            }

            std::vector<std::uint8_t> png;
            {
                J2DScreen screen;
                const std::string screenFile = request.screen + ".blo";
                J2DPane *pane = screen.setPriority(screenFile.c_str(), kScreenFlags, archive) ? screen.search(paneTag(request.pane)) : nullptr;
                if (pane)
                    png = renderPane(*pane);
                else
                    LOG_WARN("Could not find pane {} in {}", request.pane, screenFile);
            }

            archive->unmount();
            return png;
        }

        std::vector<std::uint8_t> renderPath(JKRHeap *heap, const std::string &path) {
            const std::optional<Request> request = parseRequest(path);
            if (!request)
                return {};

            JKRHeap *previous = JKRHeap::getCurrentHeap();
            heap->becomeCurrentHeap();
            std::vector<std::uint8_t> png = render(heap, *request);
            JKRHeap::setCurrentHeap(previous);
            return png;
        }
    }

    bool read(std::string_view path, std::vector<std::uint8_t> &png) {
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

        std::set<std::string> requests;
        {
            std::lock_guard lock(mutex);
            requests.swap(pending);
        }
        if (requests.empty())
            return false;

        for (const std::string &path: requests) {
            std::vector<std::uint8_t> png = renderPath(heap, path);
            std::lock_guard lock(mutex);
            images.emplace(path, std::move(png));
            finished.push_back(path);
        }
        return true;
    }

    std::vector<std::string> takeFinished() {
        std::lock_guard lock(mutex);
        return std::exchange(finished, {});
    }
}
