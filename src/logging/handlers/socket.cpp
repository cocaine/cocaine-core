/*
    Copyright (c) 2013 Evgeny Safronov <division494@gmail.com>
    Copyright (c) 2011-2013 Other contributors as noted in the AUTHORS file.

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

#include "cocaine/asio/resolver.hpp"
#include "cocaine/asio/socket.hpp"
#include "cocaine/asio/tcp.hpp"
#include "cocaine/asio/udp.hpp"

#include "cocaine/detail/logging/handlers/socket.hpp"

namespace cocaine { namespace logging { namespace handlers {

class socket_handler_t {
public:
    virtual
    void
    resolve(const std::string& host, std::uint16_t port) = 0;

    virtual
    void
    write(const char* data, std::size_t size) = 0;
};

template<typename T>
class socket_handler_impl_t : public socket_handler_t {
    std::unique_ptr<cocaine::io::socket<T>> m_socket;

public:
    void
    write(const char* data, std::size_t size) {
        std::error_code ec;
        m_socket->write(data, size, ec);
    }

    void
    resolve(const std::string& host, std::uint16_t port) {
        m_socket.reset(resolve_endpoint(host, port));
    }

private:
    cocaine::io::socket<T>*
    resolve_endpoint(const std::string& host, std::uint16_t port) const {
        std::vector<typename T::endpoint> endpoints;

        try {
            endpoints = cocaine::io::resolver<T>::query(host, port);
        } catch(const std::system_error& e) {
            throw cocaine::error_t("unable to resolve any logging server endpoints - [%d] %s", e.code().value(), e.code().message());
        }

        for(auto it = endpoints.begin(); it != endpoints.end(); ++it) {
            try {
                return new cocaine::io::socket<T>(*it);
            } catch(const std::system_error&) {
            }
        }

        throw cocaine::error_t("unable to connect to '%s:%d'", host, port);
    }
};

} } } // namespace cocaine::logging::handlers

using namespace cocaine::logging::handlers;

class socket_handler_factory {
public:
    static
    socket_handler_t*
    get(const std::string& protocol) {
        if(protocol == "tcp") {
            return new socket_handler_impl_t<cocaine::io::tcp>;
        } else if(protocol == "udp") {
            return new socket_handler_impl_t<cocaine::io::udp>;
        }

        throw cocaine::error_t("no '%s' protocol available for log socket handler", protocol);
    }
};

socket_t::socket_t(const dynamic_t& args) :
    category_type(args),
    handler(socket_handler_factory::get(args.as_object().at("protocol", "udp").as_string()))
{
    if(args.as_object().at("port").is_null()) {
        throw cocaine::error_t("no logging server port has been specified");
    }

    const auto host = args.as_object().at("host", "127.0.0.1").as_string();
    const auto port = args.as_object().at("port").as_uint();

    handler->resolve(host, port);
}

void
socket_t::emit(logging::priorities /*level*/, const std::string& message) {
    handler->write(message.c_str(), message.size());
}
