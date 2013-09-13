#pragma once

#include <string>
#include <tuple>
#include <unordered_map>

#include <boost/variant.hpp>

namespace cocaine { namespace logging {

typedef boost::variant<int, std::string> log_property_t;
typedef std::tuple<std::string, log_property_t> log_property_tuple_t;
typedef std::unordered_map<std::string, log_property_t> log_property_map_t;

} } // namespace cocaine::loggings
