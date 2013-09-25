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
