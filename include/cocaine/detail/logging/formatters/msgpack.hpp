#pragma once

#include "cocaine/api/logging/formatter.hpp"

namespace cocaine { namespace logging { namespace formatters {

class msgpack_t : public api::formatter_t {
public:
    msgpack_t(const cocaine::formatter_config_t& config);

protected:
    std::string
    format_message(const log_property_map_t& properties) const;
};

} } } // namespace cocaine::logging::formatters
