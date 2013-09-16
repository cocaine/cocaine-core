#pragma once

#include "cocaine/repository.hpp"

#include "cocaine/detail/logging/exceptions.hpp"
#include "cocaine/detail/logging/format.hpp"
#include "cocaine/detail/logging/property.hpp"

namespace cocaine { namespace api {

class formatter_t {
    static const char* level_description[];

public:
    typedef formatter_t category_type;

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
    formatter_t(const cocaine::formatter_config_t&) {}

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

template<>
struct category_traits<formatter_t> {
    typedef std::unique_ptr<formatter_t> ptr_type;

    struct factory_type : public basic_factory<formatter_t> {
        virtual
        ptr_type
        get(const formatter_config_t& config) = 0;
    };

    template<class T>
    struct default_factory: public factory_type {
        virtual
        ptr_type
        get(const formatter_config_t& config) {
            return ptr_type(new T(config));
        }
    };
};

} } // namespace cocaine::api
