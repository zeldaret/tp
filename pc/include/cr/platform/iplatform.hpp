#pragma once

#include <string>
#include <cstdint>
#include "cr/utility/castable.hpp"

namespace cr::platform {
    class IPlatform : public cr::utility::Castable {
    public:
        virtual ~IPlatform() = default;

        virtual bool Initialize() = 0;
        virtual void Shutdown() = 0;

        virtual std::string GetName() const = 0;

        virtual uint64_t GetTickNS() = 0;
        virtual void DelayNS(uint64_t ns) = 0;
    };
}