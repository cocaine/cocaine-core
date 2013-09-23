#include <boost/static_assert.hpp>

#include "cocaine/api/exceptions/driver.hpp"

namespace cocaine {
    class driver_category_t : public std::error_category {
    public:
        const char*
        name() const COCAINE_NOEXCEPT {
            return "driver category";
        }

        std::string
        message(int condition) const COCAINE_NOEXCEPT {
            switch (static_cast<cocaine::driver_errc>(condition)) {
            case cocaine::driver_errc::init_error:
                return "driver initialization error";
            default:
#if BOOST_VERSION >= 104600
                BOOST_ASSERT_MSG(false, "Unknown error code");
#else
                BOOST_ASSERT(false);
#endif
                return "";
            }
        }
    };
}

const std::error_category&
cocaine::driver_category() {
    static driver_category_t category;
    return category;
}

std::error_code
cocaine::make_error_code(cocaine::driver_errc ec) {
    return std::error_code(static_cast<int>(ec), cocaine::driver_category());
}

std::error_condition
cocaine::make_error_condition(cocaine::driver_errc ec) {
    return std::error_condition(static_cast<int>(ec), cocaine::driver_category());
}
