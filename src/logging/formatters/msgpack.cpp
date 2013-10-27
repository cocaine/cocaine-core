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

using namespace cocaine::logging::formatters;

template<typename T>
class pack_visitor : public boost::static_visitor<> {
    msgpack::packer<T>* m_packer;
public:
    pack_visitor(msgpack::packer<T>* packer) :
        m_packer(packer)
    { }

    template<typename P>
    void operator ()(const P& property) {
        m_packer->pack(property);
    }
};

msgpack_t::msgpack_t(const cocaine::formatter_config_t &config) :
    category_type(config)
{
}

std::string
msgpack_t::format_message(const log_property_map_t& properties) const {
    msgpack::sbuffer buffer;
    msgpack::packer<msgpack::sbuffer> packer(&buffer);
    pack_visitor<msgpack::sbuffer> visitor(&packer);
    packer.pack_map(properties.size());
    for (auto it = properties.begin(); it != properties.end(); ++it) {
        const std::string &name = it->first;
        const log_property_value_t& property = it->second;
        packer.pack(name);
        boost::apply_visitor(visitor, property);
    }

    return std::string(buffer.data(), buffer.size());
}
