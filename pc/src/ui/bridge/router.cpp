#include "cr/ui/bridge/router.hpp"

#include "cr/ui/bridge/module.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

namespace cr::ui::bridge {
    namespace {
        std::vector<std::unique_ptr<Module> (*)()> &registry() {
            static std::vector<std::unique_ptr<Module> (*)()> creators;
            return creators;
        }
    } // namespace

    void registerModule(std::unique_ptr<Module> (*create)()) {
        registry().push_back(create);
    }

    void Module::emit(const Json &event) const {
        if (router_)
            router_->pushEvent(event.dump());
    }

    Router::Router() {
        for (const auto create: registry()) {
            Module &module = *modules_.emplace_back(create());
            module.router_ = this;

            for (const auto &[type, handler]: module.handlers_) {
                if (!handlers_.emplace(type, handler).second)
                    LOG_WARN("bridge: {} is handled twice", type);
            }
            for (const auto &[name, answer]: module.answers_) {
                if (!answers_.emplace(name, answer).second)
                    LOG_WARN("bridge: {} is answered twice", name);
            }
        }
    }

    Router::~Router() = default;

    void Router::attach(creact::Host *host) {
        host_ = host;
    }

    void Router::tick(float dt) {
        for (const auto &module: modules_)
            module->tick(dt);
    }

    bool Router::capturingInput() const {
        for (const auto &module: modules_) {
            if (module->capturingInput())
                return true;
        }
        return false;
    }

    bool Router::holdsSticks() const {
        for (const auto &module: modules_) {
            if (module->holdsSticks())
                return true;
        }
        return false;
    }

    void Router::cancelCapture() {
        for (const auto &module: modules_)
            module->cancelCapture();
    }

    void Router::pushEvent(const std::string &json) {
        if (host_)
            host_->pushEvent(json);
    }

    void Router::onDispatch(std::string_view json) {
        const Json message = Json::parse(json, nullptr, false);
        if (!message.is_object())
            return;

        try {
            const std::string type = message.value("type", "");
            const auto handler = handlers_.find(type);
            if (handler == handlers_.end()) {
                LOG_WARN("bridge: nobody handles {}", type);
                return;
            }
            handler->second(message);
        } catch (const Json::exception &error) {
            LOG_WARN("bridge: bad message {}: {}", json, error.what());
        }
    }

    void Router::onQuery(std::string name, std::string payload,
                         std::function<void(bool, std::string)> done) {
        if (!done)
            return;

        const auto answer = answers_.find(name);
        if (answer == answers_.end()) {
            LOG_WARN("bridge: nobody answers {}", name);
            done(false, "nobody answers " + name);
            return;
        }

        Json request = Json::parse(payload, nullptr, false);
        if (!request.is_object())
            request = Json::object();

        try {
            done(true, answer->second(request).dump());
        } catch (const Json::exception &error) {
            LOG_WARN("bridge: query {} failed: {}", name, error.what());
            done(false, error.what());
        }
    }
} // namespace cr::ui::bridge
