#include "cr/mod/hooks.hpp"

#include "cr/mod/context.hpp"
#include "cr/mod/lua_util.hpp"
#include "cr/mod/registry.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <augment/manifest_internal.hpp>
#include <lua.h>
#include <petrichor/petrichor.h>

#include <algorithm>
#include <memory>
#include <unordered_map>
#include <vector>

namespace cr::mod::hooks {
    namespace {
        enum class State {
            Pending,
            Active,
            Removing,
        };

        enum class OpType {
            Install,
            Remove,
        };

        struct Binding {
            int id = 0;
            std::string modId;
            std::string augmentId;
            std::string symbol;
            std::string tag;
            std::string label;
            Phase phase = Phase::Before;
            int fnRef = LUA_NOREF;
            int requestedPriority = 0;
            int priority = 0;
            State state = State::Pending;
            bool registered = false;
            bool warnedThread = false;
        };

        struct Op {
            OpType type = OpType::Install;
            int id = 0;
        };

        constexpr int kPriorityLimit = 1000000;
        constexpr int kLoadOrderSlots = 1024;

        constexpr std::string_view kBlockedPrefixes[] = {
            "augment_", "petrichor", "lua_", "luaL_", "luau_", "_ZN7augment", "_ZN9petrichor",
        };

        constexpr std::string_view kBlockedLocations[] = {
            "pc/src/mod/",
            "external/augment",
            "external/petrichor",
        };

        std::unordered_map<int, std::unique_ptr<Binding> > sBindings;
        std::vector<Op> sQueue;

        struct Frame {
            AugmentCtx *ctx = nullptr;
            const Binding *binding = nullptr;
        };

        std::vector<Frame> sCtxStack;
        int sNextId = 1;
        int sDepth = 0;
        bool sAvailable = true;

        const char *phaseName(Phase phase) {
            switch (phase) {
                case Phase::After:
                    return "after";
                case Phase::Replace:
                    return "replace";
                case Phase::Before:
                default:
                    return "before";
            }
        }

        AugmentPhase augmentPhase(Phase phase) {
            switch (phase) {
                case Phase::After:
                    return AUGMENT_PHASE_AFTER;
                case Phase::Replace:
                    return AUGMENT_PHASE_REPLACE;
                case Phase::Before:
                default:
                    return AUGMENT_PHASE_BEFORE;
            }
        }

        int effectivePriority(std::string_view modId, int priority) {
            const int clamped = std::clamp(priority, -kPriorityLimit, kPriorityLimit);
            const int order = std::clamp(registry::loadOrderOf(modId), 0, kLoadOrderSlots - 1);
            return clamped * kLoadOrderSlots + (kLoadOrderSlots - 1 - order);
        }

        std::string flatName(std::string_view name) {
            std::string flat(name);
            for (std::size_t pos = flat.find("::"); pos != std::string::npos; pos = flat.find("::", pos))
                flat.replace(pos, 2, "_");
            return flat;
        }

        bool blockedName(std::string_view name) {
            return std::any_of(std::begin(kBlockedPrefixes), std::end(kBlockedPrefixes),
                               [name](std::string_view prefix) { return name.starts_with(prefix); });
        }

        bool blockedLocation(const char *location) {
            if (!location || !*location)
                return false;
            std::string normalized(location);
            std::replace(normalized.begin(), normalized.end(), '\\', '/');
            return std::any_of(std::begin(kBlockedLocations), std::end(kBlockedLocations),
                               [&normalized](std::string_view part) {
                                   return normalized.find(part) != std::string::npos;
                               });
        }

        void unrefFunction(int fnRef, bool stateAlive) {
            if (!stateAlive || fnRef == LUA_NOREF || fnRef == LUA_REFNIL)
                return;
            if (lua_State *L = petrichor::lua_state())
                lua_unref(L, fnRef);
        }

        void onHook(AugmentCtx *ctx, void *userdata) noexcept;

