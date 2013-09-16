#include <json/json.h>

#include "cocaine/detail/logging/formatters/json.hpp"

using namespace cocaine::logging::formatters;

class json_visitor : public boost::static_visitor<> {
    Json::Value& root;
public:
    json_visitor(Json::Value& root) :
        root(root)
    {}

    template<typename P>
    void operator ()(const std::string& name, const P& property) {
        root[name] = property;
    }
};

json_t::json_t(const cocaine::formatter_config_t& config) :
    api::formatter_t(config)
{
}

std::string
json_t::format_message(const log_property_map_t& properties) const {
    Json::Value root;
    json_visitor visitor(root);
    for (auto it = properties.begin(); it != properties.end(); ++it) {
        boost::variant<std::string> name = it->first;
        const log_property_t& property = it->second;
        boost::apply_visitor(visitor, name, property);
    }

    Json::FastWriter writer;
    return writer.write(root);
}
