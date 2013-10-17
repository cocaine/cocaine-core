#pragma once

#include <unordered_map>

#include "cocaine/asio/acceptor.hpp"
#include "cocaine/asio/connector.hpp"
#include "cocaine/asio/local.hpp"
#include "cocaine/logging.hpp"
#include "cocaine/rpc/channel.hpp"

namespace cocaine { namespace isolate {

template<class T>
struct gateway_cleanup_t;

template<typename T>
class gateway_t {
    typedef typename T::medium_type medium_type;
    typedef std::function<void(const std::string&, std::shared_ptr<io::channel<T>>)> handshake_callback_t;
    typedef std::unordered_map<int, std::shared_ptr<io::channel<T>>> backlog_t;

    io::connector<io::acceptor<medium_type>> m_connector;
    const std::string m_endpoint;
    const handshake_callback_t m_handshake_callback;
    backlog_t m_backlog;
    logging::log_t m_log;
public:
    gateway_t(io::reactor_t& reactor,
              const std::string& endpoint,
              handshake_callback_t callback,
              logging::log_t&& log);
   ~gateway_t();

protected:
    void
    on_connection(io::reactor_t& reactor, const std::shared_ptr<T>& socket);

    void
    on_handshake(int fd, const io::message_t& message);

    void
    on_disconnect(int fd, const std::error_code& ec);
};

} }
