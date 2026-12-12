#ifndef CR_UI_SAVES_HPP
#define CR_UI_SAVES_HPP

#include <string>
#include <string_view>

class scene_class;

namespace cr::ui::saves {
    void rescan();

    bool finishScan();

    std::string listJson();

    bool hasAny();

    bool requestContinue();
    bool requestNew();

    bool requestLoad(std::string_view id, int slot);

    bool requestNewInSlot(std::string_view id, int slot);

    bool requestNewCard();

    std::string lastError();

    void cancelPendingLoad();

    bool hasPendingLoad();

    void tickPendingLoad();

    bool startPendingLoad(scene_class *scene);

    void applyPendingLoad();

    bool deleteFile(std::string_view id);
} // namespace cr::ui::saves

#endif
