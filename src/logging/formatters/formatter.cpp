#include "cocaine/detail/logging/formatter.hpp"

using namespace cocaine::logging;

const char* formatter_t::level_description[] = {
    nullptr,
    "ERROR",
    "WARNING",
    "INFO",
    "DEBUG"
};

std::string
formatter_t::format_time(const std::time_t& time) const {
    char mbstr[128];
    if (std::strftime(mbstr, 128, "%c", std::localtime(&time))) {
        return std::string(mbstr);
    }
    return std::string("?");
}

const char*
formatter_t::format_level(priorities level) const {
    return level_description[level];
}

