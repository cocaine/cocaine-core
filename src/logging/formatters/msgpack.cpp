#include <msgpack.hpp>

#include "cocaine/detail/logging/formatters/msgpack.hpp"

using namespace cocaine::logging;

template<typename T>
class pack_visitor : public boost::static_visitor<> {
    msgpack::packer<T>* m_packer;
public:
    pack_visitor(msgpack::packer<T>* packer) :
        m_packer(packer)
    {}

    template<typename P>
    void operator ()(const P& property) {
        m_packer->pack(property);
    }
};

std::string
msgpack_formatter_t::format_message(const cocaine::logging::log_property_map_t &properties) const {
    msgpack::sbuffer buffer;
    msgpack::packer<msgpack::sbuffer> packer(&buffer);
    pack_visitor<msgpack::sbuffer> visitor(&packer);
    packer.pack_map(properties.size());
    for (auto it = properties.begin(); it != properties.end(); ++it) {
        const std::string &name = it->first;
        const log_property_t& property = it->second;
        packer.pack(name);
        boost::apply_visitor(visitor, property);
    }

    return std::string(buffer.data(), buffer.size());
}
