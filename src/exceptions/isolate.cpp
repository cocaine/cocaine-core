#include <boost/static_assert.hpp>

#include "cocaine/api/exceptions/isolate.hpp"
#include "cocaine/detail/noexcept.hpp"

namespace cocaine {
    class isolate_category_impl : public std::error_category {
    public:
        const char*
        name() const COCAINE_NOEXCEPT {
            return "isolate category";
        }

        std::string
        message(int condition) const COCAINE_NOEXCEPT {
            switch (static_cast<cocaine::isolate_errc>(condition)) {
            case cocaine::isolate_errc::init_error:
                return "isolate initialization error";
            case cocaine::isolate_errc::start_error:
                return "isolate start error";
            default:
#if BOOST_VERSION >= 104600
                BOOST_ASSERT_MSG(false, "Unknown isolate error");
#else
                BOOST_ASSERT(false);
#endif
                return "";
            }
        }
    };
}

const std::error_category&
cocaine::isolate_category() {
    static isolate_category_impl category;
    return category;
}

std::error_code
cocaine::make_error_code(cocaine::isolate_errc ec) {
    return std::error_code(static_cast<int>(ec), cocaine::isolate_category());
}

std::error_condition
cocaine::make_error_condition(cocaine::isolate_errc ec) {
    return std::error_condition(static_cast<int>(ec), cocaine::isolate_category());
}
