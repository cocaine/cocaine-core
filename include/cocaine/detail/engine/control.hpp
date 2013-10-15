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

namespace cocaine { namespace engine {

class control_t {
    COCAINE_DECLARE_NONCOPYABLE(control_t)

    std::unique_ptr<io::reactor_t> m_reactor;
    std::shared_ptr<io::socket<io::local>> control_socket;
    std::shared_ptr<io::socket<io::local>> engine_socket;
    std::unique_ptr<io::channel<io::socket<io::local>>> m_channel;

public:
    control_t() :
        m_reactor(new io::reactor_t)
    {
        std::tie(control_socket, engine_socket) = io::link<io::local>();
        m_channel = std::make_unique<io::channel<io::socket<io::local>>>(*m_reactor, control_socket);
    }

    template<typename Expect, typename Control>
    struct request {
        io::reactor_t& reactor;
        io::channel<io::socket<io::local>>& channel;
        float timeout;

        request(io::reactor_t& reactor, io::channel<io::socket<io::local>>& channel, float timeout) :
            reactor(reactor),
            channel(channel),
            timeout(timeout)
        {}

        template<typename... Args>
        void invoke(Args&&... args) {
            auto callback = expect<Expect>(reactor, std::forward<Args>(args)...);

            channel.rd->bind(std::ref(callback), std::ref(callback));
            channel.wr->write<Control>(0UL);
            if (timeout > 0) {
                reactor.run(timeout);
            } else {
                reactor.run();
            }
        }
    };

    template<typename Expect, typename Control>
    std::unique_ptr<request<Expect, Control> > make_request(float timeout = 0.0f) {
        return std::make_unique<request<Expect, Control>>(*m_reactor, *m_channel, timeout);
    }

    std::shared_ptr<io::socket<io::local> >
    get_engine_socket() const {
        return engine_socket;
    }
};

} }
