#pragma once

#include "ev++.h"

#include <memory>

#include <boost/mpl/next.hpp>
#include <boost/mpl/deref.hpp>

#include <json/json.h>

#include "cocaine/asio/acceptor.hpp"
#include "cocaine/asio/local.hpp"
#include "cocaine/asio/reactor.hpp"
#include "cocaine/asio/socket.hpp"
#include "cocaine/memory.hpp"
#include "cocaine/rpc/channel.hpp"
#include "cocaine/rpc/message.hpp"
#include "cocaine/traits/json.hpp"

namespace {
    namespace detail {
        template<class It, class End, typename... Args>
        struct fold_impl {
            typedef typename fold_impl<
                typename boost::mpl::next<It>::type,
                End,
                Args...,
                typename std::add_lvalue_reference<
                    typename boost::mpl::deref<It>::type
                >::type
            >::type type;
        };

        template<class End, typename... Args>
        struct fold_impl<End, End, Args...> {
            typedef std::tuple<Args...> type;
        };

        template<class TupleType, int N = std::tuple_size<TupleType>::value>
        struct unfold_impl {
            template<class Event, typename... Args>
            static inline
            void
            apply(const cocaine::io::message_t& message,
                  TupleType& tuple,
                  Args&&... args)
            {
                unfold_impl<TupleType, N - 1>::template apply<Event>(
                    message,
                    tuple,
                    std::get<N - 1>(tuple),
                    std::forward<Args>(args)...
                );
            }
        };

        template<class TupleType>
        struct unfold_impl<TupleType, 0> {
            template<class Event, typename... Args>
            static inline
            void
            apply(const cocaine::io::message_t& message,
                  TupleType& /* tuple */,
                  Args&&... args)
            {
                message.as<Event>(std::forward<Args>(args)...);
            }
        };
    }

    template<class TypeList>
    struct fold {
        typedef typename detail::fold_impl<
            typename boost::mpl::begin<TypeList>::type,
            typename boost::mpl::end<TypeList>::type
        >::type type;
    };

    template<class TupleType>
    struct unfold {
        template<class Event>
        static inline
        void
        apply(const cocaine::io::message_t& message,
              TupleType& tuple)
        {
            return detail::unfold_impl<
                TupleType
            >::template apply<Event>(message, tuple);
        }
    };

    template<class Event>
    struct expect {
        template<class>
        struct result {
            typedef void type;
        };

        template<typename... Args>
        expect(cocaine::io::reactor_t& reactor, Args&&... args):
            m_reactor(reactor),
            m_tuple(std::forward<Args>(args)...)
        { }

        expect(expect&& other):
            m_reactor(other.m_reactor),
            m_tuple(std::move(other.m_tuple))
        { }

        expect&
        operator=(expect&& other) {
            m_tuple = std::move(other.m_tuple);
            return *this;
        }

        void
        operator()(const cocaine::io::message_t& message) {
            if(message.id() == cocaine::io::event_traits<Event>::id) {
                unfold<tuple_type>::template apply<Event>(
                    message,
                    m_tuple
                );

                m_reactor.stop();
            }
        }

        void
        operator()(const std::error_code& ec) {
            throw cocaine::error_t("i/o failure — [%d] %s", ec.value(), ec.message());
        }

    private:
        typedef typename fold<
            typename cocaine::io::event_traits<Event>::tuple_type
        >::type tuple_type;

        cocaine::io::reactor_t& m_reactor;
        tuple_type m_tuple;
    };
}

namespace cocaine { namespace io {

struct control_tag;

namespace control {
    struct report {
        typedef control_tag tag;
    };

    struct info {
        typedef control_tag tag;

        typedef boost::mpl::list<
            /* info */ Json::Value
        > tuple_type;
    };

    struct terminate {
        typedef control_tag tag;
    };
}

template<>
struct protocol<control_tag> {
    typedef boost::mpl::list<
        control::report,
        control::info,
        control::terminate
    >::type type;
};

} } // namespace cocaine::io

namespace cocaine { namespace detail { namespace engine {

class control_t {
    COCAINE_DECLARE_NONCOPYABLE(control_t)

    std::unique_ptr<io::reactor_t> m_reactor;
    std::shared_ptr<io::socket<io::local>> lhs, rhs;
    std::unique_ptr<io::channel<io::socket<io::local>>> m_channel;

public:
    control_t() :
        m_reactor(new io::reactor_t)
    {
        std::tie(lhs, rhs) = io::link<io::local>();
        m_channel = std::make_unique<io::channel<io::socket<io::local>>>(*m_reactor, lhs);
    }

    void stop() {
        control<io::control::terminate, io::control::terminate>();
    }

    void info(Json::Value& info) {
        control<io::control::info, io::control::report>(info);
    }

    void info(Json::Value& info, float timeout) {
        control_with_timeout<io::control::info, io::control::report>(timeout, info);
    }

    std::shared_ptr<io::socket<io::local>> get_socket() const {
        return rhs;
    }

private:
    template<typename E, typename C, typename... Args>
    void control(Args&&... args) {
        auto callback = expect<E>(*m_reactor, std::forward<Args>(args)...);

        m_channel->rd->bind(std::ref(callback), std::ref(callback));
        m_channel->wr->write<C>(0UL);
        m_reactor->run();
    }

    template<typename E, typename C, typename... Args>
    void control_with_timeout(float timeout, Args&&... args) {
        auto callback = expect<E>(*m_reactor, std::forward<Args>(args)...);

        m_channel->rd->bind(std::ref(callback), std::ref(callback));
        m_channel->wr->write<C>(0UL);
        m_reactor->run_with_timeout(timeout);
    }
};

} } }
