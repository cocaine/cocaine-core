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

#include "cocaine/context.hpp"
#include <iostream>

#include "cocaine/detail/logging/exceptions.hpp"
#include "cocaine/detail/logging/formatters/string.hpp"

using namespace cocaine::logging::formatters;

const char DEFAULT_FORMAT[] = "[%(time)s] [%(level)s] %(source)s: %(message)s";

string_t::string_t(const cocaine::formatter_config_t& config) :
    api::formatter_t(config),
    rx("%\\((\\w+)\\)"),
    m_format(config.args.as_object().at("format", DEFAULT_FORMAT).as_string()),
    m_keys(string_t::extract_keys(m_format, rx)),
    m_extracted_format(boost::regex_replace(m_format, rx, "%"))
{
}

std::string
string_t::format_message(const properties_t& properties) const  {
    boost::format message(m_extracted_format);
    for(auto it = m_keys.begin(); it != m_keys.end(); ++it) {
        const std::string& property_name = *it;
        auto property_it = properties.find(property_name);
        if(property_it == properties.end()) {
            throw cocaine::logging::error_t("bad format string '%s' - key '%s' was not provided", m_format, property_name);
        }
        message % boost::lexical_cast<std::string>(property_it->second);
    }

    return message.str();
}

std::vector<std::string>
string_t::extract_keys(const std::string& format, const boost::regex& rx) {
    boost::sregex_iterator begin(format.begin(), format.end(), rx);
    boost::sregex_iterator end;
    std::vector<std::string> keys;
    keys.reserve(std::distance(begin, end));
    for(boost::sregex_iterator it = begin; it != end; ++it) {
        keys.push_back((*it)[1].str());
    }

    return keys;
}
