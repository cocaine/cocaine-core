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

#ifndef COCAINE_API_LOGGING_FORMATTER_HPP
#define COCAINE_API_LOGGING_FORMATTER_HPP

#include "cocaine/repository.hpp"

#include "cocaine/detail/logging/exceptions.hpp"
#include "cocaine/detail/logging/property.hpp"

namespace cocaine { namespace logging {

struct log_record_t {
    std::string source;
    priorities level;
    std::string path;
    uint32_t lineno;
    std::string msg;
    properties_t properties;
    std::time_t time;

    log_record_t(priorities level, uint32_t lineno, const std::string& msg, const properties_t& properties) :
        source(boost::get<std::string>(properties.at("source"))),
        level(level),
        path(boost::get<std::string>(properties.at("source_host"))),
        lineno(lineno),
        msg(msg),
        properties(properties),
        time(std::time(nullptr))
    { }
};

} }

namespace cocaine { namespace api {

struct formatter_t {
    typedef formatter_t category_type;

    virtual
    ~formatter_t() {
        // Empty.
    }

    virtual
    std::string
    format(logging::log_record_t&& record) const;

protected:
    formatter_t(const cocaine::formatter_config_t&) {
        // Empty.
    }

    virtual
    std::string
    format_message(const logging::properties_t& properties) const = 0;

    std::string
    format_time(const std::time_t& time) const;

    const char*
    format_level(logging::priorities level) const;

private:
    static const char* level_description[];
};

template<>
struct category_traits<formatter_t> {
    typedef std::unique_ptr<formatter_t> ptr_type;

    struct factory_type : public basic_factory<formatter_t> {
        virtual
        ptr_type
        get(const formatter_config_t& config) = 0;
    };

    template<class T>
    struct default_factory: public factory_type {
        virtual
        ptr_type
        get(const formatter_config_t& config) {
            return ptr_type(new T(config));
        }
    };
};

} } // namespace cocaine::api

#endif