        bool install(Binding &binding) {
            AugmentRegOpts opts{};
            opts.priority = binding.priority;
            opts.tag = binding.tag.c_str();
            opts.augment_id = binding.augmentId.c_str();
            if (!augment_register(binding.symbol.c_str(), augmentPhase(binding.phase), &onHook, &binding, &opts))
                return false;
            binding.registered = true;
            binding.state = State::Active;
            return true;
        }

        void destroy(int id, bool stateAlive) {
            const auto it = sBindings.find(id);
            if (it == sBindings.end())
                return;
            Binding &binding = *it->second;
            if (binding.registered)
                augment_unregister(binding.augmentId.c_str());
            unrefFunction(binding.fnRef, stateAlive);
            sBindings.erase(it);
        }

        void queueOrApplyRemoval(Binding &binding) {
            binding.state = State::Removing;
            if (sDepth > 0) {
                sQueue.push_back({OpType::Remove, binding.id});
                return;
            }
            destroy(binding.id, true);
        }

        void pushContextTable(lua_State *T, const AugmentCtx *ctx) {
            lua_createtable(T, 0, 3);
            if (ctx->self)
                lua_pushlightuserdata(T, ctx->self);
            else
                lua_pushnil(T);
            lua_setfield(T, -2, "self");
            lua_pushlightuserdata(T, ctx->ret);
            lua_setfield(T, -2, "ret");
            lua_pushboolean(T, ctx->cancelled != 0);
            lua_setfield(T, -2, "cancelled");
        }

        struct HookCall {
            Binding *binding = nullptr;
            AugmentCtx *ctx = nullptr;
        };

        struct DispatchGuard {
            bool entered = false;

            DispatchGuard(AugmentCtx *ctx, const Binding *binding) noexcept {
                try {
                    sCtxStack.push_back({ctx, binding});
                    ++sDepth;
                    entered = true;
                } catch (...) {
                    LOG_ERROR("out of memory while dispatching a mod hook");
                }
            }

            ~DispatchGuard() {
                if (!entered)
                    return;
                sCtxStack.pop_back();
                --sDepth;
            }

            DispatchGuard(const DispatchGuard &) = delete;

            DispatchGuard &operator=(const DispatchGuard &) = delete;
        };

        constexpr std::size_t kMaxTlsArgs = 32;
        thread_local void *t_curArgs[kMaxTlsArgs];
        thread_local int t_curArgCount = 0;

        int hookTrampoline(lua_State *T) {
            const auto *call = static_cast<const HookCall *>(lua_touserdata(T, 1));
            Binding &binding = *call->binding;
            AugmentCtx *ctx = call->ctx;

            t_curArgCount = 0;
            if (ctx && ctx->args && ctx->arg_count > 0) {
                t_curArgCount = (std::min)(static_cast<std::size_t>(ctx->arg_count), kMaxTlsArgs);
                for (std::size_t i = 0; i < static_cast<std::size_t>(t_curArgCount); ++i) {
                    t_curArgs[i] = ctx->args[i];
                }
            }

            t_curArgCount = 0;
            if (ctx && ctx->args && ctx->arg_count > 0) {
                t_curArgCount = (std::min)(static_cast<std::size_t>(ctx->arg_count), kMaxTlsArgs);
                for (std::size_t i = 0; i < static_cast<std::size_t>(t_curArgCount); ++i) {
                    t_curArgs[i] = ctx->args[i];
                }
            }

            ModScope scope(binding.modId);
            pushContextTable(T, ctx);
            const int contextIndex = lua_gettop(T);
            lua_rawgeti(T, LUA_REGISTRYINDEX, binding.fnRef);
            if (!lua_isfunction(T, -1))
                return 0;
            lua_pushvalue(T, contextIndex);
            if (!lua::protectedCall(T, 1, 1, binding.modId, binding.label))
                return 0;
            if (!lua_isboolean(T, -1)) {
                lua_pop(T, 1);
                lua_rawgetfield(T, contextIndex, "cancelled");
            }
            if (lua_isboolean(T, -1) && lua_toboolean(T, -1))
                ctx->cancelled = 1;
            return 0;
        }

