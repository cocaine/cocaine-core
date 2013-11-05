#ifndef COCAINE_LOG_PROPERTY_SERIALIZATION_TRAITS_HPP
#define COCAINE_LOG_PROPERTY_SERIALIZATION_TRAITS_HPP

#include "cocaine/traits.hpp"

#include "cocaine/detail/logging/property.hpp"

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

namespace cocaine { namespace io {

//!@note: This specialization is temporary. It will be replaced by andrusha97 magic dynamic class.
template<>
struct type_traits<cocaine::logging::log_property_value_t> {
    template<typename Stream>
    static inline
    void
    pack(msgpack::packer<Stream>& packer, const cocaine::logging::log_property_value_t& source) {
        pack_visitor<Stream> visitor(&packer);
        boost::apply_visitor(visitor, source);
    }

    static inline
    void
    unpack(const msgpack::object& unpacked, cocaine::logging::log_property_value_t& target) {
        switch(unpacked.type) {
        case msgpack::type::RAW:
            target = unpacked.as<std::string>();
            break;
        case msgpack::type::DOUBLE:
            target = unpacked.as<double>();
            break;
        case msgpack::type::POSITIVE_INTEGER:
            target = unpacked.as<uint64_t>();
            break;
        case msgpack::type::NEGATIVE_INTEGER:
            target = unpacked.as<int64_t>();
            break;
        case msgpack::type::BOOLEAN:
            target = unpacked.as<bool>();
            break;
        case msgpack::type::NIL:
            target = nullptr;
            break;
        default:
            throw msgpack::type_error();
        }
    }
};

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

            type_traits<
                cocaine::logging::log_property_value_t
            >::unpack(ptr->val, target[ptr->key.as<std::string>()]);
        }
    }
};

} } // namespace cocaine::io

#endif
