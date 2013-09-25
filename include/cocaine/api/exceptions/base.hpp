/*
    Copyright (c) 2013 Evgeny Safronov <division494@gmail.com>
    Copyright (c) 2011-2013 Other contributors as noted in the AUTHORS file.

    This file is part of Cocaine.

    Cocaine is free software; you can redistribute it and/or modify
    it under the terms of the GNU Lesser General Public License as published by
    the Free Software Foundation; either version 3 of the License, or
    (at your option) any later version.

    Cocaine is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU Lesser General Public License for more details.

    You should have received a copy of the GNU Lesser General Public License
    along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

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
