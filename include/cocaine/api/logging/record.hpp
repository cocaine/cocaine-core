#ifndef COCAINE_API_LOGGING_RECORD_HPP
#define COCAINE_API_LOGGING_RECORD_HPP

#include "cocaine/common.hpp"
#include "cocaine/detail/logging/property.hpp"

namespace cocaine { namespace logging {

struct log_record_t {
    priorities level;
    std::string source;
    std::string msg;
    properties_t properties;
    std::time_t time;

    log_record_t(priorities level, const std::string& source, const std::string& msg, properties_t&& properties) :
        level(level),
        source(source),
        msg(msg),
        properties(std::move(properties)),
        time(std::time(nullptr))
    { }
};

} } // namespace cocaine::logging

#endif
