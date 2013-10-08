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
#include <ostream>
#include <system_error>
#include <unordered_map>

#include <boost/lexical_cast.hpp>
#include <boost/mpl/set/set0.hpp>
#include <boost/mpl/size.hpp>

#include "cocaine/common.hpp"
#include "cocaine/detail/noexcept.hpp"
#include "cocaine/format.hpp"
#include "cocaine/traits/common.hpp"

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

namespace error_context {
    typedef std::string key_type;

    class info_t {
    public:
        virtual
        ~info_t() {}

        virtual
        std::string
        str() const = 0;

    protected:
        info_t(){}
    };

    template<typename Tag, typename T>
    class info_impl_t : public info_t {
    public:
        T value;

        info_impl_t(const T& value) :
            value(value)
        {}

        std::string
        str() const {
            return boost::lexical_cast<std::string>(value);
        }
    };

    class error_info_base {};

    template <class Tag, typename T>
    class error_info : public error_info_base {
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
            return typeid(Tag).name();
        }

        //!@note: Make `boost::format` happy.
        friend
        std::ostream&
        operator <<(std::ostream& os, const error_info& info) {
            os << info.ptr->value;
            return os;
        }
    };
} // namespace error_context

namespace type_traits {
    namespace filters {
        template<typename T>
        struct is_error_info : boost::mpl::bool_<
            std::is_base_of<
                error_context::error_info_base,
                T
            >::value
        > {};
    } // namespace filters

    template<typename... Args>
    struct has_duplicates {
        typedef typename type_traits::filter<
            filters::is_error_info,
            Args...
        >::type args_vector;

        typedef typename type_traits::vector::to_set<
            args_vector
        >::type args_set;

        static const bool value = boost::mpl::size<args_vector>::value != boost::mpl::size<args_set>::value;
    };
} // namespace type_traits

class indexed_error_t :
    public error_t
{
public:
    template<typename... Args>
    indexed_error_t(std::error_code ec, const std::string& reason, const Args&... args) :
        error_t(ec, cocaine::format(reason, args...))
    {
        static_assert(!type_traits::has_duplicates<Args...>::value, "exception tags must not contain duplicates");
        index(args...);
    }

    indexed_error_t(std::error_code ec) :
        error_t(ec)
    { }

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
        BOOST_ASSERT(it != m_info_map.end());
        const std::shared_ptr<error_context::info_t>& t = it->second;
        info_impl* info = static_cast<info_impl*>(t.get());
        return info->value;
    }

private:
    inline
    void
    index() { }

    template<typename T>
    inline
    void
    index(const T&) {
        //!@note: Eat non `error_info` arguments.
    }

    template<typename Tag, typename T>
    inline
    void
    index(const error_context::error_info<Tag, T>& t) {
        error_context::key_type key = error_context::error_info<Tag, T>::key();
        m_keys.push_back(key);
        m_info_map.insert(std::make_pair(key, t.ptr));
    }

    template<typename T, typename... Args>
    inline
    void
    index(const T& t, const Args&... args) {
        index(t);
        index(args...);
    }

private:
    std::vector<error_context::key_type> m_keys;
    std::unordered_map<error_context::key_type, std::shared_ptr<error_context::info_t>> m_info_map;
};

} // namespace cocaine

#define DECLARE_TAG(_value_type_, T) \
    struct tag_##T {}; \
    typedef cocaine::error_context::error_info<tag_##T, _value_type_> T

#endif
