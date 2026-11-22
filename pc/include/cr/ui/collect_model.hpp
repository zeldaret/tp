#ifndef CR_UI_COLLECT_MODEL_HPP
#define CR_UI_COLLECT_MODEL_HPP

#include <cstdint>
#include <optional>
#include <string_view>

namespace cr::ui::collectModel {
    inline constexpr std::string_view kImageName = "native/collect-model";

    enum class Kind {
        FusedShadow,
        Mirror,
    };

    struct Selection {
        Kind kind = Kind::FusedShadow;
        int pieces = 4;

        bool operator==(const Selection &other) const { return kind == other.kind && pieces == other.pieces; }

        bool operator!=(const Selection &other) const { return !(*this == other); }
    };

    std::optional<Selection> selectionForSlot(const std::uint8_t *slot);

    void show(Selection selection);

    void hide();

    bool shown();

    void render(float dt);

    void release();

    std::uintptr_t texture();

    std::uintptr_t resolve(std::string_view name);
}

#endif
