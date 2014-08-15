/*
    Copyright (c) 2011-2014 Andrey Sibiryov <me@kobology.ru>
    Copyright (c) 2011-2014 Other contributors as noted in the AUTHORS file.

    This file is part of Cocaine.

    Cocaine is free software; you can redistribute it and/or modify
    it under the terms of the GNU Lesser General Public License as published by
    the Free Software Foundation; either version 3 of the License, or
    (at your option) any later version.

    Cocaine is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU Lesser General Public License for more details.

    You should have received a copy of the GNU Lesser General Public License
    along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

#include "cocaine/detail/engine.hpp"

#include "cocaine/context.hpp"
#include "cocaine/logging.hpp"
#include "cocaine/memory.hpp"

#include "cocaine/detail/chamber.hpp"

#include "cocaine/rpc/asio/channel.hpp"

#include "cocaine/rpc/session.hpp"

using namespace boost::asio;
using namespace boost::asio::ip;

using namespace cocaine;

struct execution_unit_t::request_t {
    explicit
    request_t(int fd_):
        fd(fd_)
    { }

    io::decoder_t::message_type message;

    // Local endpoint file descriptor.
    const int fd;
};

execution_unit_t::execution_unit_t(context_t& context):
    m_log(context.log("cocaine/io-pool")),
    m_asio(std::make_shared<io_service>()),
    m_chamber(std::make_unique<io::chamber_t>("cocaine/io-pool", m_asio))
{ }

execution_unit_t::~execution_unit_t() {
    m_chamber.reset();

    for(auto it = m_sessions.begin(); it != m_sessions.end(); ++it) {
        // Synchronously close the connections.
        it->second->detach();
    }

    m_sessions.clear();
}

void
execution_unit_t::attach(const std::shared_ptr<tcp::socket>& ptr, const std::shared_ptr<const io::basic_dispatch_t>& dispatch) {
    m_asio->post(std::bind(&execution_unit_t::attach_impl, this, ptr, dispatch));
}

void
execution_unit_t::attach_impl(const std::shared_ptr<tcp::socket>& ptr, const std::shared_ptr<const io::basic_dispatch_t>& dispatch) {
    auto fd = ::dup(ptr->native_handle());

    // Make sure that the fd wasn't reused before it was actually processed for disconnection.
    BOOST_ASSERT(!m_sessions.count(fd));

    auto request = std::make_shared<request_t>(fd);

    // Copy the socket into the new reactor.
    auto channel = std::make_unique<io::channel<tcp>>(std::make_unique<tcp::socket>(
       *m_asio,
        ptr->local_endpoint().protocol(),
        fd
    ), std::bind(&execution_unit_t::handle_read, this, std::placeholders::_1, request),
       std::bind(&execution_unit_t::handle_sent, this, std::placeholders::_1, fd));

    m_sessions[fd] = std::make_shared<session_t>(std::move(channel), dispatch);
    m_sessions[fd]->recv(request->message);
}

void
execution_unit_t::detach(int fd, const boost::system::error_code& ec) {
    auto it = m_sessions.find(fd);
    auto level = (ec == error::eof ? logging::debug : logging::error);

    BOOST_ASSERT(it != m_sessions.end());

    COCAINE_LOG(m_log, level, "client has disconnected: [%d] %s", ec.value(), ec.message())(
        "endpoint", it->second->remote_endpoint(),
        "service", it->second->name()
    );

    it->second->detach();
    m_sessions.erase(it);
}

void
execution_unit_t::handle_read(const boost::system::error_code& ec, const std::shared_ptr<request_t>& ptr) {
    auto fd = ptr->fd;
    auto it = m_sessions.find(fd);
    
    BOOST_ASSERT(it != m_sessions.end());

    try {
        if(!ec) {
            COCAINE_LOG_DEBUG(m_log, "client calling service slot %d", ptr->message.type())(
                "endpoint", it->second->remote_endpoint(),
                "service", it->second->name()
            );

            it->second->invoke(ptr->message);
        } else {
            throw boost::system::system_error(ec);
        }
    } catch(const boost::system::system_error& e) {
        return detach(fd, e.code());
    } catch(const std::exception& e) {
        return detach(fd, boost::system::error_code());
    }

    it->second->recv(ptr->message);
}

void
execution_unit_t::handle_sent(const boost::system::error_code& ec, int fd) {
    if(ec) {
        return detach(fd, ec);
    }
}
