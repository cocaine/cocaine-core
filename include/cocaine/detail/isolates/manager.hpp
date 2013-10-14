#pragma once

#include <ev++.h>
#include "cocaine/asio/acceptor.hpp"
#include "cocaine/asio/connector.hpp"
#include "cocaine/asio/local.hpp"
#include "cocaine/detail/engine.hpp"
#include "cocaine/detail/manifest.hpp"
#include "cocaine/detail/ignore.hpp"
#include "cocaine/logging.hpp"
#include "cocaine/memory.hpp"
#include "cocaine/messages.hpp"
#include "cocaine/rpc/channel.hpp"
#include "cocaine/rpc/message.hpp"

namespace cocaine { namespace api {

class isolate_connector_t {
    engine::engine_t* engine;

    io::reactor_t& m_reactor;
    std::unique_ptr<io::connector<io::acceptor<io::local>>> m_connector;
    std::unique_ptr<io::channel<io::socket<io::local>>> m_channel;
    std::shared_ptr<logging::log_t> m_log;

    typedef std::map<int, std::shared_ptr<io::channel<io::socket<io::local>>>> backlog_t;
    backlog_t m_backlog;
public:
    isolate_connector_t(engine::engine_t* engine,
                        io::reactor_t& reactor,
                        std::shared_ptr<logging::log_t> log) :
        engine(engine),
        m_reactor(reactor),
        m_log(log)
    {}

    void init(const engine::manifest_t& manifest,
              const std::shared_ptr<io::socket<io::local>>& control)
    {
        const auto endpoint = io::local::endpoint(manifest.endpoint);

        m_connector.reset(new io::connector<io::acceptor<io::local>>(
            m_reactor,
            std::make_unique<io::acceptor<io::local>>(endpoint)
        ));

        m_connector->bind(
            std::bind(&isolate_connector_t::on_connection, this, std::placeholders::_1)
        );

        m_channel.reset(new io::channel<io::socket<io::local>>(
            m_reactor,
            control
        ));

        m_channel->rd->bind(
            std::bind(&isolate_connector_t::on_control, this, std::placeholders::_1),
            ignore()
        );

        m_channel->wr->bind(ignore());
    }

protected:
    void
    on_connection(const std::shared_ptr<io::socket<io::local>>& socket) {
        const int fd = socket->fd();

        COCAINE_LOG_DEBUG(m_log, "initiating a slave handshake on fd %d", fd);

        auto channel = std::make_shared<io::channel<io::socket<io::local>>>(m_reactor, socket);

        channel->rd->bind(
            std::bind(&isolate_connector_t::on_handshake,  this, fd, std::placeholders::_1),
            std::bind(&isolate_connector_t::on_disconnect, this, fd, std::placeholders::_1)
        );

        channel->wr->bind(
            std::bind(&isolate_connector_t::on_disconnect, this, fd, std::placeholders::_1)
        );

        m_backlog[fd] = channel;
    }

    void
    on_handshake(int fd, const io::message_t& message) {
        std::string id;
        backlog_t::mapped_type channel_ = m_backlog[fd];

        // Pop the channel.
        m_backlog.erase(fd);

        try {
            message.as<io::rpc::handshake>(id);
        } catch(const std::system_error& e) {
            COCAINE_LOG_WARNING(m_log, "disconnecting an incompatible slave on fd %d", fd);
            return;
        }

        try {
            auto it = engine->find(id);
            COCAINE_LOG_DEBUG(m_log, "slave %s connected on fd %d", id, fd);
            it->second->bind(channel_);
        } catch (const cocaine::error_t& ) {
            COCAINE_LOG_WARNING(m_log, "disconnecting an unknown slave %s on fd %d", id, fd);
        }
    }

    void
    on_disconnect(int fd, const std::error_code& ec) {
        COCAINE_LOG_INFO(
            m_log,
            "slave has disconnected during the handshake on fd %d - [%d] %s",
            fd,
            ec.value(),
            ec.message()
        );

        m_backlog.erase(fd);
    }

    void
    on_control(const io::message_t& message) {
        switch(message.id()) {
        case io::event_traits<io::control::report>::id: {
            Json::Value info = engine->collect();
            m_channel->wr->write<io::control::info>(0UL, info);
        } break;
        case io::event_traits<io::control::terminate>::id: {
            engine->migrate_to_stopping();
            m_channel->wr->write<io::control::terminate>(0UL);
        } break;
        default:
            COCAINE_LOG_ERROR(m_log, "dropping unknown type %d control message", message.id());
        }
    }
};

} }
