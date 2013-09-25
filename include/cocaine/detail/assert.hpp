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
