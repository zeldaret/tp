#ifndef CR_UI_SAVES_HPP
#define CR_UI_SAVES_HPP

#include <string>
#include <string_view>

class scene_class;

namespace cr::ui::saves {
    std::string listJson();

    std::string changedEventJson();

    bool hasAny();

    bool requestContinue();

    bool requestLoad(std::string_view id, int slot);

    void cancelPendingLoad();

    void tickPendingLoad();

    bool startPendingLoad(scene_class *scene);

    bool deleteFile(std::string_view id);
} // namespace cr::ui::saves

#endif
