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

#ifndef COCAINE_EXCEPTIONS_ISOLATE_HPP
#define COCAINE_EXCEPTIONS_ISOLATE_HPP

#include "cocaine/api/exceptions/base.hpp"

namespace cocaine {

enum class isolate_errc {
    init_error = 1,
    start_error
};

const std::error_category&
isolate_category();

std::error_code
make_error_code(isolate_errc ec);

std::error_condition
make_error_condition(isolate_errc ec);

typedef generic_error_t<isolate_errc> isolate_error_t;

namespace tag {
DECLARE_TAG(std::string, app_t);
}

} // namespace cocaine

namespace std {
    template<>
    struct is_error_code_enum<cocaine::isolate_errc>:
        public true_type
    {};
}

#endif
