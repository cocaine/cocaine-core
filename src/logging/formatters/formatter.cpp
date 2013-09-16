#include "cocaine/api/logging/formatter.hpp"

using namespace cocaine::api;

const char* formatter_t::level_description[] = {
    nullptr,
    "ERROR",
    "WARNING",
    "INFO",
    "DEBUG"
};

std::string
formatter_t::format(const std::string& message, logging::priorities level, logging::log_property_map_t&& properties) const {
    properties.emplace("time", format_time(std::time(nullptr)));
    properties.emplace("level", format_level(level));
    properties.emplace("message", message);
    return format_message(properties);
}

std::string
formatter_t::format_time(const std::time_t& time) const {
    char mbstr[128];
    if (std::strftime(mbstr, 128, "%c", std::localtime(&time))) {
        return std::string(mbstr);
    }
    return std::string("?");
}

const char*
formatter_t::format_level(logging::priorities level) const {
    return level_description[level];
}

