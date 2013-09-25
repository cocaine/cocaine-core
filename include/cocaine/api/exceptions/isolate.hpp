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
