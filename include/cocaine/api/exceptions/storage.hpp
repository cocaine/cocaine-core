#pragma once

#include "cocaine/api/exceptions/base.hpp"

namespace cocaine {

enum class storage_errc {
    read_error = 1,
    write_error
};

const std::error_category&
storage_category();

std::error_code
make_error_code(storage_errc ec);

std::error_condition
make_error_condition(storage_errc ec);

typedef generic_error_t<storage_errc> storage_error_t;

namespace tag {
DECLARE_TAG(std::string, key_t);
DECLARE_TAG(std::string, collection_t);
DECLARE_TAG(std::string, tag_t);
}

} // namespace cocaine

namespace std {
    template<>
    struct is_error_code_enum<cocaine::storage_errc>:
        public true_type
    {};
}
