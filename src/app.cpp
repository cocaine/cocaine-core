/*
    Copyright (c) 2011-2013 Andrey Sibiryov <me@kobology.ru>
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

#include "cocaine/app.hpp"

#include "cocaine/api/driver.hpp"
#include "cocaine/api/event.hpp"
#include "cocaine/api/isolate.hpp"

#include "cocaine/asio/acceptor.hpp"
#include "cocaine/asio/reactor.hpp"
#include "cocaine/asio/local.hpp"
#include "cocaine/asio/socket.hpp"

#include "cocaine/context.hpp"

#include "cocaine/detail/actor.hpp"
#include "cocaine/detail/engine.hpp"
#include "cocaine/detail/manifest.hpp"
#include "cocaine/detail/profile.hpp"

#include "cocaine/dispatch.hpp"
#include "cocaine/logging.hpp"
#include "cocaine/memory.hpp"
#include "cocaine/messages.hpp"

#include "cocaine/rpc/channel.hpp"

#include "cocaine/traits/json.hpp"

#include <tuple>

#include <boost/bind.hpp>
#include <boost/filesystem/operations.hpp>
#include <boost/filesystem/path.hpp>

using namespace cocaine;
using namespace cocaine::engine;
using namespace cocaine::io;

namespace fs = boost::filesystem;

struct app_t::service_t:
    public implementation<io::app_tag>
{
    struct streaming_service_t:
        public implementation<io::streaming_tag>
    {
        streaming_service_t(context_t& context, const std::string& name, const api::stream_ptr_t& d):
            implementation<io::streaming_tag>(context, name),
            downstream(d)
        { }

        void
        write(const std::string& chunk) {
            downstream->write(chunk.data(), chunk.size());
        }

        void
        close() {
            downstream->close();
        }

    private:
        const api::stream_ptr_t downstream;
    };

    struct enqueue_slot_t:
        public basic_slot<io::app::enqueue>
    {
        enqueue_slot_t(app_t::service_t& self_):
            self(self_)
        { }

        virtual
        std::shared_ptr<dispatch_t>
        operator()(const msgpack::object& unpacked, const api::stream_ptr_t& upstream) {
            return io::detail::invoke<event_traits<app::enqueue>::tuple_type>::apply(
                boost::bind(&service_t::enqueue, &self, upstream, boost::arg<1>(), boost::arg<2>()),
                unpacked
            );
        }

    private:
        app_t::service_t& self;
    };

    struct write_slot_t:
        public basic_slot<io::streaming::write>
    {
        write_slot_t(const std::shared_ptr<streaming_service_t>& self_):
            self(self_)
        { }

        virtual
        std::shared_ptr<dispatch_t>
        operator()(const msgpack::object& unpacked, const api::stream_ptr_t& /* upstream */) {
            io::detail::invoke<event_traits<rpc::chunk>::tuple_type>::apply(
                boost::bind(&streaming_service_t::write, self.get(), boost::arg<1>()),
                unpacked
            );

            return self;
        }

    private:
        const std::shared_ptr<streaming_service_t> self;
    };

    service_t(context_t& context_, const std::string& name_, app_t& app_):
        implementation<io::app_tag>(context_, cocaine::format("service/%1%", name_)),
        context(context_),
        app(app_)
    {
        on<io::app::enqueue>(std::make_shared<enqueue_slot_t>(*this));
        on<io::app::info>(std::bind(&app_t::info, std::ref(app)));
    }

private:
    std::shared_ptr<dispatch_t>
    enqueue(const api::stream_ptr_t& upstream, const std::string& event, const std::string& tag) {
        api::stream_ptr_t downstream;

        if(tag.empty()) {
            downstream = app.enqueue(api::event_t(event), upstream);
        } else {
            downstream = app.enqueue(api::event_t(event), upstream, tag);
        }

        auto service = std::make_shared<streaming_service_t>(context, name(), downstream);

        service->on<io::streaming::write>(std::make_shared<write_slot_t>(service));
        service->on<io::streaming::close>(std::bind(&streaming_service_t::close, service));

        return service;
    }

private:
    context_t& context;
    app_t& app;
};

