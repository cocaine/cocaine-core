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

const char* UNKNOWN_LEVEL = "UNKNOWN";
const char* formatter_t::level_description[] = {
    nullptr,
    "ERROR",
    "WARNING",
    "INFO",
    "DEBUG"
};

std::string
formatter_t::format(logging::log_record_t&& record) const {
    record.properties["source"] = record.source;
    record.properties["time"] = format_time(record.time);
    record.properties["level"] = std::string(format_level(record.level));
    record.properties["message"] = record.msg;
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
    if (level > 0 && level < logging::priorities::COUNT)
        return level_description[level];
    return UNKNOWN_LEVEL;
}

