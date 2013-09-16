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

#ifndef COCAINE_CONTEXT_HPP
#define COCAINE_CONTEXT_HPP

#include "cocaine/common.hpp"
#include "cocaine/repository.hpp"

#include "json/json.h"

#include <boost/optional.hpp>

namespace cocaine {

struct defaults {
    // Default profile.
    static const bool log_output;
    static const float heartbeat_timeout;
    static const float idle_timeout;
    static const float startup_timeout;
    static const float termination_timeout;
    static const unsigned long pool_limit;
    static const unsigned long queue_limit;
    static const unsigned long concurrency;
    static const unsigned long crashlog_limit;

    // Default I/O policy.
    static const float control_timeout;
    static const unsigned decoder_granularity;

    // Default paths.
    static const char plugins_path[];
    static const char runtime_path[];
    static const char spool_path[];

    // Defaults for service locator.
    static const char endpoint[];
    static const uint16_t locator_port;
    static const uint16_t min_port;
    static const uint16_t max_port;
};

// Configuration
struct formatter_config_t {
    std::string type;
    Json::Value args;
};

struct handler_config_t {
    std::string type;
    Json::Value args;
};

struct config_t {
    config_t(const std::string& config_path);

    struct {
        std::string config;
        std::string plugins;
        std::string runtime;
        std::string spool;
    } path;

    struct component_t {
        std::string type;
        Json::Value args;
    };

    struct {
        std::string hostname;
        std::string uuid;

        // NOTE: An endpoint where all the services and the service locator will be bound.
        std::string endpoint;

        // NOTE: Service locator port is configurable to allow multiple runtimes to run on a single
        // machine. This port will be forwarded to the slaves via a command-line argument.
        uint16_t locator;

        boost::optional<std::string> group;
        boost::optional<std::tuple<uint16_t, uint16_t>> ports;
        boost::optional<component_t> gateway;
    } network;

    typedef std::map<
        std::string,
        component_t
    > component_map_t;

    struct log_config_t {
        formatter_config_t formatter;
        handler_config_t handler;
    };

    typedef std::map<std::string, log_config_t> log_config_map_t;

    component_map_t services;
    component_map_t storages;
    log_config_map_t logging;

public:
    static
    component_map_t
    parse(const Json::Value& config);

    static
    log_config_map_t
    parse_log_components(const Json::Value& config);

    static
    int
    version();
};

// Context

class actor_t;

class context_t {
    COCAINE_DECLARE_NONCOPYABLE(context_t)

    public:
        context_t(config_t config, const std::string& logger);
        context_t(config_t config, std::unique_ptr<logging::logger_concept_t>&& logger);
       ~context_t();

        // Component API

        template<class Category, typename... Args>
        typename api::category_traits<Category>::ptr_type
        get(const std::string& type, Args&&... args);

        // Logging

        logging::logger_concept_t&
        logger() {
            return *m_logger;
        }

        api::formatter_t&
        formatter() {
            return *m_formatter;
        }

        // Locator

        void
        attach(const std::string& name, std::unique_ptr<actor_t>&& service);

        auto
        detach(const std::string& name) -> std::unique_ptr<actor_t>;

    public:
        const config_t config;

    private:
        void
        bootstrap();

    private:
        // NOTE: This is the first object in the component tree, all the other
        // components, including loggers, storages or isolates have to be declared
        // after this one.
        std::unique_ptr<api::repository_t> m_repository;

        // NOTE: As the loggers themselves are components, the repository
        // have to be initialized first without a logger, unfortunately.
        std::unique_ptr<api::formatter_t> m_formatter;
        std::unique_ptr<logging::logger_concept_t> m_logger;

        // NOTE: This is the magic service locator service. Have to be started first,
        // stopped last, and always listens on a well-known port.
        std::unique_ptr<actor_t> m_locator;
};

template<class Category, typename... Args>
typename api::category_traits<Category>::ptr_type
context_t::get(const std::string& type, Args&&... args) {
    return m_repository->get<Category>(
        type,
        std::forward<Args>(args)...
    );
}

} // namespace cocaine

#endif
