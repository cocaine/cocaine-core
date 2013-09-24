#pragma once

#include <stdexcept>

#include "cocaine/format.hpp"
#include "cocaine/detail/noexcept.hpp"


namespace cocaine { namespace detail {

class app_error_t :
    public std::runtime_error
{
public:
    template<typename... Args>
    app_error_t(const std::string& reason, const Args&... args) :
        std::runtime_error(cocaine::format(reason, args...))
    { }

   ~app_error_t() COCAINE_NOEXCEPT
    { }
};

} } // namespace cocaine::detail
