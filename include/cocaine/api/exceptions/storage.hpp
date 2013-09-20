#pragma once

#include "cocaine/exceptions.hpp"

//!@todo: may be expand such X-Macro to something more readable?
#define ERROR_CODES(apply) \
    apply(read_error,   storage_read_error_t,   "Storage read error") \
    apply(write_error,  storage_write_error_t,  "Storage write error") \
    apply(remove_error, storage_remove_error_t, "Storage remove error")

namespace cocaine {
#define X(ec, error_type, ec_str) ec,
enum class storage_error_code { ERROR_CODES(X) };
#undef X

const std::error_category& storage_category();
std::error_code make_error_code(storage_error_code ec);
std::error_condition make_error_condition(storage_error_code ec);

class storage_error_t :
    public error_type
{
    protected:
        template<typename E, typename... Args>
        storage_error_t(E ec, const std::string& reason, Args&&... args) :
            error_type(ec, reason, std::forward<Args>(args)...)
        {}
};

template<storage_error_code ec>
class storage_generic_error_t :
    public storage_error_t
{
    public:
        template<typename... Args>
        storage_generic_error_t(const std::string& reason, Args&&... args) :
            storage_error_t(ec, reason, std::forward<Args>(args)...)
        {}
};

#define X(ec, error_type, ec_str) typedef storage_generic_error_t<storage_error_code::ec> error_type;
ERROR_CODES(X)
#undef X

DECLARE_TAG(std::string, key_t);
DECLARE_TAG(std::string, collection_t);
DECLARE_TAG(std::string, tag_t);
DECLARE_TAG(std::string, reason_t);

} // namespace cocaine
