#include "cocaine/logging/formatter.hpp"

using namespace cocaine::logging;

const char* formatter_t::level_description[] = {
    nullptr,
    "ERROR",
    "WARNING",
    "INFO",
    "DEBUG"
};

void
formatter_t::set_property(const std::string& name, const log_property_t& property) {
    m_properties.emplace(name, property);
}

std::string
formatter_t::format_time(const std::time_t& time) const {
    char mbstr[128];
    if (std::strftime(mbstr, 128, "%c", std::localtime(&time))) {
        return mbstr;
    }
    return "?";
}

const char*
formatter_t::format_level(priorities level) const {
    return level_description[level];
}

