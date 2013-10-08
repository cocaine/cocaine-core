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

#ifndef COCAINE_ASSERT_HPP
#define COCAINE_ASSERT_HPP

#include <boost/assert.hpp>
#include <boost/version.hpp>

#if BOOST_VERSION >= 104600
#define COCAINE_ASSERT(_cond_, _msg_) BOOST_ASSERT_MSG(_cond_, _msg)
#else
#define COCAINE_ASSERT(_cond_, _msg_) BOOST_ASSERT(_cond_)
#endif

#endif
