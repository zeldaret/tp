#ifndef CR_MOD_MODULE_HPP
#define CR_MOD_MODULE_HPP

#include <string_view>
#include <vector>

namespace cr::mod {

class IModModule {
public:
    virtual ~IModModule() = default;

    virtual void onModUnload(std::string_view modId) = 0;
    virtual void onShutdown() = 0;
    virtual void onUpdate() {}
};

class ModuleRegistry {
public:
    static ModuleRegistry &instance() {
        static ModuleRegistry s_instance;
        return s_instance;
    }

    void registerModule(IModModule* module) {
        if (module) {
            modules_.push_back(module);
        }
    }

    void notifyModUnload(std::string_view modId) {
        for (auto* mod : modules_) {
            mod->onModUnload(modId);
        }
    }

    void notifyShutdown() {
        for (auto* mod : modules_) {
            mod->onShutdown();
        }
        modules_.clear();
    }

    void notifyUpdate() {
        for (auto* mod : modules_) {
            mod->onUpdate();
        }
    }

private:
    ModuleRegistry() = default;
    std::vector<IModModule*> modules_;
};

} // namespace cr::mod

#endif // CR_MOD_MODULE_HPP
