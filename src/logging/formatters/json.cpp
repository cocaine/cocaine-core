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

#include "cocaine/detail/logging/formatters/json.hpp"

using namespace cocaine::logging::formatters;

json_t::json_t(const cocaine::formatter_config_t& config) :
    api::formatter_t(config)
{
}

std::string
json_t::format_message(const properties_t& properties) const {
    dynamic_t::object_t root_object;
    for(auto it = properties.begin(); it != properties.end(); ++it) {
        root_object[it->first] = it->second;
    }
    dynamic_t root = std::move(root_object);
    return boost::lexical_cast<std::string>(root);
}
