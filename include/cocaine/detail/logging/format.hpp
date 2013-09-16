#pragma once

#include "cocaine/detail/logging/property.hpp"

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

} } // namespace cocaine::logging
