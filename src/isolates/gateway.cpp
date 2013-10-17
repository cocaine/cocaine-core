#include "cocaine/detail/engine.hpp"
#include "cocaine/detail/engine/control.hpp"
#include "cocaine/detail/ignore.hpp"
#include "cocaine/detail/isolates/gateway.hpp"
#include "cocaine/messages.hpp"

using namespace std::placeholders;

using namespace cocaine::engine;
using namespace cocaine::isolate;

gateway_t::gateway_t(io::reactor_t& reactor,
                     handshake_callback_t callback,
                     const std::string& endpoint,
                     logging::log_t&& log) :
    m_handshake_callback(callback),
    m_connector(new io::connector<io::acceptor<medium_type>>(reactor, endpoint)),
    m_log(std::move(log))
{
    m_connector->bind(std::bind(&gateway_t::on_connection, this, std::ref(reactor), _1));
}

void gateway_t::on_connection(io::reactor_t& reactor, const std::shared_ptr<T>& socket) {
    const int fd = socket->fd();
    m_log.debug("initiating a slave handshake on fd %d", fd);

    auto channel = std::make_shared<io::channel<T>>(reactor, socket);
    channel->rd->bind(
        std::bind(&gateway_t::on_handshake,  this, fd, _1),
        std::bind(&gateway_t::on_disconnect, this, fd, _1)
    );
    channel->wr->bind(
        std::bind(&gateway_t::on_disconnect, this, fd, _1)
    );

    m_backlog[fd] = channel;
}

void gateway_t::on_handshake(int fd, const io::message_t& message) {
    auto it = m_backlog.find(fd);
    BOOST_ASSERT(it != m_backlog.end());
    std::shared_ptr<io::channel<T>> channel = std::move(it->second);
    m_backlog.erase(it);

    try {
        std::string id;
        message.as<io::rpc::handshake>(id);
        if (m_handshake_callback(id, channel)) {
            m_log.debug("slave %s connected on fd %d", id, fd);
        } else {
            m_log.warn("disconnecting an unknown slave %s on fd %d", id, fd);
        }
    } catch(const std::system_error&) {
        m_log.warn("disconnecting an incompatible slave on fd %d", fd);
    }
}

void gateway_t::on_disconnect(int fd, const std::error_code& ec) {
    m_log.info("slave has disconnected during the handshake on fd %d - [%d] %s", fd, ec.value(), ec.message());
    m_backlog.erase(fd);
}
