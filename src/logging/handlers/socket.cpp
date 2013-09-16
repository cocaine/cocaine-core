#include "cocaine/asio/resolver.hpp"
#include "cocaine/asio/socket.hpp"
#include "cocaine/asio/tcp.hpp"
#include "cocaine/asio/udp.hpp"

#include "cocaine/detail/logging/handlers/socket.hpp"

namespace cocaine { namespace logger {
class writer_t {
public:
    virtual
    void
    resolve(const std::string& host, std::uint16_t port) = 0;

    virtual
    void
    write(const char* data, std::size_t size) = 0;
};

template<typename T>
class writer_impl_t : public writer_t {
    std::unique_ptr<cocaine::io::socket<T>> m_socket;
public:
    void
    write(const char *data, std::size_t size) {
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

} } // namespace cocaine::logger

using namespace cocaine::logger;

class writer_factory {
public:
    static
    writer_t*
    get(const std::string& protocol) {
        if (protocol == "tcp") {
            return new writer_impl_t<cocaine::io::tcp>;
        } else if (protocol == "udp") {
            return new writer_impl_t<cocaine::io::udp>;
        }

        throw cocaine::error_t("no '%s' protocol available for socket handers", protocol);
    }
};

socket_handler_t::socket_handler_t(const cocaine::config_t& config, const Json::Value& args) :
    category_type(config, args),
    writer(writer_factory::get(args.get("protocol", "udp").asString()))
{
    if(args["port"].empty()) {
        throw cocaine::error_t("no logging server port has been specified");
    }

    const auto host = args.get("host", "127.0.0.1").asString();
    const auto port = args["port"].asUInt();

    writer->resolve(host, port);
}

void
socket_handler_t::emit(logging::priorities level, const std::string& message) {
    UNUSED(level);
    writer->write(message.c_str(), message.size());
}
