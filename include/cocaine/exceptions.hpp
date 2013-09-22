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

#define DECLARE_TAG(_value_type_, _class_) \
    struct tag_##_class_ {}; \
    struct _class_ { \
        typedef tag_##_class_ tag_type; \
        typedef _value_type_ value_type; \
        std::shared_ptr<error_context::info_impl_t<tag_type, value_type>> ptr; \
        _class_(const value_type& v) : \
            ptr(new error_context::info_impl_t<tag_type, value_type>(v)) {} \
        inline static error_context::key_type key() { return #_class_; } \
    }

namespace cocaine {

enum error_code {
    invocation_error = 1,
    resource_error,
    timeout_error,
    deadline_error
};

struct error_t:
    public std::exception
{
    //!@note: For testing pusposes it's public. Will be purged, when `cocaine::error_t` will be subclass of `std::system_error`.
    std::error_code ec;

    template<typename... Args>
    error_t(const std::string& format, const Args&... args):
        m_message(cocaine::format(format, args...))
    { }

    template<typename... Args>
    error_t(std::error_code ec, const std::string& format, const Args&... args):
        ec(ec),
        m_message(cocaine::format(format, args...))
    { }

    virtual
   ~error_t() throw() {
        // Empty.
    }

    virtual
    const char*
    what() const throw() {
        return m_message.c_str();
    }

private:
    const std::string m_message;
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

    struct info_t {
        virtual
        ~info_t() {}

        virtual
        std::string
        str() const = 0;
    };

    template<typename Tag, typename T>
    struct info_impl_t : public info_t {
        typedef Tag tag_type;
        typedef T value_type;

        value_type value;

        info_impl_t(const T& value) :
            value(value)
        {}

        std::string
        str() const {
            return boost::lexical_cast<std::string>(value);
        }
    };

    namespace detail {
        static inline
        std::string
        substitute(boost::format&& message) {
            return message.str();
        }

        template<typename T, typename... Args>
        static inline
        std::string
        substitute(boost::format&& message, const T& arg, const Args&... args) {
            return substitute(std::move(message % arg.ptr->value), args...);
        }
    } // namespace detail

    template<typename... Args>
    std::string
    format(const std::string& fmt, const Args&... args) {
        boost::format formatted(fmt);
        return detail::substitute(std::move(formatted), args...);
    }
} // namespace error_context

class error_type : public error_t {
    std::string m_reason;
    std::vector<error_context::key_type> m_keys;
    std::unordered_map<error_context::key_type, std::shared_ptr<error_context::info_t>> m_info_map;

public:
    template<typename... Args>
    error_type(std::error_code ec, const std::string& reason, Args&&... args) :
        error_t(ec, reason),
        m_reason(error_context::format(reason, args...))
    {
        static_assert(!type_traits::has_duplicates<Args...>::value, "exception tags must not contain duplicates");
        index(std::forward<Args>(args)...);
    }

    ~error_type() COCAINE_NOEXCEPT {}

    const char*
    what() const COCAINE_NOEXCEPT {
        return m_reason.c_str();
    }

    template<typename T>
    typename T::value_type const&
    get() const {
        typedef typename T::tag_type tag_type;
        typedef typename T::value_type value_type;
        typedef error_context::info_impl_t<tag_type, value_type> info_impl;

        auto it = m_info_map.find(T::key());
        if (it == m_info_map.end()) {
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
};

} // namespace cocaine

#endif
