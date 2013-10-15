#include "cocaine/detail/engine.hpp"
#include "cocaine/detail/isolates/manager.hpp"

using namespace std::placeholders;

using namespace cocaine::engine;
using namespace cocaine::isolate;

connection_manager_t::connection_manager_t(engine_t* engine,
                                           io::reactor_t& reactor,
                                           const std::string& endpoint,
                                           std::shared_ptr<T> socket,
                                           logging::log_t&& log) :
    m_engine(engine),
    m_reactor(reactor),
    m_connector(new io::connector<io::acceptor<medium_type>>(m_reactor, endpoint)),
    m_channel(new io::channel<T>(m_reactor, socket)),
    m_log(std::move(log))
{
    m_connector->bind(std::bind(&connection_manager_t::on_connection, this, _1));

    m_channel->rd->bind(std::bind(&connection_manager_t::on_control, this, _1), ignore());
    m_channel->wr->bind(ignore());
}

void connection_manager_t::on_connection(const std::shared_ptr<T>& socket) {
    const int fd = socket->fd();
    m_log.debug("initiating a slave handshake on fd %d", fd);

    auto channel = std::make_shared<io::channel<io::socket<io::local>>>(m_reactor, socket);
    channel->rd->bind(
        std::bind(&connection_manager_t::on_handshake,  this, fd, _1),
        std::bind(&connection_manager_t::on_disconnect, this, fd, _1)
    );
    channel->wr->bind(
        std::bind(&connection_manager_t::on_disconnect, this, fd, _1)
    );

    m_backlog[fd] = channel;
}

void connection_manager_t::on_handshake(int fd, const io::message_t& message) {
    auto it = m_backlog.find(fd);
    BOOST_ASSERT(it != m_backlog.end());
    std::shared_ptr<io::channel<T>> channel = it->second;
    m_backlog.erase(it);

    try {
        std::string id;
        message.as<io::rpc::handshake>(id);
        if (m_engine->bind_slave(id, channel)) {
            m_log.debug("slave %s connected on fd %d", id, fd);
        } else {
            m_log.warn("disconnecting an unknown slave %s on fd %d", id, fd);
        }
    } catch(const std::system_error&) {
        m_log.warn("disconnecting an incompatible slave on fd %d", fd);
    }
}

void connection_manager_t::on_disconnect(int fd, const std::error_code& ec) {
    m_log.info("slave has disconnected during the handshake on fd %d - [%d] %s", fd, ec.value(), ec.message());
    m_backlog.erase(fd);
}

void connection_manager_t::on_control(const io::message_t& message) {
    switch(message.id()) {
    case io::event_traits<io::control::report>::id: {
        Json::Value info = m_engine->collect();
        m_channel->wr->write<io::control::info>(0UL, info);
        break;
    }
    case io::event_traits<io::control::terminate>::id: {
        m_engine->terminate();
        m_channel->wr->write<io::control::terminate>(0UL);
        break;
    }
    default:
        m_log.error("dropping unknown type %d control message", message.id());
    }
}
