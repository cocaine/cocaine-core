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

#ifndef COCAINE_CONTEXT_HPP
#define COCAINE_CONTEXT_HPP

#include "cocaine/common.hpp"

#include "cocaine/dynamic/dynamic.hpp"

#include "cocaine/locked_ptr.hpp"
#include "cocaine/repository.hpp"

#include <blackhole/blackhole.hpp>

#include <asio/ip/address.hpp>

namespace cocaine {

// Configuration

struct config_t {
    config_t(const std::string& source);

    static
    int
    versions();

public:
    struct {
        std::string plugins;
        std::string runtime;
    } path;

    struct {
        // An endpoint where all the services will be bound. Note that binding on [::] will bind on
        // 0.0.0.0 too as long as the "net.ipv6.bindv6only" sysctl is set to 0 (default).
        asio::ip::address endpoint;

        // Local hostname. In case it can't be automatically detected by resolving a CNAME for the
        // contents of /etc/hostname via the default system resolver, it can be configured manually.
        std::string hostname;

        // I/O thread pool size.
        size_t pool;

        struct {
            // Pinned ports for static service port allocation.
            std::map<std::string, port_t> pinned;

            // Port range to populate the dynamic port pool for service port allocation.
            std::tuple<port_t, port_t> shared;
        } ports;
    } network;

    struct logging_t {
        struct logger_t {
            logging::priorities verbosity;
            std::string timestamp;
            blackhole::log_config_t config;
        };

        std::map<std::string, logger_t> loggers;
    } logging;

    struct component_t {
        std::string type;
        dynamic_t   args;
    };

    typedef std::map<std::string, component_t> component_map_t;
    typedef std::vector<std::pair<std::string, component_t>> components_t;

    struct component_order_t {
        bool
        operator()(const components_t::value_type& lhs, const components_t::value_type& rhs) const {
            if(lhs.second.type != "locator" && rhs.second.type != "locator") {
                return lhs.second.type < rhs.second.type;
            }
            // Locator always goes after non-locator
            else if(rhs.second.type == "locator" && lhs.second.type != "locator") {
                return true;
            }
            else {
                return false;
            }
        }
    };

    components_t services;
    component_map_t storages;

#ifdef COCAINE_ALLOW_RAFT
    bool create_raft_cluster;
#endif
};

// Dynamic port mapper

class port_mapping_t {
    // Pinned service ports.
    std::map<std::string, port_t> const m_pinned;

    // Ports available for dynamic allocation.
    std::deque<port_t> m_shared;
    std::mutex m_mutex;

    // Ports currently in use.
    std::map<std::string, port_t> m_in_use;

public:
    explicit
    port_mapping_t(const config_t& config);

    // Modifiers

    port_t
    assign(const std::string& name);

    void
    retain(const std::string& name);
};

// Context

class actor_t;
class execution_unit_t;

// This class allows to register callbacks and invoke tham independently.
// On invoke all registered callbacks with valid dependee will be invoked and invocation parameter
// will be stored as weak_ptr.
// If parameter is still valid on new callback addition - newly added callback will be invoked with that parameter.
// Only one argument or void is allowed for simplicity of implementation
template<class T>
struct signal_t {

    typedef std::function<void(const T&)> callback_type;

    signal_t() :
        //Placeholder for callbacks without any dependencies
        default_dependee(new int(42))
    {}

    void
    operator()(const std::shared_ptr<T>& arg) {
        std::lock_guard<std::mutex> guard(mutex);
        for(size_t i = 0; i < callbacks.size(); i++) {
            auto lifetime = callbacks[i].first.lock();
            if(lifetime) {
                callbacks[i].second(*arg);
            }
        }
        invocation_args.push_back(arg);
    }

    void
    connect(callback_type cb) {
        std::lock_guard<std::mutex> guard(mutex);
        for(size_t i = 0; i < invocation_args.size(); i++) {
            auto arg = invocation_args[i].lock();
            if(arg) {
                cb(*arg);
            }
        }
        callbacks.push_back(std::make_pair(std::weak_ptr<void>(default_dependee), cb));
    }

    template<class Dependee>
    void
    connect(callback_type cb, std::shared_ptr<Dependee> dependee) {
        std::lock_guard<std::mutex> guard(mutex);
        for(size_t i = 0; i < invocation_args.size(); i++) {
            auto arg = invocation_args[i].lock();
            if(arg) {
                cb(*arg);
            }
        }
        callbacks.push_back(std::make_pair(std::weak_ptr<void>(dependee), cb));
    }

private:
    std::mutex mutex;
    std::vector<std::weak_ptr<T>> invocation_args;
    std::vector<std::pair<std::weak_ptr<void>, callback_type>> callbacks;
    std::shared_ptr<int> default_dependee;
};

template<>
struct signal_t<void> {

