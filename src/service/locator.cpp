/*
    Copyright (c) 2011-2014 Andrey Sibiryov <me@kobology.ru>
    Copyright (c) 2013-2014 Andrey Goryachev <andrey.goryachev@gmail.com>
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

#include "cocaine/detail/service/locator.hpp"

#include "cocaine/api/gateway.hpp"
#include "cocaine/api/storage.hpp"

#include "cocaine/context.hpp"

#include "cocaine/detail/actor.hpp"
#include "cocaine/detail/unique_id.hpp"

#include "cocaine/idl/streaming.hpp"

#include "cocaine/logging.hpp"
#include "cocaine/memory.hpp"

#include "cocaine/rpc/asio/channel.hpp"

#include "cocaine/rpc/session.hpp"

#include "cocaine/traits/endpoint.hpp"
#include "cocaine/traits/graph.hpp"
#include "cocaine/traits/tuple.hpp"
#include "cocaine/traits/vector.hpp"

#define BOOST_BIND_NO_PLACEHOLDERS
#include <boost/bind/bind.hpp>

using namespace boost::asio;
using namespace boost::asio::ip;

using namespace cocaine;
using namespace cocaine::io;
using namespace cocaine::service;

#include "locator/routing.inl"

struct locator_t::request_t {
    explicit
    request_t(const std::string uuid_):
        uuid(uuid_)
    { }

    io::decoder_t::message_type message;

    // Node UUID.
    const std::string uuid;
};

locator_t::locator_t(context_t& context, io_service& asio, const std::string& name, const dynamic_t& root):
    api::service_t(context, asio, name, root),
    dispatch<locator_tag>(name),
    m_context(context),
    m_log(context.log(name)),
    m_asio(asio),
    m_router(new router_t(*m_log.get()))
{
    using namespace std::placeholders;

    on<locator::resolve>(std::bind(&locator_t::resolve, this, _1));
    on<locator::connect>(std::bind(&locator_t::connect, this, _1));
    on<locator::refresh>(std::bind(&locator_t::refresh, this, _1));

    // It's here to keep the reference alive.
    const auto storage = api::storage(m_context, "core");

    try {
        auto groups = storage->find("groups", std::vector<std::string>({
            "group",
            "active"
        }));

        typedef std::map<std::string, unsigned int> group_t;

        for(auto it = groups.begin(); it != groups.end(); ++it) {
            m_router->add_group(*it, storage->get<group_t>("groups", *it));
        }
    } catch(const storage_error_t& e) {
        throw cocaine::error_t("unable to initialize the routing groups - %s", e.what());
    }

    if(root.as_object().count("discovery")) {
        const auto& cluster_conf = root.as_object().at("discovery").as_object();
        const auto& cluster_type = cluster_conf.at("type", "unspecified").as_string();
        const auto& cluster_args = cluster_conf.at("args", dynamic_t::object_t());

        COCAINE_LOG_INFO(m_log, "using '%s' for cluster discovery", cluster_type);

        m_cluster = m_context.get<api::cluster_t>(cluster_type, m_context, *this, name, cluster_args);
    }

    if(root.as_object().count("gateway")) {
        const auto& gateway_conf = root.as_object().at("gateway").as_object();
        const auto& gateway_type = gateway_conf.at("type", "unspecified").as_string();
        const auto& gateway_args = gateway_conf.at("args", dynamic_t::object_t());

        COCAINE_LOG_INFO(m_log, "using '%s' as a cluster accessor", gateway_type);

        m_gateway = m_context.get<api::gateway_t>(gateway_type, m_context, name, gateway_args);
    }
}

locator_t::~locator_t() {
    for(auto it = m_streams.begin(); it != m_streams.end(); ++it) {
        it->second.close();
    }

    m_streams.clear();
}

auto
locator_t::prototype() const -> const basic_dispatch_t& {
    return *this;
}

class locator_t::remote_client_t:
    public dispatch<event_traits<locator::connect>::upstream_type>
{
    locator_t& impl;
    const std::string uuid;

public:
    remote_client_t(locator_t& impl_, const std::string& uuid_):
        dispatch<event_traits<locator::connect>::upstream_type>(impl_.name()),
        impl(impl_),
        uuid(uuid_)
    {
        typedef io::protocol<event_traits<locator::connect>::upstream_type>::scope protocol;

        on<protocol::chunk>(std::bind(&remote_client_t::announce, this, std::placeholders::_1));
        on<protocol::choke>(std::bind(&remote_client_t::shutdown, this));
    }

private:
    void
    announce(const result_of<locator::connect>::type& dump) {
        COCAINE_LOG_INFO(impl.m_log, "remote node has been updated")(
            "uuid", uuid
        );

        auto diff = impl.m_router->update_remote(uuid, dump);

        for(auto it = diff.second.begin(); it != diff.second.end(); ++it) {
            impl.m_gateway->cleanup(uuid, it->first);
        }

        for(auto it = diff.first.begin(); it != diff.first.end(); ++it) {
            impl.m_gateway->consume(uuid, it->first, it->second);
        }
    }

    void
    shutdown() {
        COCAINE_LOG_INFO(impl.m_log, "remote node has been shut down")(
            "uuid", uuid
        );

        impl.m_remotes[uuid]->detach();
    }
};

io_service&
locator_t::asio() {
    return m_asio;
}

void
locator_t::link_node(const std::string& uuid, const std::vector<tcp::endpoint>& endpoints) {
    std::unique_ptr<channel<tcp>> channel;
    std::shared_ptr<request_t> request;

    if(!m_gateway || m_remotes.find(uuid) != m_remotes.end()) {
        return;
    }

    for(auto it = endpoints.begin(); it != endpoints.end(); ++it) {
        auto socket = std::make_unique<tcp::socket>(m_asio);

        try {
            socket->connect(*it);
        } catch(const boost::system::system_error& e) {
            continue;
        }

        request = std::make_shared<request_t>(uuid);

        channel = std::make_unique<io::channel<tcp>>(std::move(socket),
            std::bind(&locator_t::handle_read, this, std::placeholders::_1, request),
            std::bind(&locator_t::handle_sent, this, std::placeholders::_1, uuid)
        );

        COCAINE_LOG_INFO(m_log, "starting synchronization with remote node via %s", *it)(
            "uuid", uuid
        );

        break;
    }

    if(!channel) {
        std::ostringstream stream;
        std::ostream_iterator<tcp::endpoint> builder(stream, ", ");

        std::copy(endpoints.begin(), endpoints.end(), builder);

        COCAINE_LOG_ERROR(m_log, "remote node is unreachable, tried: %s", endpoints.size(), stream.str())(
            "uuid", uuid
        );

        return;
    }

    m_remotes[uuid] = std::make_shared<session_t>(
        std::move(channel),
        std::make_shared<remote_client_t>(*this, uuid)
    );

    // Start the synchronization with a random UUID.
    m_remotes[uuid]->send(encoded<locator::connect>(1, unique_id_t().string()));
    m_remotes[uuid]->recv(request->message);
}

void
locator_t::drop_node(const std::string& uuid) {
    if(!m_gateway || m_remotes.find(uuid) == m_remotes.end()) {
        return;
    }

    COCAINE_LOG_INFO(m_log, "stopping synchronization with remote node")(
        "uuid", uuid
    );

    auto removed = m_router->remove_remote(uuid);

    for(auto it = removed.begin(); it != removed.end(); ++it) {
        m_gateway->cleanup(uuid, it->first);
    }

    m_remotes[uuid]->detach();
    m_remotes.erase(uuid);
}

auto
locator_t::resolve(const std::string& name) const -> resolve_result_t {
    auto basename = m_router->select_service(name);
    auto provided = m_context.locate(basename);

    if(provided) {
        COCAINE_LOG_DEBUG(m_log, "providing service using local node")(
            "service", name
        );

        const std::vector<tcp::endpoint> endpoints = provided.get().endpoints();
        const basic_dispatch_t& prototype = provided.get().prototype();

        if(endpoints.empty()) {
            throw cocaine::error_t("service '%s' is not reachable", name);
        }

        return resolve_result_t(endpoints, prototype.versions(), prototype.protocol());
    }

    if(m_gateway) {
        return m_gateway->resolve(basename);
    } else {
        throw cocaine::error_t("service '%s' is not available", name);
    }
}

auto
locator_t::connect(const std::string& uuid) -> streamed<connect_result_t> {
    streamed<connect_result_t> stream;

    COCAINE_LOG_INFO(m_log, "connecting remote node into synchronization streams")(
        "uuid", uuid
    );

    if(!m_streams.insert({uuid, stream}).second) {
        stream.close();
    } else {
        stream.write(connect_result_t());
    }

    return stream;
}

auto
locator_t::refresh(const std::string& name) -> refresh_result_t {
    std::vector<std::string> groups;

    // It's here to keep the reference alive.
    const auto storage = api::storage(m_context, "core");

    try {
        groups = storage->find("groups", std::vector<std::string>({
            "group",
            "active"
        }));
    } catch(const storage_error_t& e) {
        throw cocaine::error_t("unable to read the routing group list - %s", e.what());
    }

    if(std::find(groups.begin(), groups.end(), name) != groups.end()) {
        typedef std::map<std::string, unsigned int> group_t;

        try {
            m_router->add_group(name, storage->get<group_t>("groups", name));
        } catch(const storage_error_t& e) {
            throw cocaine::error_t("unable to read routing group '%s' - %s", name, e.what());
        }
    } else {
        m_router->remove_group(name);
    }
}

void
locator_t::handle_read(const boost::system::error_code& ec, const std::shared_ptr<request_t>& request) {
    if(ec) {
        COCAINE_LOG_ERROR(m_log, "remote node has disconnected: [%d] %s", ec.value(), ec.message())(
            "uuid", request->uuid
        );

        return drop_node(request->uuid);
    }

    auto it = m_remotes.find(request->uuid);

    BOOST_ASSERT(it != m_remotes.end());

    try {
        it->second->invoke(request->message);
    } catch(const std::exception& e) {
        // Ignore.
    }

    it->second->recv(request->message);
}

void
locator_t::handle_sent(const boost::system::error_code& ec, const std::string& uuid) {
    if(ec) {
        COCAINE_LOG_ERROR(m_log, "remote node has disconnected: [%d] %s", ec.value(), ec.message())(
            "uuid", uuid
        );

        return drop_node(uuid);
    }
}
