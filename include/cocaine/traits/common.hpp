/*
    Copyright (c) 2013 Evgeny Safronov <division494@gmail.com>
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

#ifndef COCAINE_TRAITS_COMMON_HPP
#define COCAINE_TRAITS_COMMON_HPP

#include <boost/mpl/fold.hpp>
#include <boost/mpl/filter_view.hpp>
#include <boost/mpl/insert.hpp>
#include <boost/mpl/lambda.hpp>
#include <boost/mpl/push_back.hpp>
#include <boost/mpl/set.hpp>
#include <boost/mpl/set/set0.hpp>
#include <boost/mpl/vector.hpp>

namespace cocaine {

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

        template<typename T>
        struct to_set {
            typedef typename boost::mpl::fold<
                T,
                boost::mpl::set0<>,
                boost::mpl::insert<boost::mpl::_1, boost::mpl::_2>
            >::type type;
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

    template<template<typename> class Filter, typename... Args>
    struct filter {
        typedef boost::mpl::filter_view<
            typename type_traits::vector::from_variadic<
                Args...
            >::type,
            Filter<boost::mpl::_1>
        > type;
    };
} // namespace type_traits

} // namespace cocaine

#endif
