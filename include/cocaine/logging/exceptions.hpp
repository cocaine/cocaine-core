#pragma once

#include <string>

#include "cocaine/exceptions.hpp"
#include "cocaine/format.hpp"

namespace cocaine { namespace logging {

class error_t : public cocaine::error_t {
public:
    template<typename... Args>
    error_t(const std::string& format, const Args&... args) :
        cocaine::error_t(cocaine::format("logging error - %s", format), args...)
    {}
};

} } // namespace cocaine::logging
