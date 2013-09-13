
#include "cocaine/logging/formatters/string.hpp"

using namespace cocaine::logging;

string_formatter_t::string_formatter_t() :
    rx("%\\((\\w+)\\)"),
    m_keys(string_formatter_t::extract_keys(m_format, rx)),
    m_extracted_format(std::regex_replace(m_format, rx, "%"))
{
}

std::string
string_formatter_t::format(const log_property_map_t& properties) const  {
    boost::format message(m_extracted_format);
    for (auto it = m_keys.begin(); it != m_keys.end(); ++it) {
        const std::string& property_name = *it;
        auto property_it = properties.find(property_name);
        if (property_it == properties.end()) {
            throw cocaine::logging::error_t("bad format string '%s' - key '%s' was not provided", m_format, property_name);
        }
        message % property_it->second;
    }
    return message.str();
}

std::string
string_formatter_t::format_time(const std::time_t& time) const  {
    char mbstr[128];
    if (std::strftime(mbstr, 128, "%c", std::localtime(&time))) {
        return mbstr;
    }
    return "?";
}

std::vector<std::string>
string_formatter_t::extract_keys(const std::string& format, const std::regex& rx) {
    std::sregex_iterator begin(format.begin(), format.end(), rx);
    std::sregex_iterator end;
    std::vector<std::string> keys;
    keys.reserve(std::distance(begin, end));
    for (std::sregex_iterator it = begin; it != end; ++it) {
        keys.push_back((*it)[1].str());
    }

    return keys;
}
