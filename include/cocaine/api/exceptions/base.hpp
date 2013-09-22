#pragma once

#include "cocaine/exceptions.hpp"

namespace cocaine {

template<typename E>
class generic_error_t :
    public error_type
{
    public:
        template<typename... Args>
        generic_error_t(E ec, const std::string& reason, Args&&... args) :
            error_type(make_error_code(ec), reason, std::forward<Args>(args)...)
        {}
};

namespace tag {
DECLARE_TAG(std::string, reason_t);
}

}
