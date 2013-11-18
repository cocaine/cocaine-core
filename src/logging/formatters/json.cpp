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

#include <iostream>

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include "cocaine/detail/logging/formatters/json.hpp"

using namespace cocaine::logging::formatters;

class json_visitor : public boost::static_visitor<> {
    rapidjson::Value::AllocatorType allocator;
    rapidjson::Value& root;
public:
    json_visitor(rapidjson::Value& root) :
        root(root)
    { }

    void operator ()(const std::string& name, const std::string& property) {
        //!@note: Force rapidjson to copy raw strings.
        rapidjson::GenericValue<rapidjson::UTF8<>> json_name(name.c_str(), name.size(), allocator);
        rapidjson::GenericValue<rapidjson::UTF8<>> json_property(property.c_str(), property.size(), allocator);
        root.AddMember(json_name, json_property, allocator);
    }

    template<typename P>
    void operator ()(const std::string& name, const P& property) {
        //!@note: Force rapidjson to copy raw strings.
        rapidjson::GenericValue<rapidjson::UTF8<>> json_name(name.c_str(), name.size(), allocator);
        rapidjson::GenericValue<rapidjson::UTF8<>> json_property(property);
        root.AddMember(json_name, json_property, allocator);
    }
};

json_t::json_t(const cocaine::formatter_config_t& config) :
    api::formatter_t(config)
{
}

std::string
json_t::format_message(const properties_t& properties) const {
    rapidjson::Value root;
    root.SetObject();
    json_visitor visitor(root);
    for(auto it = properties.begin(); it != properties.end(); ++it) {
        boost::variant<std::string> name = it->first;
        const log_property_value_t& property = it->second;
        boost::apply_visitor(visitor, name, property);
    }

    rapidjson::GenericStringBuffer<rapidjson::UTF8<>> buffer;
    rapidjson::Writer<rapidjson::GenericStringBuffer<rapidjson::UTF8<>>> writer(buffer);
    root.Accept(writer);
    return std::string(buffer.GetString(), buffer.Size());
}
