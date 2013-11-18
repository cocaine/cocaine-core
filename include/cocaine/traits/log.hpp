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

#ifndef COCAINE_LOG_PROPERTY_SERIALIZATION_TRAITS_HPP
#define COCAINE_LOG_PROPERTY_SERIALIZATION_TRAITS_HPP

#include "cocaine/detail/logging/property.hpp"
#include "cocaine/traits/dynamic.hpp"

namespace cocaine { namespace io {

template<>
struct type_traits<cocaine::logging::properties_t> {
    template<typename Stream>
    static inline
    void
    pack(msgpack::packer<Stream>& packer, const cocaine::logging::properties_t& source) {
        std::for_each(source.begin(), source.end(), std::bind(msgpack::packer<Stream>::pack, packer));
    }

    static inline
    void
    unpack(const msgpack::object& unpacked, cocaine::logging::properties_t& target) {
        if (unpacked.type != msgpack::type::MAP) {
            throw msgpack::type_error();
        }
        msgpack::object_kv *ptr = unpacked.via.map.ptr;
        msgpack::object_kv *const end = ptr + unpacked.via.map.size;
        for(; ptr < end; ++ptr) {
            if(ptr->key.type != msgpack::type::RAW) {
                throw msgpack::type_error();
            }

            type_traits<dynamic_t>::unpack(ptr->val, target[ptr->key.as<std::string>()]);
        }
    }
};

} } // namespace cocaine::io

#endif
