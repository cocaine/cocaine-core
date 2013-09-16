#pragma once

#include <string>
#include <tuple>
#include <unordered_map>

#include <boost/variant.hpp>

namespace cocaine { namespace logging {

typedef boost::variant<int, std::string> log_property_t;
typedef std::tuple<std::string, log_property_t> log_property_tuple_t;
typedef std::unordered_map<std::string, log_property_t> log_property_map_t;

namespace property {

inline
logging::log_property_tuple_t
make(const std::string& name, const logging::log_property_t& property) {
    return std::make_tuple(name, property);
}

template<typename... Args>
void
extract(log_property_map_t*) {
    return;
}

template<typename... Args>
void
extract(log_property_map_t* properties, const log_property_tuple_t& property, const Args&... args) {
    properties->emplace(std::get<0>(property), std::get<1>(property));
    extract(properties, args...);
}

template<typename Arg, typename... Args>
void
extract(log_property_map_t* properties, const Arg&, const Args&... args) {
    extract(properties, args...);
}

} } } // namespace cocaine::logging::property
