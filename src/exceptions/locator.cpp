#include "cocaine/api/exceptions/locator.hpp"

#include "cocaine/detail/assert.hpp"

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
            case cocaine::locator_errc::no_ports_left_for_allocation:
                return "no ports left for allocation";
            default:
                COCAINE_ASSERT(false, "Unknown error code");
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
