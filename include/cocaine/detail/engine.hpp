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

#ifndef COCAINE_ENGINE_HPP
#define COCAINE_ENGINE_HPP

#include "cocaine/common.hpp"

#include "cocaine/api/isolate.hpp"

#include "cocaine/detail/atomic.hpp"
#include "cocaine/detail/engine/control.hpp"
#include "cocaine/detail/queue.hpp"

#include "json/json.h"

#include <mutex>

#include <boost/mpl/list.hpp>

namespace ev {
    struct async;
    struct timer;
}

namespace cocaine {

namespace engine {

class slave_t;

class engine_t {
    COCAINE_DECLARE_NONCOPYABLE(engine_t)

    enum class states {
        running,
        broken,
        stopping,
        stopped
    };

    public:
        engine_t(context_t& context,
                 const std::shared_ptr<io::socket<io::local>> control,
                 const manifest_t& manifest,
                 const profile_t& profile);

       ~engine_t();

        void
        run();

        void
        wake();

        // Scheduling

        std::shared_ptr<api::stream_t>
        enqueue(const api::event_t& event,
                const std::shared_ptr<api::stream_t>& upstream);

        std::shared_ptr<api::stream_t>
        enqueue(const api::event_t& event,
                const std::shared_ptr<api::stream_t>& upstream,
                const std::string& tag);

        void
        erase(const std::string& id, int code, const std::string& reason);

        // App access
        io::reactor_t&
        reactor() {
            return *m_reactor;
        }

    private:
        void
        on_control(const io::message_t& message);

        void
        on_notification(ev::async&, int);

        void
        on_termination(ev::timer&, int);

        void
        handshake(const std::string& id, std::shared_ptr<io::channel<io::socket<io::local>>> channel) const;

        Json::Value
        get_info() const;

        void
        terminate();

        void
        pump();

        void
        balance();

        void
        migrate(states target);

        void
        stop();

    private:
        context_t& m_context;

        const std::shared_ptr<logging::log_t> m_log;

        // Configuration

        const manifest_t& m_manifest;
        const profile_t& m_profile;

        // Engine state

        states m_state;

        // Event loop

        std::shared_ptr<io::reactor_t> m_reactor;

        io::channel<io::socket<io::local>> m_control_channel;

        std::unique_ptr<ev::async> m_notification;
        std::unique_ptr<ev::timer> m_termination_timer;

        // Session tagging

        std::atomic<uint64_t> m_next_id;

        // Session queue

        session_queue_t m_queue;

        typedef std::map<
            std::string,
            std::shared_ptr<slave_t>
        > pool_map_t;

        pool_map_t m_pool;

        // Spawning mutex.
        mutable std::mutex m_pool_mutex;

        // Gateway
        std::unique_ptr<isolate::gateway_t<io::socket<io::local>>> m_gateway;

        // NOTE: A strong isolate reference, keeping it here
        // avoids isolate destruction, as the factory stores
        // only weak references to the isolate instances.
        api::category_traits<api::isolate_t>::ptr_type m_isolate;
};

} // namespace engine

} // namespace cocaine

#endif
