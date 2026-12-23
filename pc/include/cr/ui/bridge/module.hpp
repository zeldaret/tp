#ifndef CR_UI_BRIDGE_MODULE_HPP
#define CR_UI_BRIDGE_MODULE_HPP

#include "cr/ui/bridge/json.hpp"

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace cr::ui::bridge {
    class Router;

    class Module {
    public:
        Module() = default;

        virtual ~Module() = default;

        Module(const Module &) = delete;

        Module &operator=(const Module &) = delete;

        virtual void tick(float) {}

        virtual bool capturingInput() const { return false; }

        virtual void cancelCapture() {}

        virtual bool holdsSticks() const { return false; }

    protected:
        void on(std::string type, void (*handler)(const Json &)) {
            handlers_.emplace_back(std::move(type), handler);
        }

        void answer(std::string name, Json (*handler)(const Json &)) {
            answers_.emplace_back(std::move(name), handler);
        }

        template<typename T>
        void on(std::string type, void (T::*handler)(const Json &)) {
            T *self = static_cast<T *>(this);
            handlers_.emplace_back(std::move(type), [self, handler](const Json &message) { (self->*handler)(message); });
        }

        template<typename T>
        void answer(std::string name, Json (T::*handler)(const Json &)) {
            T *self = static_cast<T *>(this);
            answers_.emplace_back(std::move(name), [self, handler](const Json &payload) { return (self->*handler)(payload); });
        }

        void emit(const Json &event) const;

    private:
        friend class Router;

        std::vector<std::pair<std::string, std::function<void(const Json &)>>> handlers_;
        std::vector<std::pair<std::string, std::function<Json(const Json &)>>> answers_;
        Router *router_ = nullptr;
    };

    void registerModule(std::unique_ptr<Module> (*create)());

    template<typename T>
    struct Registration {
        Registration() {
            registerModule([]() -> std::unique_ptr<Module> { return std::make_unique<T>(); });
        }
    };
} // namespace cr::ui::bridge

#define CR_BRIDGE_MODULE(Type) static const ::cr::ui::bridge::Registration<Type> sRegistration##Type;

#endif
