#include "cocaine/logging/formatters/msgpack.hpp"

using namespace cocaine::logging;

std::string
msgpack_formatter_t::format(const cocaine::logging::log_property_map_t &properties) const {
    UNUSED(properties);
    return "1";
}
