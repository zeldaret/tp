#pragma once

#ifndef CR_CORE_SETTINGS_SETTINGS_HPP
#define CR_CORE_SETTINGS_SETTINGS_HPP

#include <functional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace cr::settings {
    using Value = std::variant<bool, int, float, std::string>;

    using Target = std::variant<bool *, int *, float *, std::string *>;

    struct Entry {
        std::string id;
        std::string category;
        Target target;

        const void *address() const {
            return std::visit([](auto *pointer) -> const void * { return pointer; }, target);
        }
    };

    using Listener = std::function<void(const Entry &)>;

    const std::vector<Entry> &entries();

    const Entry *find(std::string_view id);

    const Entry *findByTarget(const void *target);

    Value get(const Entry &entry);

    bool set(const Entry &entry, const Value &value);

    void commit(const void *target);

    int subscribe(Listener listener);

    void unsubscribe(int token);

    void save();
}

#endif
