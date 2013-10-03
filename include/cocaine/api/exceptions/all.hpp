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

#ifndef COCAINE_EXCEPTIONS_ALL_HPP
#define COCAINE_EXCEPTIONS_ALL_HPP

#include "cocaine/api/exceptions/driver.hpp"
#include "cocaine/api/exceptions/isolate.hpp"
#include "cocaine/api/exceptions/locator.hpp"
#include "cocaine/api/exceptions/storage.hpp"

namespace thrower {

enum class error_category {
    driver_category,
    isolate_category,
    locator_category,
    storage_category
};

template<typename T>
inline
void
throw_exception(int code, const std::string& message) {
    throw T(static_cast<typename T::errc_type>(code), message);
}

inline
void
throw_exception(int category, int code, const std::string& message) {
    switch (static_cast<error_category>(category)) {
    case error_category::driver_category:
        throw_exception<cocaine::driver_error_t>(code, message);
    case error_category::isolate_category:
        throw_exception<cocaine::isolate_error_t>(code, message);
    case error_category::locator_category:
        throw_exception<cocaine::locator_error_t>(code, message);
    case error_category::storage_category:
        throw_exception<cocaine::storage_error_t>(code, message);
    default:
        throw std::system_error(std::error_code(code, std::system_category()), message);
    }
}

} // namespace thrower

#endif
