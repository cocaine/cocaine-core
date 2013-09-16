#pragma once

#include "cocaine/api/logging/handler.hpp"

namespace cocaine { namespace logger {

class writer_t {
public:
    virtual
    void
    resolve(const std::string& host, std::uint16_t port) = 0;

    virtual
    void
    write(const char* data, std::size_t size) = 0;
};

class writer_t;
class socket_handler_t : public api::logger_t {
public:
    socket_handler_t(const config_t& config, const Json::Value& args);

    void
    emit(logging::priorities level, const std::string& message);

private:
    std::unique_ptr<writer_t> writer;
};

} } // namespace cocaine::logger
