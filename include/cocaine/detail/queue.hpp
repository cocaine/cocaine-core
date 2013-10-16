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

#ifndef COCAINE_ENGINE_QUEUE_HPP
#define COCAINE_ENGINE_QUEUE_HPP

#include <deque>
#include <memory>
#include <mutex>
#include <queue>

#include "cocaine/exceptions.hpp"

namespace cocaine {

class queue_is_empty_error_t :
    public cocaine::error_t
{
public:
    queue_is_empty_error_t() :
        cocaine::error_t("queue is empty")
    { }
};

class queue_is_full_error_t :
    public cocaine::error_t
{
public:
    queue_is_full_error_t() :
        cocaine::error_t("queue is full")
    { }
};

template<typename T>
class thread_safe_queue_t {
public:
    typedef std::deque<T> container_type;
    typedef typename container_type::value_type value_type;
    typedef typename container_type::reference reference;
    typedef typename container_type::const_reference const_reference;
    typedef typename container_type::size_type size_type;

public:
    thread_safe_queue_t(size_type max = std::numeric_limits<size_type>::max()) :
        m_max_size(max)
    {}

    size_type
    size() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_queue.size();
    }

    bool
    empty() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_queue.empty();
    }

    void
    push(T&& value) {
        std::lock_guard<std::mutex> lock(m_mutex);
        check_overflow();
        m_queue.push_back(std::move(value));
    }

    void
    push(const T& value) {
        std::lock_guard<std::mutex> lock(m_mutex);
        check_overflow();
        m_queue.push_back(value);
    }

    T
    pop() {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_queue.empty()) {
            throw queue_is_empty_error_t();
        }

        T value = std::move(m_queue.front());
        m_queue.pop_front();
        return value;
    }

    bool
    pop(T& value) {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_queue.empty()) {
            return false;
        }

        value = std::move(m_queue.front());
        m_queue.pop_front();
        return true;
    }

protected:
    void check_overflow() const {
        if (m_queue.size() >= m_max_size) {
            throw queue_is_full_error_t();
        }
    }

    container_type m_queue;
    const size_type m_max_size;
    mutable std::mutex m_mutex;
};

}

#include "cocaine/detail/session.hpp"

namespace cocaine { namespace engine {

//typedef thread_safe_queue_t<std::shared_ptr<session_t>> session_queue_t;

class session_queue_t : public thread_safe_queue_t<std::shared_ptr<session_t>> {
public:
    session_queue_t(size_type max = std::numeric_limits<size_type>::max()) :
        thread_safe_queue_t<std::shared_ptr<session_t>>(max)
    { }

    void
    push(std::shared_ptr<session_t>&& session) {
        std::lock_guard<std::mutex> lock(m_mutex);
        check_overflow();
        if (session->event.policy.urgent) {
            m_queue.push_front(std::move(session));
        } else {
            m_queue.push_back(std::move(session));
        }
    }

    void
    push(const std::shared_ptr<session_t>& session) {
        std::lock_guard<std::mutex> lock(m_mutex);
        check_overflow();
        if (session->event.policy.urgent) {
            m_queue.emplace_front(std::move(session));
        } else {
            m_queue.emplace_back(std::move(session));
        }
    }
};

} } // namespace cocaine::engine

#endif
