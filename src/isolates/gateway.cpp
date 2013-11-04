#include <boost/filesystem.hpp>

#include "cocaine/detail/engine.hpp"
#include "cocaine/detail/engine/control.hpp"
#include "cocaine/detail/ignore.hpp"
#include "cocaine/detail/isolates/gateway.hpp"
#include "cocaine/messages.hpp"

namespace cocaine { namespace isolate {

template<>
struct gateway_cleanup_t<io::socket<io::local>> {
    static
    void
    execute(const std::string& endpoint) {
        boost::filesystem::remove(endpoint);
    }
};

} } // namespace cocaine::isolate

using namespace std::placeholders;

using namespace cocaine::engine;
using namespace cocaine::isolate;

template<typename T>
gateway_t<T>::gateway_t(io::reactor_t& reactor,
                     const std::string& endpoint,
                     handshake_callback_t callback,
                     logging::log_t&& log) :
    m_connector(reactor, endpoint),
    m_endpoint(endpoint),
    m_handshake_callback(callback),
    m_log(std::move(log))
{
    m_connector.bind(std::bind(&gateway_t::on_connection, this, std::ref(reactor), _1));
}

template<typename T>
gateway_t<T>::~gateway_t() {
    gateway_cleanup_t<T>::execute(m_endpoint);
}

template<typename T>
void
gateway_t<T>::on_connection(io::reactor_t& reactor, const std::shared_ptr<T>& socket) {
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

template<typename T>
void
gateway_t<T>::on_handshake(int fd, const io::message_t& message) {
    auto it = m_backlog.find(fd);
    BOOST_ASSERT(it != m_backlog.end());
    std::shared_ptr<io::channel<T>> channel = std::move(it->second);
    m_backlog.erase(it);

    try {
        std::string id;
        message.as<io::rpc::handshake>(id);
        try {
            m_handshake_callback(id, channel);
            m_log.debug("slave %s connected on fd %d", id, fd);
        } catch (const cocaine::error_t&) {
            m_log.warn("disconnecting an unknown slave %s on fd %d", id, fd);
        }
    } catch(const std::system_error&) {
        m_log.warn("disconnecting an incompatible slave on fd %d", fd);
    }
}

template<typename T>
void
gateway_t<T>::on_disconnect(int fd, const std::error_code& ec) {
    m_log.info("slave has disconnected during the handshake on fd %d - [%d] %s", fd, ec.value(), ec.message());
    m_backlog.erase(fd);
}

//!@note: Template definition.
namespace cocaine { namespace isolate {
template class gateway_t<io::socket<io::local>>;
} } // namespace cocaine::isolate
