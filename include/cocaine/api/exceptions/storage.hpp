#ifndef COCAINE_EXCEPTIONS_STORAGE_HPP
#define COCAINE_EXCEPTIONS_STORAGE_HPP

#include "cocaine/api/exceptions/base.hpp"

namespace cocaine {

enum class storage_errc {
    //!@note: Read error codes
    corrupted_object,
    object_type_mismatch,
    object_has_not_found,
    //!@note: Access error codes
    could_not_access_to_object,
    //!@note: Write error codes
    unable_cache_object,
    unable_to_create_collection,
    unable_to_create_tag,
    collection_is_corrupted,
    tag_is_corrupted,
    unable_to_assign_tag_to_object,
    unable_to_remove_object
};

enum class storage_error_condition {
    read_error = 1,
    access_error,
    write_error
};

const std::error_category&
storage_category();

std::error_code
make_error_code(storage_errc ec);

std::error_condition
make_error_condition(storage_error_condition ec);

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

namespace std {
    template<>
    struct is_error_condition_enum<cocaine::storage_error_condition>:
        public true_type
    {};
}

#endif
