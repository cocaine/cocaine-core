#pragma once

#include "cocaine/asio/acceptor.hpp"
#include "cocaine/asio/connector.hpp"
#include "cocaine/asio/local.hpp"
#include "cocaine/logging.hpp"
#include "cocaine/rpc/channel.hpp"

namespace cocaine { namespace isolate {

class gateway_t {
    typedef io::socket<io::local> T;
    typedef T::medium_type medium_type;

    engine::engine_t& m_engine;

    std::unique_ptr<io::connector<io::acceptor<medium_type>>> m_connector;
    std::unique_ptr<io::channel<io::socket<io::local>>> m_channel;
    logging::log_t m_log;

    typedef std::map<int, std::shared_ptr<io::channel<T>>> backlog_t;
    backlog_t m_backlog;
public:
    gateway_t(engine::engine_t& engine,
              io::reactor_t& reactor,
              const std::string& endpoint,
              std::shared_ptr<io::socket<io::local>> engine_socket,
              logging::log_t&& log);

protected:
    virtual
    void
    on_connection(io::reactor_t& reactor, const std::shared_ptr<T>& socket);

    virtual
    void
    on_handshake(int fd, const io::message_t& message);

    virtual
    void
    on_disconnect(int fd, const std::error_code& ec);

    void
    on_control(const io::message_t& message);
};

} }
