#ifndef COCAINE_EXCEPTIONS_DRIVER_HPP
#define COCAINE_EXCEPTIONS_DRIVER_HPP

#include "cocaine/api/exceptions/base.hpp"

namespace cocaine {

enum class driver_errc {
    init_error = 1
};

const std::error_category&
driver_category();

std::error_code
make_error_code(driver_errc ec);

std::error_condition
make_error_condition(driver_errc ec);

typedef generic_error_t<driver_errc> driver_error_t;

} // namespace cocaine

namespace std {
    template<>
    struct is_error_code_enum<cocaine::driver_errc>:
        public true_type
    {};
}

#endif
