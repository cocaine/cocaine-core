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

#ifndef COCAINE_EXCEPTIONS_LOCATOR_HPP
#define COCAINE_EXCEPTIONS_LOCATOR_HPP

#include "cocaine/api/exceptions/base.hpp"

namespace cocaine {

enum class locator_errc {
    no_ports_left_for_allocation = 1,
    service_not_available,
    wrong_protocol_version
};

const std::error_category&
locator_category();

std::error_code
make_error_code(locator_errc ec);

std::error_condition
make_error_condition(locator_errc ec);

typedef generic_error_t<locator_errc> locator_error_t;

namespace tag {
}

} // namespace cocaine

namespace std {
    template<>
    struct is_error_code_enum<cocaine::locator_errc>:
        public true_type
    {};
}

#endif
