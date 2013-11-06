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

#include "cocaine/api/logging/formatter.hpp"

using namespace cocaine::api;

const char* formatter_t::level_description[] = {
    nullptr,
    "ERROR",
    "WARNING",
    "INFO",
    "DEBUG"
};

std::string
formatter_t::format(logging::log_record_t&& record) const {
#if defined(__clang__) || defined(HAVE_GCC46)
    record.properties.emplace("source", std::move(record.source));
    record.properties.emplace("time", format_time(record.time));
    record.properties.emplace("level", format_level(record.level));
    record.properties.emplace("message", std::move(record.msg));
#else
    record.properties["source"] = record.source;
    record.properties["time"] = format_time(record.time);
    record.properties["level"] = format_level(record.level);
    record.properties["message"] = record.msg;
#endif
    return format_message(record.properties);
}

std::string
formatter_t::format_time(const std::time_t& time) const {
    char mbstr[128];
    if(std::strftime(mbstr, 128, "%c", std::localtime(&time))) {
        return std::string(mbstr);
    }
    return std::string("?");
}

const char*
formatter_t::format_level(logging::priorities level) const {
    return level_description[level];
}

