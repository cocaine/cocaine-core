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

#include "cocaine/api/exceptions/locator.hpp"

#include "cocaine/detail/assert.hpp"

namespace cocaine {

class locator_category_t :
    public error_category_t {
public:
    locator_category_t() :
        error_category_t("locator category")
    { }

    std::string
    message(int condition) const COCAINE_NOEXCEPT {
        switch (static_cast<cocaine::locator_errc>(condition)) {
        case cocaine::locator_errc::no_ports_left_for_allocation:
            return "no ports left for allocation";
        case cocaine::locator_errc::service_not_available:
            return "the specified service is not available";
        case cocaine::locator_errc::wrong_protocol_version:
            return "wrong protocol version";
        default:
            COCAINE_ASSERT(false, "Unknown error code");
            return "";
        }
    }
};

} // namespace cocaine

const std::error_category&
cocaine::locator_category() {
    static locator_category_t category;
    return category;
}

std::error_code
cocaine::make_error_code(cocaine::locator_errc ec) {
    return std::error_code(static_cast<int>(ec), cocaine::locator_category());
}

std::error_condition
cocaine::make_error_condition(cocaine::locator_errc ec) {
    return std::error_condition(static_cast<int>(ec), cocaine::locator_category());
}
