#pragma once

#include "cocaine/api/logging/formatter.hpp"

namespace cocaine { namespace logging {

class json_formatter_t : public api::formatter_t {
protected:
    std::string
    format_message(const log_property_map_t& properties) const;
};

} } // namespace cocaine::logging
