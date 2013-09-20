#include "cocaine/api/storage.hpp"
#include "cocaine/detail/noexcept.hpp"

namespace {
    class storage_category_impl : public std::error_category {
    public:
        const char*
        name() const COCAINE_NOEXCEPT {
            return "storage category";
        }

        std::string
        message(int condition) const COCAINE_NOEXCEPT {
            switch (static_cast<cocaine::storage_error_code>(condition)) {
            case cocaine::storage_error_code::read_error:
                return "storage read error";
            case cocaine::storage_error_code::write_error:
                return "storage write error";
            default:
                BOOST_ASSERT_MSG(false, "Unknown storage error");
                return "";
            }
        }
    };

    storage_category_impl s_storage_category;
} // namespace

const std::error_category&
cocaine::storage_category() {
    return s_storage_category;
}

std::error_code
cocaine::make_error_code(cocaine::storage_error_code ec) {
    return std::error_code(static_cast<int>(ec), cocaine::storage_category());
}

std::error_condition
cocaine::make_error_condition(cocaine::storage_error_code ec) {
    return std::error_condition(static_cast<int>(ec), cocaine::storage_category());
}
