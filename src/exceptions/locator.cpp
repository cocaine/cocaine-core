#include <boost/static_assert.hpp>

#include "cocaine/api/exceptions/locator.hpp"

namespace cocaine {
    class locator_category_t : public error_category_t {
    public:
        locator_category_t() :
            error_category_t("locator category")
        {}

        std::string
        message(int condition) const COCAINE_NOEXCEPT {
            switch (static_cast<cocaine::locator_errc>(condition)) {
            case cocaine::locator_errc::service_not_available:
                return "the specified service is not available";
            default:
#if BOOST_VERSION >= 104600
                BOOST_ASSERT_MSG(false, "Unknown error");
#else
                BOOST_ASSERT(false);
#endif
                return "";
            }
        }
    };
}

const std::error_category&
cocaine::locator_category() {
    static locator_category_t category;
    return category;
}

std::error_code
cocaine::make_error_code(cocaine::locator_errc ec) {
    return std::error_code(static_cast<int>(ec), cocaine::locator_category());
}

std::error_condition
cocaine::make_error_condition(cocaine::locator_errc ec) {
    return std::error_condition(static_cast<int>(ec), cocaine::locator_category());
}