    typedef std::function<void()> callback_type;

    signal_t() :
        //Placeholder for callbacks without any dependencies
        invocations_cnt(0),
        default_dependee(new int(42))
    {}

    void
    operator()() {
        std::lock_guard<std::mutex> guard(mutex);
        for(size_t i = 0; i < callbacks.size(); i++) {
            auto lifetime = callbacks[i].first.lock();
            if(lifetime) {
                callbacks[i].second();
            }
        }
        invocations_cnt++;
    }

    void
    connect(callback_type cb) {
        std::lock_guard<std::mutex> guard(mutex);
        for(size_t i = 0; i < invocations_cnt; i++) {
            cb();
        }
        callbacks.push_back(std::make_pair(std::weak_ptr<void>(default_dependee), cb));
    }

    template<class Dependee>
    void
    connect(callback_type cb, std::shared_ptr<Dependee> dependee) {
        std::lock_guard<std::mutex> guard(mutex);
        for(size_t i = 0; i < invocations_cnt; i++) {
            cb();
        }
        callbacks.push_back(std::make_pair(std::weak_ptr<void>(dependee), cb));
    }

private:
    std::mutex mutex;
    size_t invocations_cnt;
    std::vector<std::pair<std::weak_ptr<void>, callback_type>> callbacks;
    std::shared_ptr<int> default_dependee;
};

class context_t {
    COCAINE_DECLARE_NONCOPYABLE(context_t)

    typedef std::deque<std::pair<std::string, std::shared_ptr<actor_t>>> service_list_t;

    // TODO: There was an idea to use the Repository to enable pluggable sinks and whatever else for
    // for the Blackhole, when all the common stuff is extracted to a separate library.
    std::unique_ptr<logging::logger_t> m_logger;

    // NOTE: This is the first object in the component tree, all the other dynamic components, be it
    // storages or isolates, have to be declared after this one.
    std::unique_ptr<api::repository_t> m_repository;

    // A pool of execution units - threads responsible for doing all the service invocations.
    std::vector<std::unique_ptr<execution_unit_t>> m_pool;

    // Services are stored as a vector of pairs to preserve the initialization order. Synchronized,
    // because services are allowed to start and stop other services during their lifetime.
    synchronized<service_list_t> m_services;

#ifdef COCAINE_ALLOW_RAFT
    std::unique_ptr<raft::repository_t> m_raft;
#endif

public:
    const config_t config;

    // Service port mapping and pinning.
    port_mapping_t mapper;

    struct signals_t {
        typedef signal_t<void> context_signals_t;
        typedef signal_t<actor_t> service_signals_t;

        struct {
            // Fired on service creation, after service's thread is launched and is ready to accept
            // and process new incoming connections.
            service_signals_t exposed;

            // Fired on service destruction, after the service was removed from its endpoints, but
            // before the service object is actually destroyed.
            service_signals_t removed;
        } service;

        // Fired first thing on context shutdown. This is a very good time to cleanup persistent
        // connections, synchronize disk state and so on.
        context_signals_t shutdown;

        //Signaled after context was bootstraped
        context_signals_t ready;
    };

    // Lifecycle management signals.
    signals_t signals;

public:
    context_t(config_t config, const std::string& logger);
    context_t(config_t config, std::unique_ptr<logging::logger_t> logger);
   ~context_t();

    std::unique_ptr<logging::log_t>
    log(const std::string& source, blackhole::attribute::set_t = blackhole::attribute::set_t());

    template<class Category, typename... Args>
    typename api::category_traits<Category>::ptr_type
    get(const std::string& type, Args&&... args) const;

    // Service API

    void
    insert(const std::string& name, std::unique_ptr<actor_t> service);

    auto
    remove(const std::string& name) -> std::shared_ptr<actor_t>;

    auto
    locate(const std::string& name) const -> std::weak_ptr<actor_t>;

    // Network I/O

    auto
    engine() -> execution_unit_t&;

    // Raft

#ifdef COCAINE_ALLOW_RAFT
    auto
    raft() -> raft::repository_t& {
        return *m_raft;
    }
#endif

private:
    void
    bootstrap();
};

template<class Category, typename... Args>
typename api::category_traits<Category>::ptr_type
context_t::get(const std::string& type, Args&&... args) const {
    return m_repository->get<Category>(type, std::forward<Args>(args)...);
}

} // namespace cocaine

#endif
