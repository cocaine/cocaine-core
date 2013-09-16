#pragma once

#include <string>
#include <regex>
#include <vector>

#include "cocaine/api/logging/formatter.hpp"

namespace cocaine { namespace logging {

class string_formatter_t : public api::formatter_t {
    const std::regex rx;
    const std::string m_format = "[%(time)s] [%(level)s] %(source)s: %(message)s";
    const std::vector<std::string> m_keys;
    const std::string m_extracted_format;
public:
    string_formatter_t();

    std::string
    format_message(const log_property_map_t& properties) const;

private:
    static
    std::vector<std::string>
    extract_keys(const std::string& format_message, const std::regex& rx);
};

} } // namespace cocaine::logging
