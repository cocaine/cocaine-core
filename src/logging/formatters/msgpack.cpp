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

#include <msgpack.hpp>

#include "cocaine/detail/logging/formatters/msgpack.hpp"
#include "cocaine/traits/dynamic.hpp"

using namespace cocaine::logging::formatters;

msgpack_t::msgpack_t(const cocaine::formatter_config_t &config) :
    category_type(config)
{
}

std::string
msgpack_t::format_message(const properties_t& properties) const {
    msgpack::sbuffer buffer;
    msgpack::packer<msgpack::sbuffer> packer(&buffer);
    packer.pack_map(properties.size());
    for(auto it = properties.begin(); it != properties.end(); ++it) {
        io::type_traits<std::string>::pack(packer, it->first);
        io::type_traits<dynamic_t>::pack(packer, it->second);
    }

    return std::string(buffer.data(), buffer.size());
}
