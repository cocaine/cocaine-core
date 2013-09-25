#ifndef COCAINE_EXCEPTIONS_LOCATOR_HPP
#define COCAINE_EXCEPTIONS_LOCATOR_HPP

#include "cocaine/api/exceptions/base.hpp"

namespace cocaine {

enum class locator_errc {
    service_not_available = 1,
    no_ports_left_for_allocation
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
