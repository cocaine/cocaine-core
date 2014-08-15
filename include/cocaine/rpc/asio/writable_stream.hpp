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

#ifndef COCAINE_IO_BUFFERED_WRITABLE_STREAM_HPP
#define COCAINE_IO_BUFFERED_WRITABLE_STREAM_HPP

#include "cocaine/rpc/asio/error.hpp"

#include <functional>
#include <mutex>

#include <boost/asio/io_service.hpp>
#include <boost/asio/basic_stream_socket.hpp>

namespace cocaine { namespace io {

template<class Protocol, class Encoder>
class writable_stream {
    COCAINE_DECLARE_NONCOPYABLE(writable_stream)

    static const size_t kDefaultRingSize = 65536;

    typedef boost::asio::basic_stream_socket<Protocol> channel_type;

    typedef Encoder encoder_type;
    typedef typename encoder_type::message_type message_type;

    const std::shared_ptr<channel_type> m_channel;

    // Multiple threads can simultaneously try to write their messages.
    std::vector<char> m_ring;
    std::vector<char>::difference_type m_wr_offset;

    typedef std::function<void(const boost::system::error_code&)> handler_type;

    handler_type m_handler;
    encoder_type m_encoder;

public:
    writable_stream(const std::shared_ptr<channel_type>& channel, handler_type handler):
        m_channel(channel),
        m_handler(handler)
    {
        m_ring.resize(kDefaultRingSize);
        m_wr_offset = 0;
    }

    void
    write(const message_type& message) {
        size_t sent = 0;

        if(!m_wr_offset) {
            boost::system::error_code ec;

            // There's nothing pending, so try to send the data immediately.
            sent = m_channel->write_some(
                boost::asio::buffer(message.data(), message.size()),
                ec
            );

            if(!ec && sent == message.size()) {
                m_channel->get_io_service().post(std::bind(m_handler, ec));
                return;
            }
        }

        while(m_ring.size() - m_wr_offset < message.size() - sent) {
            // Grow the ring if there's no space to fit the new message.
            m_ring.resize(m_ring.size() * 2);
        }

        // Copy the outstanding part of the message.
        std::memcpy(m_ring.data() + m_wr_offset, message.data() + sent, message.size() - sent);

        m_wr_offset += message.size() - sent;

        m_channel->get_io_service().dispatch(std::bind(&writable_stream::write_impl, this));
    }

private:
    void
    write_impl() {
        // Do something.
    }

    void
    flush(const boost::system::error_code& ec, size_t bytes_sent) {
        if(ec) {
            m_channel->get_io_service().post(std::bind(m_handler, ec));
            return;
        }

        const size_t bytes_pending = m_wr_offset - bytes_sent;

        if(bytes_pending) {
            // Compactify the ring.
            std::memmove(m_ring.data(), m_ring.data() + bytes_sent, bytes_pending);
            m_wr_offset = bytes_pending;

            m_channel->async_write_some(
                boost::asio::buffer(m_ring.data(), m_wr_offset),
                std::bind(&writable_stream::flush, this)
            );
        } else {
            m_wr_offset = 0;
        }
    }
};

}} // namespace cocaine::io

#endif
