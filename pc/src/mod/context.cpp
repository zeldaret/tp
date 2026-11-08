#include "cr/mod/context.hpp"

#include <algorithm>
#include <thread>
#include <vector>

namespace cr::mod {
    namespace {
        thread_local std::vector<std::string> sContextStack;
        std::vector<ReleaseHandler> sReleaseHandlers;
        std::thread::id sMainThread;
        bool sMainThreadBound = false;

        const std::string &emptyId() {
            static const std::string empty;
            return empty;
        }
    }

    void pushContext(std::string_view modId) {
        sContextStack.emplace_back(modId);
    }

    void popContext() {
        if (!sContextStack.empty())
            sContextStack.pop_back();
    }

    const std::string &activeModId() {
        return sContextStack.empty() ? emptyId() : sContextStack.back();
    }

    void addReleaseHandler(ReleaseHandler handler) {
        if (!handler)
            return;
        if (std::find(sReleaseHandlers.begin(), sReleaseHandlers.end(), handler) == sReleaseHandlers.end())
            sReleaseHandlers.push_back(handler);
    }

    void releaseMod(std::string_view modId) {
        if (modId.empty())
            return;
        const std::vector<ReleaseHandler> handlers = sReleaseHandlers;
        for (ReleaseHandler handler: handlers)
            handler(modId);
    }

    void bindMainThread() {
        sMainThread = std::this_thread::get_id();
        sMainThreadBound = true;
    }

    bool onMainThread() {
        return sMainThreadBound && std::this_thread::get_id() == sMainThread;
    }
}
