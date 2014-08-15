/*
    Copyright (c) 2011-2014 Andrey Sibiryov <me@kobology.ru>
    Copyright (c) 2011-2014 Other contributors as noted in the AUTHORS file.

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

#ifndef COCAINE_IO_ENCODER_HPP
#define COCAINE_IO_ENCODER_HPP

#include "cocaine/rpc/protocol.hpp"

#include "cocaine/traits.hpp"
#include "cocaine/traits/tuple.hpp"

namespace cocaine { namespace io {

struct encoder_t;

namespace aux {

struct encoded_message_t {
    const char*
    data() const {
        return buffer.data();
    }

    size_t
    size() const {
        return buffer.size();
    }

protected:
    msgpack::sbuffer buffer;
};

} // namespace aux

template<class Event>
struct encoded:
    public aux::encoded_message_t
{
    template<typename... Args>
    encoded(uint64_t span, Args&&... args) {
        typedef event_traits<Event> traits;

        msgpack::packer<msgpack::sbuffer> packer(buffer);

        packer.pack_array(3);

        packer.pack_uint64(span);
        packer.pack_uint32(traits::id);

        typedef typename traits::tuple_type tuple_type;

        type_traits<tuple_type>::pack(packer, std::forward<Args>(args)...);
    }
};

struct encoder_t {
    typedef aux::encoded_message_t message_type;
};

}} // namespace cocaine::io

#endif