        void onHook(AugmentCtx *ctx, void *userdata) noexcept {
            auto *binding = static_cast<Binding *>(userdata);
            if (!ctx || !binding || binding->state != State::Active)
                return;
            if (!onMainThread()) {
                if (!binding->warnedThread) {
                    binding->warnedThread = true;
                    LOG_WARN("{}: {} fired off the main thread and was skipped", binding->modId, binding->label);
                }
                return;
            }

            lua_State *T = lua::callbackThread();
            if (!T)
                return;

            HookCall call{binding, ctx};
            DispatchGuard guard(ctx, binding);
            if (!guard.entered)
                return;
            lua::runProtected(T, &hookTrampoline, &call, binding->modId, binding->label);
        }
    }

    std::optional<Phase> parsePhase(std::string_view name) {
        if (name == "before")
            return Phase::Before;
        if (name == "after")
            return Phase::After;
        if (name == "replace")
            return Phase::Replace;
        return std::nullopt;
    }

    int add(std::string_view modId, LuaHook hook, std::string &error) {
        const auto reject = [&](std::string message) {
            unrefFunction(hook.fnRef, true);
            error = std::move(message);
            return 0;
        };

        if (modId.empty())
            return reject("no active mod, register hooks while the mod loads or from its own callbacks (async task "
                "callbacks lose the mod context)");
        if (!sAvailable)
            return reject("hooks are unavailable (augment self-test failed or the runtime is shutting down)");
        if (const auto record = registry::find(modId); record && !record->loaded)
            return reject("mod is not loaded");
        if (hook.symbol.empty())
            return reject("empty symbol");
        if (blocked(hook.symbol))
            return reject("symbol '" + hook.symbol + "' belongs to the modding runtime and cannot be hooked");
        const auto symbol = symbolOf(hook.symbol);
        if (!symbol) {
            const int overloads = augment_fn_count(flatName(hook.symbol).c_str());
            if (overloads > 1)
                return reject("symbol '" + hook.symbol + "' is ambiguous (" + std::to_string(overloads) +
                              " overloads), use the mangled name or Augment.Hook with a signature");
            return reject(
                "symbol '" + hook.symbol + "' is not in the augment manifest (augment.bin missing or stale?)");
        }

        auto binding = std::make_unique<Binding>();
        binding->id = sNextId++;
        binding->modId = modId;
        binding->augmentId = binding->modId + "#" + std::to_string(binding->id);
        binding->symbol = *symbol;
        binding->tag = hook.tag.empty() ? binding->modId : std::move(hook.tag);
        binding->phase = hook.phase;
        binding->fnRef = hook.fnRef;
        binding->requestedPriority = hook.priority;
        binding->priority = effectivePriority(modId, hook.priority);
        binding->label = std::string("hook ") + phaseName(hook.phase) + " " + binding->symbol;

        Binding &ref = *binding;
        const int id = ref.id;
        sBindings.emplace(id, std::move(binding));

        if (sDepth > 0) {
            sQueue.push_back({OpType::Install, id});
            return id;
        }

        if (!install(ref)) {
            error = "augment rejected the hook on '" + ref.symbol + "' (conflicting replace?)";
            destroy(id, true);
            return 0;
        }
        return id;
    }

    bool remove(int id, std::string_view requester) {
        const auto it = sBindings.find(id);
        if (it == sBindings.end())
            return false;
        Binding &binding = *it->second;
        if (requester.empty() || binding.modId != requester)
            return false;
        if (binding.state == State::Removing)
            return true;
        queueOrApplyRemoval(binding);
        return true;
    }

