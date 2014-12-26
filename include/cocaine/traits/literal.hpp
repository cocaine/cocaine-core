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

#ifndef COCAINE_LITERAL_SERIALIZATION_TRAITS_HPP
#define COCAINE_LITERAL_SERIALIZATION_TRAITS_HPP

#include "cocaine/detail/service/node/forwards.hpp"

#include "cocaine/traits.hpp"

namespace cocaine { namespace io {

template<>
struct type_traits<raw_t> {
    template<class Stream>
    static inline
    void
    pack(msgpack::packer<Stream>& target, const raw_t& source) {
        target.pack(source.data);
    }

    static inline
    void
    unpack(const msgpack::object& source, raw_t& target) {
        target.data = source;
    }
};

// This magic specialization allows to pack string literals. It packs only the meaningful bytes,
// trailing zero is dropped. Unpacking is intentionally prohibited as it might force us to silently
// drop characters if the buffer is not long enough.
template<size_t N>
struct type_traits<char[N]> {
    template<class Stream>
    static inline
    void
    pack(msgpack::packer<Stream>& target, const char(&source)[N]) {
        target.pack_raw(N - 1);
        target.pack_raw_body(source, N - 1);
    }
};

}} // namespace cocaine::io

#endif
