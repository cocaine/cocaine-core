#pragma once

#include "cocaine/detail/logging/formatter.hpp"

namespace cocaine { namespace logging {

class msgpack_formatter_t : public formatter_t {
protected:
    std::string
    format_message(const log_property_map_t& properties) const;
};

} }