    void releaseMod(std::string_view modId) {
        std::vector<int> ids;
        for (const auto &[id, binding]: sBindings) {
            if (binding->modId == modId && binding->state != State::Removing)
                ids.push_back(id);
        }
        for (int id: ids) {
            const auto it = sBindings.find(id);
            if (it != sBindings.end())
                queueOrApplyRemoval(*it->second);
        }
    }

    void releaseAll(bool stateAlive) {
        for (auto &[id, binding]: sBindings) {
            if (binding->registered)
                augment_unregister(binding->augmentId.c_str());
            unrefFunction(binding->fnRef, stateAlive);
        }
        sBindings.clear();
        sQueue.clear();
    }

    void reprioritize() {
        if (sDepth > 0)
            return;

        std::vector<int> ids;
        for (const auto &[id, binding]: sBindings) {
            if (binding->state != State::Removing)
                ids.push_back(id);
        }
        std::sort(ids.begin(), ids.end());

        std::vector<int> failed;
        for (const int id: ids) {
            Binding &binding = *sBindings.at(id);
            const int priority = effectivePriority(binding.modId, binding.requestedPriority);
            if (priority == binding.priority)
                continue;
            binding.priority = priority;
            if (!binding.registered)
                continue;
            augment_unregister(binding.augmentId.c_str());
            binding.registered = false;
            binding.state = State::Pending;
            if (!install(binding))
                failed.push_back(id);
        }

        for (const int id: failed) {
            const auto it = sBindings.find(id);
            if (it == sBindings.end())
                continue;
            LOG_ERROR("{}: {} could not be re-registered with its load order priority", it->second->modId,
                      it->second->label);
            destroy(id, true);
        }
    }

    void flush() {
        if (sDepth > 0 || sQueue.empty())
            return;

        std::vector<Op> ops;
        ops.swap(sQueue);
        for (const Op &op: ops) {
            const auto it = sBindings.find(op.id);
            if (it == sBindings.end())
                continue;
            Binding &binding = *it->second;
            if (op.type == OpType::Remove) {
                destroy(op.id, true);
                continue;
            }
            if (binding.state != State::Pending)
                continue;
            if (!install(binding)) {
                LOG_ERROR("{}: {} could not be registered (conflicting replace?)", binding.modId, binding.label);
                destroy(op.id, true);
            }
        }
    }

    AugmentCtx *currentCtx() {
        return sCtxStack.empty() ? nullptr : sCtxStack.back().ctx;
    }

    std::string_view currentSymbol() {
        if (sCtxStack.empty() || !sCtxStack.back().binding)
            return {};
        return sCtxStack.back().binding->symbol;
    }

    void **currentArgs() {
        return t_curArgs;
    }

    int currentArgCount() {
        return t_curArgCount;
    }

    void setAvailable(bool available) {
        sAvailable = available;
    }

    bool blocked(std::string_view symbol) {
        if (symbol.empty())
            return true;
        const std::string name(symbol);
        const std::string flat = flatName(symbol);
        if (blockedName(name) || blockedName(flat))
            return true;

        auto &reader = augment::manifest::global_reader();
        augment::manifest::FuncView view{};
        if (reader.func_by_mangled(name.c_str(), &view) && blockedLocation(view.loc))
            return true;

        const int count = augment_fn_count(flat.c_str());
        for (int i = 0; i < count; ++i) {
            if (blockedLocation(augment_fn_loc(flat.c_str(), i)))
                return true;
        }
        return false;
    }

    std::optional<std::string> symbolOf(std::string_view name) {
        if (name.empty() || blocked(name))
            return std::nullopt;

        const std::string raw(name);
        auto &reader = augment::manifest::global_reader();
        augment::manifest::FuncView view{};
        if (reader.func_by_mangled(raw.c_str(), &view))
            return raw;

        const std::string flat = flatName(name);
        if (augment_fn_count(flat.c_str()) != 1)
            return std::nullopt;
        if (const char *mangled = augment_fn_mangled(flat.c_str(), 0))
            return std::string(mangled);
        return std::nullopt;
    }
}
