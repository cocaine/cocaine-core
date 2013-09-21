#include <boost/static_assert.hpp>

#include "cocaine/api/exceptions/storage.hpp"
#include "cocaine/detail/noexcept.hpp"

namespace cocaine {
    class storage_category_impl : public std::error_category {
    public:
        const char*
        name() const COCAINE_NOEXCEPT {
            return "storage category";
        }

        std::string
        message(int condition) const COCAINE_NOEXCEPT {
            switch (static_cast<cocaine::storage_errc>(condition)) {
            case cocaine::storage_errc::read_error:
                return "storage read error";
            case cocaine::storage_errc::write_error:
                return "storage write error";
            default:
#if BOOST_VERSION >= 104600
                BOOST_ASSERT_MSG(false, "Unknown storage error");
#else
                BOOST_ASSERT(false);
#endif
                return "";
            }
        }
    };
}

const std::error_category&
cocaine::storage_category() {
    static storage_category_impl category;
    return category;
}

std::error_code
cocaine::make_error_code(cocaine::storage_errc ec) {
    return std::error_code(static_cast<int>(ec), cocaine::storage_category());
}

std::error_condition
cocaine::make_error_condition(cocaine::storage_errc ec) {
    return std::error_condition(static_cast<int>(ec), cocaine::storage_category());
}
