#include <string>

#include "cocaine/api/exceptions/storage.hpp"

#include "mocks.hpp"

namespace cocaine { namespace tag {
DECLARE_TAG(std::string, test_tag_t);
DECLARE_TAG(int, another_test_tag_t);
} }

using namespace cocaine;

TEST(Stuff, Class) {
    cocaine::storage_error_t error(cocaine::storage_errc::corrupted_object);
    (void)error;
}

TEST(Stuff, AcceptsErrorMessage) {
    cocaine::storage_error_t error(cocaine::storage_errc::corrupted_object, "format message");
    EXPECT_STREQ("format message: corrupted object", error.what());
}

TEST(Stuff, CanFormatMessage) {
    cocaine::storage_error_t error(cocaine::storage_errc::corrupted_object,
                                   "format message [%s]", "omg");
    EXPECT_STREQ("format message [omg]: corrupted object", error.what());
}

TEST(Stuff, DoNowThrowsExceptionWhenFormatIsMalformed) {
    cocaine::storage_error_t error(cocaine::storage_errc::corrupted_object, "format message [%s]");
    EXPECT_STREQ("<unable to format the message - boost::too_few_args: format-string referred to "
                 "more arguments than were passed>: corrupted object", error.what());
}

TEST(Stuff, IndexTags) {
    cocaine::storage_error_t error(cocaine::storage_errc::corrupted_object,
                                   "format message [%s]",
                                   tag::test_tag_t("omg tag"));
    ASSERT_TRUE(error.has<tag::test_tag_t>());
    EXPECT_EQ("omg tag", error.get<tag::test_tag_t>());
    EXPECT_STREQ("format message [omg tag]: corrupted object", error.what());
}

TEST(Stuff, AbsentTags) {
    cocaine::storage_error_t error(cocaine::storage_errc::corrupted_object,
                                   "format message [%d]",
                                   tag::another_test_tag_t(10));
    EXPECT_FALSE(error.has<tag::test_tag_t>());
}
