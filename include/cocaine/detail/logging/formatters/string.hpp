#pragma once

#include <string>
#include <vector>

#include <boost/regex.hpp>

#include "cocaine/api/logging/formatter.hpp"

namespace cocaine { namespace logging { namespace formatters {

class string_t : public api::formatter_t {
    const boost::regex rx;
    const std::string m_format;
    const std::vector<std::string> m_keys;
    const std::string m_extracted_format;
public:
    string_t(const formatter_config_t& config);

    std::string
    format_message(const log_property_map_t& properties) const;

private:
    static
    std::vector<std::string>
    extract_keys(const std::string& format_message, const boost::regex& rx);
};

} } } // namespace cocaine::logging::formatters
