#pragma once

#include "cocaine/detail/logging/exceptions.hpp"
#include "cocaine/detail/logging/format.hpp"
#include "cocaine/detail/logging/property.hpp"

namespace cocaine { namespace api {

class formatter_t {
    static const char* level_description[];

public:
    virtual
    ~formatter_t() {}

    template<typename... Args>
    std::string
    format(const std::string& message, logging::priorities level, logging::log_property_map_t&& properties, const Args&... args) const {
        logging::property::extract(&properties, args...);
        const std::string& formatted_message = logging::format(message, args...);
        return format(formatted_message, level, std::move(properties));
    }

    virtual
    std::string
    format(const std::string& message, logging::priorities level, logging::log_property_map_t&& properties) const;

protected:
    formatter_t() {}

    virtual
    std::string
    format_message(const logging::log_property_map_t& properties) const = 0;

    virtual
    std::string
    format_time(const std::time_t& time) const;

    virtual
    const char*
    format_level(logging::priorities level) const;
};

} } // namespace cocaine::api

/*!
"logging": {
    "core": {
        "formatter": {
            "type": "string",
            "format": "[%(time)s] [%(level)s] %(source)s: %(message)s"
        },
        "handler": {
            "type": "files",
            "path": "/dev/stdout",
            "verbosity": "info"
        }
    }
}
*/