app_t::app_t(context_t& context, const std::string& name, const std::string& profile):
    m_context(context),
    m_log(new logging::log_t(context, cocaine::format("app/%1%", name))),
    m_manifest(new manifest_t(context, name)),
    m_profile(new profile_t(context, profile))
{
    auto isolate = m_context.get<api::isolate_t>(
        m_profile->isolate.type,
        m_context,
        m_manifest->name,
        m_profile->isolate.args
    );

    if(m_manifest->source() != sources::cache) {
        isolate->spool();
    }

    try {
        m_engine_control = std::make_unique<engine::control_t>();
        auto engine_socket = m_engine_control->get_engine_socket();
        m_engine.reset(new engine_t(m_context, engine_socket, *m_manifest, *m_profile));
    } catch(const std::system_error& e) {
        throw cocaine::error_t(
            "unable to initialize the engine - %s - [%d] %s",
            e.what(),
            e.code().value(),
            e.code().message()
        );
    }
}

app_t::~app_t() {
    // Empty.
}

void
app_t::start() {
    COCAINE_LOG_INFO(m_log, "starting the engine");

    auto drivers = driver_map_t();

    if(!m_manifest->drivers.empty()) {
        COCAINE_LOG_DEBUG(
            m_log,
            "starting %llu %s",
            m_manifest->drivers.size(),
            m_manifest->drivers.size() == 1 ? "driver" : "drivers"
        );

        api::category_traits<api::driver_t>::ptr_type driver;

        for(auto it = m_manifest->drivers.begin(); it != m_manifest->drivers.end(); ++it) {
            const std::string name = cocaine::format(
                "%s/%s",
                m_manifest->name,
                it->first
            );

            COCAINE_LOG_DEBUG(m_log, "starting driver '%s', type: %s", it->first, it->second.type);

            try {
                driver = m_context.get<api::driver_t>(
                    it->second.type,
                    m_context,
                    m_engine->reactor(),
                    *this,
                    name,
                    it->second.args
                );
            } catch(const cocaine::error_t& e) {
                throw cocaine::error_t("unable to initialize the '%s' driver - %s", name, e.what());
            } catch(...) {
                throw cocaine::error_t("unable to initialize the '%s' driver - unknown exception", name);
            }

            drivers[it->first] = std::move(driver);
        }
    }


    // We can safely swap the current driver set now.
    m_drivers.swap(drivers);

    // Start the engine thread.
    m_engine_thread = std::move(std::thread(&engine_t::run, m_engine.get()));

    COCAINE_LOG_DEBUG(m_log, "starting the invocation service");

    // Publish the app service.
    m_context.attach(m_manifest->name, std::make_unique<actor_t>(
        m_context,
        std::make_shared<reactor_t>(),
        std::unique_ptr<dispatch_t>(new app_t::service_t(m_context, m_manifest->name, *this))
    ));

    COCAINE_LOG_INFO(m_log, "the engine has started");
}

void
app_t::stop() {
    COCAINE_LOG_INFO(m_log, "stopping the engine");

    if(!m_manifest->local) {
        // Destroy the app service.
        m_context.detach(m_manifest->name);
    }
    m_engine_control->make_request<io::control::terminate, io::control::terminate>()->invoke();
    m_engine_thread.join();

    // NOTE: Stop the drivers, so that there won't be any open
    // sockets and so on while the engine is stopped.
    m_drivers.clear();

    // NOTE: Destroy the engine last, because it holds the only
    // reference to the reactor which drivers use.
    m_engine.reset();

    COCAINE_LOG_INFO(m_log, "the engine has stopped");
}

Json::Value
app_t::info() const {
    Json::Value info(Json::objectValue);

    if(!m_engine_thread.joinable()) {
        info["error"] = "the engine is not active";
        return info;
    }

    try {
        // Blocks until either the response or timeout happens.
        m_engine_control->make_request<io::control::info, io::control::report>(defaults::control_timeout)->invoke(info);
    } catch(const cocaine::error_t&) {
        info["error"] = "the engine is unresponsive";
        return info;
    }

    info["profile"] = m_profile->name;

    for(auto it = m_drivers.begin(); it != m_drivers.end(); ++it) {
        info["drivers"][it->first] = it->second->info();
    }

    return info;
}

std::shared_ptr<api::stream_t>
app_t::enqueue(const api::event_t& event, const std::shared_ptr<api::stream_t>& upstream) {
    return m_engine->enqueue(event, upstream);
}

std::shared_ptr<api::stream_t>
app_t::enqueue(const api::event_t& event, const std::shared_ptr<api::stream_t>& upstream, const std::string& tag) {
    return m_engine->enqueue(event, upstream, tag);
}
