#ifndef COCAINE_NOEXCEPT_HPP
#define COCAINE_NOEXCEPT_HPP

#include "cocaine/platform.hpp"

#if defined(__clang__) || defined(HAVE_GCC46)
#define COCAINE_NOEXCEPT noexcept
#else
#define COCAINE_NOEXCEPT throw()
#endif

#endif
