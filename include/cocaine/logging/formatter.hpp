#ifndef COCAINE_LOGGING_FORMATTER_HPP
#define COCAINE_LOGGING_FORMATTER_HPP

#include "cocaine/logging/forward.hpp"
#include "cocaine/logging/exceptions.hpp"

namespace cocaine { namespace logging {

/// Formatting functions. There is overloaded case for property_tuple_t.
namespace detail {

static inline
std::string
substitute(boost::format&& message) {
    return message.str();
}

template<typename... Args>
static inline
std::string
substitute(boost::format&& message, const logging::log_property_tuple_t& arg, const Args&... args) {
    return substitute(std::move(message % std::get<1>(arg)), args...);
}

template<typename Arg, typename... Args>
static inline
std::string
substitute(boost::format&& message, const Arg& arg, const Args&... args) {
    return substitute(std::move(message % arg), args...);
}

} // namespace detail

template<typename... Args>
static inline
std::string
format(const std::string& format, const Args&... args) {
    try {
        return detail::substitute(boost::format(format), args...);
    } catch(const boost::io::format_error& e) {
        boost::format reason("<unable to format the string '%s' - %s>");
        reason % format % e.what();
        return reason.str();
    }
}

inline
log_property_tuple_t
make_property(const std::string& name, const log_property_t& property) {
    return std::make_tuple(name, property);
}

class formatter_t {
    static const char* level_description[];
    log_property_map_t m_properties;

public:
    virtual
    ~formatter_t() {}

    void
    set_property(const std::string& name, const log_property_t& property);

    template<typename... Args>
    std::string
    format(priorities level, const std::string& source, const std::string& message, const Args&... args) const {
        log_property_map_t properties(m_properties);
        extract_properties(&properties, args...);
        properties.emplace("time", format_time(std::time(nullptr)));
        properties.emplace("level", format_level(level));
        properties.emplace("source", source);
        properties.emplace("message", logging::format(message, args...));
        return format(properties);
    }

protected:
    virtual
    std::string
    format(const log_property_map_t& properties) const = 0;

    virtual
    std::string
    format_time(const std::time_t& time) const;

    virtual
    const char*
    format_level(priorities level) const;

private:
    template<typename... Args>
    void
    extract_properties(log_property_map_t* properties, const log_property_tuple_t& property, const Args&... args) const {
        properties->emplace(std::get<0>(property), std::get<1>(property));
        extract_properties(properties, args...);
    }

    template<typename Arg, typename... Args>
    void
    extract_properties(log_property_map_t* properties, const Arg&, const Args&... args) const {
        extract_properties(properties, args...);
    }

    template<typename... Args>
    void
    extract_properties(log_property_map_t*) const {
        return;
    }
};

} } // namespace cocaine::logging

#endif
