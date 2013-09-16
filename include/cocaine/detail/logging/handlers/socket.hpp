#pragma once

#include "cocaine/api/logging/handler.hpp"

namespace cocaine { namespace logging { namespace handlers {

class socket_handler_t;
class socket_t : public api::logger_t {
    std::unique_ptr<socket_handler_t> handler;

public:
    socket_t(const config_t& config, const Json::Value& args);

    void
    emit(logging::priorities level, const std::string& message);
};

} } } // namespace cocaine::logging::handler
