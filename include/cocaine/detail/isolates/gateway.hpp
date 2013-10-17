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
    typedef std::function<bool(const std::string&, std::shared_ptr<io::channel<T>>)> handshake_callback_t;

    handshake_callback_t m_handshake_callback;

    std::unique_ptr<io::connector<io::acceptor<medium_type>>> m_connector;

    typedef std::map<int, std::shared_ptr<io::channel<T>>> backlog_t;
    backlog_t m_backlog;

    logging::log_t m_log;
public:
    gateway_t(io::reactor_t& reactor,
              handshake_callback_t callback,
              const std::string& endpoint,
              logging::log_t&& log);

protected:
    void
    on_connection(io::reactor_t& reactor, const std::shared_ptr<T>& socket);

    void
    on_handshake(int fd, const io::message_t& message);

    void
    on_disconnect(int fd, const std::error_code& ec);
};

} }
