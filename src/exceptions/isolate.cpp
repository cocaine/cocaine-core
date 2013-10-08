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

#include "cocaine/api/exceptions/isolate.hpp"

#include "cocaine/detail/assert.hpp"

namespace cocaine {

class isolate_category_t :
    public error_category_t {
public:
    isolate_category_t() :
        error_category_t("isolate category")
    { }

    std::string
    message(int condition) const COCAINE_NOEXCEPT {
        switch (static_cast<cocaine::isolate_errc>(condition)) {
        case cocaine::isolate_errc::init_error:
            return "isolate initialization error";
        case cocaine::isolate_errc::start_error:
            return "isolate start error";
        default:
            COCAINE_ASSERT(false, "Unknown error code");
            return "";
        }
    }
};

} // namespace cocaine

const std::error_category&
cocaine::isolate_category() {
    static isolate_category_t category;
    return category;
}

std::error_code
cocaine::make_error_code(cocaine::isolate_errc ec) {
    return std::error_code(static_cast<int>(ec), cocaine::isolate_category());
}

std::error_condition
cocaine::make_error_condition(cocaine::isolate_errc ec) {
    return std::error_condition(static_cast<int>(ec), cocaine::isolate_category());
}
