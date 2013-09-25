#ifndef COCAINE_EXCEPTIONS_BASE_HPP
#define COCAINE_EXCEPTIONS_BASE_HPP

#include "cocaine/exceptions.hpp"

namespace cocaine {

template<typename E>
class generic_error_t :
    public indexed_error_t
{
    public:
        typedef E errc_type;

        template<typename... Args>
        generic_error_t(E ec, const std::string& reason, Args&&... args) :
            indexed_error_t(make_error_code(ec), reason, std::forward<Args>(args)...)
        {}

        generic_error_t(E ec) :
            indexed_error_t(make_error_code(ec))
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

#endif
