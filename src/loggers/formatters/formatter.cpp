#include "cocaine/logging/formatter.hpp"

using namespace cocaine::logging;

const char* formatter_t::level_description[] = {
    nullptr,
    "ERROR",
    "WARNING",
    "INFO",
    "DEBUG"
};

void formatter_t::set_property(const std::string &name, const log_property_t &property) {
    m_properties.emplace(name, property);
}

const char* formatter_t::format_level(priorities level) const {
    return level_description[level];
}

