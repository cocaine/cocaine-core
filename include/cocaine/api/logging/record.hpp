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

#ifndef COCAINE_API_LOGGING_RECORD_HPP
#define COCAINE_API_LOGGING_RECORD_HPP

#include "cocaine/common.hpp"
#include "cocaine/detail/logging/property.hpp"

namespace cocaine { namespace logging {

struct log_record_t {
    priorities level;
    std::string source;
    std::string msg;
    properties_t properties;
    std::time_t time;

    log_record_t(priorities level, const std::string& source, const std::string& msg, properties_t&& properties) :
        level(level),
        source(source),
        msg(msg),
        properties(std::move(properties)),
        time(std::time(nullptr))
    { }
};

} } // namespace cocaine::logging

#endif
