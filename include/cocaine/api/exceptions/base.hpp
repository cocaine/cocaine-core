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

class error_category_t : public std::error_category {
    const std::string m_name;
public:
    error_category_t(const std::string& name) :
        m_name(name)
    {}

    const char*
    name() const COCAINE_NOEXCEPT {
        return m_name.c_str();
    }
};

namespace tag {
DECLARE_TAG(std::string, reason_t);
}

}
