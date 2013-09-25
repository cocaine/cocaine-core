#ifndef COCAINE_EXCEPTIONS_DETAIL_REPOSITORY_HPP
#define COCAINE_EXCEPTIONS_DETAIL_REPOSITORY_HPP

namespace cocaine { namespace detail {

struct repository_error_t:
    public cocaine::error_t
{
    template<typename... Args>
    repository_error_t(const std::string& format, const Args&... args):
        cocaine::error_t(format, args...)
    { }
};

} } // namespace cocaine::detail

#endif
