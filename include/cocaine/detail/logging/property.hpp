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

#ifndef COCAINE_DETAIL_LOGGING_PROPERTY_HPP
#define COCAINE_DETAIL_LOGGING_PROPERTY_HPP

#include <string>
#include <tuple>
#include <unordered_map>

#include <boost/variant.hpp>

namespace cocaine { namespace logging {

// Log property value is meant to be indexed entity, that contains some strong typed value.
//!@todo: This should be replaced by andrusha97 dynamic class.
typedef boost::variant<
    int,
    std::string
> log_property_value_t;

// Simple key-value property, where key represents property name.
typedef std::pair<
    std::string,
    log_property_value_t
> log_property_t;

// Log property collection.
typedef std::unordered_map<
    std::string,
    log_property_value_t
> properties_t;

namespace property {

inline
logging::log_property_t
make(const std::string& name, const logging::log_property_value_t& property) {
    return std::make_pair(name, property);
}

template<typename... Args>
void
extract(properties_t*) {
    return;
}

template<typename... Args>
void
extract(properties_t* properties, const log_property_t& property, const Args&... args) {
    properties->insert(property);
    extract(properties, args...);
}

template<typename Arg, typename... Args>
void
extract(properties_t* properties, const Arg&, const Args&... args) {
    extract(properties, args...);
}

template<typename... Args>
properties_t
extract(const Args&... args) {
    properties_t properties;
    extract(&properties, args...);
    return properties;
}

inline
properties_t
merge(std::initializer_list<properties_t> properties_list) {
    properties_t p;
    for (auto it = properties_list.begin(); it != properties_list.end(); ++it) {
        p.insert(it->begin(), it->end());
    }
    return p;
}

} } } // namespace cocaine::logging::property

#endif
