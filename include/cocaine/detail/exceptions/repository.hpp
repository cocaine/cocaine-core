#pragma once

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
