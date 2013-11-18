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

#ifndef COCAINE_DETAIL_LOGGING_EXCEPTIONS_HPP
#define COCAINE_DETAIL_LOGGING_EXCEPTIONS_HPP

#include <string>

#include "cocaine/exceptions.hpp"
#include "cocaine/format.hpp"

namespace cocaine { namespace logging {

class error_t : public cocaine::error_t {
public:
    template<typename... Args>
    error_t(const std::string& format, const Args&... args) :
        cocaine::error_t(cocaine::format("logging error - %s", format), args...)
    { }
};

} } // namespace cocaine::logging

#endif
