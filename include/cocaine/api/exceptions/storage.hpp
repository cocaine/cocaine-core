#pragma once

#include "cocaine/api/exceptions/base.hpp"

namespace cocaine {

enum class storage_error_code {
    read_error,
    write_error
};

const std::error_category& storage_category();
std::error_code make_error_code(storage_error_code ec);
std::error_condition make_error_condition(storage_error_code ec);

typedef generic_error_t<storage_error_code> storage_error_t;
typedef generic_suberror_t<storage_error_code, storage_error_code::read_error> storage_read_error_t;
typedef generic_suberror_t<storage_error_code, storage_error_code::write_error> storage_write_error_t;

DECLARE_TAG(std::string, key_t);
DECLARE_TAG(std::string, collection_t);
DECLARE_TAG(std::string, tag_t);

} // namespace cocaine
