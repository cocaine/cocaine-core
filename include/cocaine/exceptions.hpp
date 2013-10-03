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

#ifndef COCAINE_EXCEPTIONS_HPP
#define COCAINE_EXCEPTIONS_HPP

#include <exception>
#include <system_error>
#include <unordered_map>

#include <boost/lexical_cast.hpp>
#include <boost/mpl/insert.hpp>
#include <boost/mpl/set.hpp>
#include <boost/mpl/vector.hpp>
#include <boost/mpl/push_back.hpp>
#include <boost/mpl/insert.hpp>
#include <boost/mpl/size.hpp>

#include "cocaine/common.hpp"
#include "cocaine/format.hpp"
#include "cocaine/detail/noexcept.hpp"

#define STRING_REPR(T) #T

namespace cocaine {

enum error_code {
    invocation_error = 1,
    resource_error,
    timeout_error,
    deadline_error
};

class error_t:
    public std::system_error
{
public:
    template<typename... Args>
    error_t(const std::string& format, const Args&... args):
        std::system_error(std::error_code(), cocaine::format(format, args...))
    { }

    template<typename... Args>
    error_t(std::error_code ec, const std::string& format, const Args&... args):
        std::system_error(ec, cocaine::format(format, args...))
    { }

    error_t(std::error_code ec):
        std::system_error(ec)
    { }

    virtual
   ~error_t() COCAINE_NOEXCEPT {
        // Empty.
    }
};

namespace type_traits {
    namespace vector {
        template<typename... Args>
        struct from_variadic;

        template<typename T, typename... Args>
        struct from_variadic<T, Args...> {
            typedef typename boost::mpl::push_back<
                typename from_variadic<Args...>::type,
                T
            >::type type;
        };

        template<typename T>
        struct from_variadic<T> {
            typedef boost::mpl::vector<T> type;
        };

        template<>
        struct from_variadic<> {
            typedef boost::mpl::vector<> type;
        };
    }

    namespace set {
        template<typename... Args>
        struct from_variadic;

        template<typename T, typename... Args>
        struct from_variadic<T, Args...> {
            typedef typename boost::mpl::insert<
                typename from_variadic<Args...>::type,
                T
            >::type type;
        };

        template<typename T>
        struct from_variadic<T> {
            typedef boost::mpl::set<T> type;
        };

        template<>
        struct from_variadic<> {
            typedef boost::mpl::set<> type;
        };
    }

    template<typename... Args>
    struct has_duplicates {
        typedef typename boost::mpl::size<
            typename vector::from_variadic<Args...>::type
        > vector_size;

        typedef typename boost::mpl::size<
            typename set::from_variadic<Args...>::type
        > set_size;

        static const bool value = vector_size::value != set_size::value;
    };
} // namespace type_traits

namespace error_context {
    typedef std::string key_type;

    struct DefaultGetter {
        template<typename T>
        static inline
        T get(const T& t) {
            return t;
        }
    };

    struct PtrGetter {
        template<typename T>
        static inline
        auto get(const T& t) -> decltype(t.ptr->value) {
            return t.ptr->value;
        }
    };

    struct info_t {
        virtual
        ~info_t() {}

        virtual
        std::string
        str() const = 0;
    };

    template<typename Tag, typename T>
    struct info_impl_t : public info_t {
        T value;

        info_impl_t(const T& value) :
            value(value)
        {}

        std::string
        str() const {
            return boost::lexical_cast<std::string>(value);
        }
    };

    template <class Tag, typename T>
    class error_info {
    public:
        typedef Tag tag_type;
        typedef T value_type;

        std::shared_ptr<error_context::info_impl_t<Tag, T>> ptr;

        error_info(const T& value ) :
            ptr(new error_context::info_impl_t<Tag, T>(value))
        { }

       ~error_info() COCAINE_NOEXCEPT {
            // Empty.
        }

        static inline
        error_context::key_type key() {
            return STRING_REPR(Tag);
        }
    };

    namespace detail {
        template<typename Getter = DefaultGetter>
        static inline
        std::string
        substitute(boost::format&& message) {
            return message.str();
        }

        template<typename Getter = DefaultGetter, typename T, typename... Args>
        static inline
        std::string
        substitute(boost::format&& message, const T& arg, const Args&... args) {
            return substitute<Getter>(std::move(message % Getter::get(arg)), args...);
        }
    } // namespace detail

    template<typename Getter = DefaultGetter, typename... Args>
    std::string
    format(const std::string& fmt, const Args&... args) {
        boost::format formatted(fmt);
        return detail::substitute<Getter>(std::move(formatted), args...);
    }
} // namespace error_context

class indexed_error_t :
    public error_t
{
public:
    template<typename... Args>
    indexed_error_t(std::error_code ec, const std::string& reason, Args&&... args) :
        error_t(ec, error_context::format<error_context::PtrGetter>(reason, args...))
    {
        static_assert(!type_traits::has_duplicates<Args...>::value, "exception tags must not contain duplicates");
        index(std::forward<Args>(args)...);
    }

    indexed_error_t(std::error_code ec) :
        error_t(ec)
    {
    }

    virtual
   ~indexed_error_t() COCAINE_NOEXCEPT {
        // Empty.
    }

    template<typename T>
    bool
    has() const COCAINE_NOEXCEPT {
        return m_info_map.find(T::key()) != m_info_map.end();
    }

    template<typename T>
    typename T::value_type const&
    get() const {
        typedef typename T::tag_type tag_type;
        typedef typename T::value_type value_type;
        typedef error_context::info_impl_t<tag_type, value_type> info_impl;

        auto it = m_info_map.find(T::key());
        if(it == m_info_map.end()) {
            throw std::runtime_error("no such tag");
        }
        const std::shared_ptr<error_context::info_t>& t = it->second;
        info_impl* info = static_cast<info_impl*>(t.get());
        return info->value;
    }

private:
    inline
    void
    index() {}

    template<typename T>
    inline
    void
    index(T&& t) {
        auto key = T::key();
        m_keys.push_back(key);
        m_info_map.insert(std::make_pair(key, t.ptr));
    }

    template<typename T, typename... Args>
    inline
    void
    index(T&& t, Args&&... args) {
        index(std::move(t));
        index(std::forward<Args>(args)...);
    }

private:
    std::vector<error_context::key_type> m_keys;
    std::unordered_map<error_context::key_type, std::shared_ptr<error_context::info_t>> m_info_map;
};

} // namespace cocaine

#define DECLARE_TAG(_value_type_, T) \
    typedef cocaine::error_context::error_info<struct tag_##T, _value_type_> T

#endif
