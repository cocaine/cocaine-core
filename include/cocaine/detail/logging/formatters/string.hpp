/*
    Copyright (c) 2013 Evgeny Safronov <division494@gmail.com>
    Copyright (c) 2011-2013 Other contributors as noted in the AUTHORS file.

    This file is part of Cocaine.

    Cocaine is free software; you can redistribute it and/or modify
    it under the terms of the GNU Lesser General Public License as published by
    the Free Software Foundation; either version 3 of the License, or
    (at your option) any later version.

    Cocaine is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU Lesser General Public License for more details.

    You should have received a copy of the GNU Lesser General Public License
    along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef COCAINE_DETAIL_LOGGING_FORMATTERS_STRING_HPP
#define COCAINE_DETAIL_LOGGING_FORMATTERS_STRING_HPP

#include <string>
#include <vector>

#include <boost/regex.hpp>

#include "cocaine/api/logging/formatter.hpp"

namespace cocaine { namespace logging { namespace formatters {

class string_t : public api::formatter_t {
    const boost::regex rx;
    const std::string m_format;
    const std::vector<std::string> m_keys;
    const std::string m_extracted_format;
public:
    string_t(const formatter_config_t& config);

protected:
    std::string
    format_message(const properties_t& properties) const;

private:
    static
    std::vector<std::string>
    extract_keys(const std::string& format_message, const boost::regex& rx);
};

} } } // namespace cocaine::logging::formatters

#endif
