#pragma once

#include "cocaine/exceptions.hpp"

namespace cocaine {

template<typename>
class generic_error_t :
    public error_type
{
    protected:
        template<typename E, typename... Args>
        generic_error_t(E ec, const std::string& reason, Args&&... args) :
            error_type(ec, reason, std::forward<Args>(args)...)
        {}
};

template<typename E, E ec>
class generic_suberror_t :
    public generic_error_t<E>
{
    public:
        template<typename... Args>
        generic_suberror_t(const std::string& reason, Args&&... args) :
            generic_error_t<E>(ec, reason, std::forward<Args>(args)...)
        {}
};

DECLARE_TAG(std::string, reason_t);

}
