#ifndef COCAINE_EXCEPTIONS_DETAIL_APP_HPP
#define COCAINE_EXCEPTIONS_DETAIL_APP_HPP

#include <stdexcept>

#include "cocaine/format.hpp"
#include "cocaine/detail/noexcept.hpp"

namespace cocaine { namespace detail {

class app_error_t :
    public std::runtime_error
{
public:
   ~app_error_t() COCAINE_NOEXCEPT
    { }

protected:
    template<typename... Args>
    app_error_t(const std::string& reason, const Args&... args) :
        std::runtime_error(cocaine::format(reason, args...))
    { }
};

class app_init_error_t :
    public app_error_t
{
public:
    app_init_error_t(const std::string& reason) :
        app_error_t(reason)
    { }
};

class app_start_error_t :
    public app_error_t
{
public:
    template<typename... Args>
    app_start_error_t(const std::string& reason, const Args&... args) :
        app_error_t(reason, args...)
    { }
};

} } // namespace cocaine::detail

#endif
