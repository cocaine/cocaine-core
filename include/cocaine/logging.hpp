/*
    Copyright (c) 2011-2013 Andrey Sibiryov <me@kobology.ru>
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

#ifndef COCAINE_LOGGING_HPP
#define COCAINE_LOGGING_HPP

#include <iostream>
#include <unordered_map>
#include <regex>
#include <tuple>

#include <boost/variant.hpp>

#include "cocaine/common.hpp"
#include "cocaine/format.hpp"

#define COCAINE_LOG(_log_, _level_, ...) \
    if(_log_->verbosity() >= _level_) \
        _log_->emit(_level_, __VA_ARGS__)

#define COCAINE_LOG_DEBUG(_log_, ...) \
    COCAINE_LOG(_log_, ::cocaine::logging::debug, __VA_ARGS__)

#define COCAINE_LOG_INFO(_log_, ...) \
    COCAINE_LOG(_log_, ::cocaine::logging::info, __VA_ARGS__)

#define COCAINE_LOG_WARNING(_log_, ...) \
    COCAINE_LOG(_log_, ::cocaine::logging::warning, __VA_ARGS__)

#define COCAINE_LOG_ERROR(_log_, ...) \
    COCAINE_LOG(_log_, ::cocaine::logging::error, __VA_ARGS__)

namespace cocaine { namespace logging {

class error_t : public cocaine::error_t {
public:
    template<typename... Args>
    error_t(const std::string& format, const Args&... args) :
        cocaine::error_t(cocaine::format("logging error - %s", format), args...)
    {}
};

/// Helper typedefs
typedef boost::variant<int, std::string> log_property_t;
typedef std::tuple<std::string, log_property_t> log_property_tuple_t;
typedef std::unordered_map<std::string, log_property_t> log_property_map_t;

/// Formatting functions. There is overloaded case for property_tuple_t.
namespace detail {
static inline
std::string
substitute(boost::format&& message) {
    return message.str();
}

template<typename... Args>
static inline
std::string
substitute(boost::format&& message, const logging::log_property_tuple_t& arg, const Args&... args) {
    return substitute(std::move(message % std::get<1>(arg)), args...);
}

template<typename Arg, typename... Args>
static inline
std::string
substitute(boost::format&& message, const Arg& arg, const Args&... args) {
    return substitute(std::move(message % arg), args...);
}
}

template<typename... Args>
static inline
std::string
format(const std::string& format, const Args&... args) {
    try {
        return detail::substitute(boost::format(format), args...);
    } catch(const boost::io::format_error& e) {
        return (boost::format("<unable to format the message - %s>") % e.what()).str();
    }
}

inline
log_property_tuple_t
make_property(const std::string& name, const log_property_t& property) {
    return std::make_tuple(name, property);
}

namespace {

const char* LEVEL_DESCRIPTION[] = {
    nullptr,
    "ERROR",
    "WARNING",
    "INFO",
    "DEBUG"
};

}

class formatter_t {
    log_property_map_t m_properties;
public:
    virtual
    ~formatter_t() {}

    void set_property(const std::string& name, const log_property_t& property) {
        m_properties.emplace(name, property);
    }

    template<typename... Args>
    std::string
    format(priorities level, const std::string& source, const std::string& message, const Args&... args) const {
        log_property_map_t properties(m_properties);
        extract_properties(&properties, args...);
        properties.emplace("time", format_time(std::time(nullptr)));
        properties.emplace("level", LEVEL_DESCRIPTION[level]);
        properties.emplace("source", source);
        properties.emplace("message", logging::format(message, args...));
        return format(properties);
    }

    virtual
    std::string
    format(const log_property_map_t& properties) const = 0;

    virtual
    std::string
    format_time(const std::time_t& time) const = 0;

private:
    template<typename... Args>
    void
    extract_properties(log_property_map_t* properties, const log_property_tuple_t& property, const Args&... args) const {
        properties->emplace(std::get<0>(property), std::get<1>(property));
        extract_properties(properties, args...);
    }

    template<typename Arg, typename... Args>
    void
    extract_properties(log_property_map_t* properties, const Arg&, const Args&... args) const {
        extract_properties(properties, args...);
    }

    template<typename... Args>
    void
    extract_properties(log_property_map_t*) const {
        return;
    }
};

class string_formatter_t : public formatter_t {
    const std::regex rx;
    const std::string m_format = "[%(time)s] [%(level)s] %(source)s: %(message)s";
    const std::vector<std::string> m_keys;
    const std::string m_extracted_format;
public:
    string_formatter_t() :
        rx("%\\((\\w+)\\)"),
        m_keys(string_formatter_t::extract_keys(m_format, rx)),
        m_extracted_format(std::regex_replace(m_format, rx, "%"))
    {
    }

    std::string
    format(const log_property_map_t& properties) const {
        boost::format message(m_extracted_format);
        for (auto it = m_keys.begin(); it != m_keys.end(); ++it) {
            const std::string& property_name = *it;
            auto property_it = properties.find(property_name);
            if (property_it == properties.end()) {
                throw cocaine::logging::error_t("bad format string '%s' - key '%s' was not provided", m_format, property_name);
            }
            message % property_it->second;
        }
        return message.str();
    }

    std::string
    format_time(const std::time_t& time) const {
        char mbstr[128];
        if (std::strftime(mbstr, 128, "%c", std::localtime(&time))) {
            return mbstr;
        }
        return "?";
    }

private:
    static
    std::vector<std::string>
    extract_keys(const std::string& format, const std::regex& rx) {
        std::sregex_iterator begin(format.begin(), format.end(), rx);
        std::sregex_iterator end;
        std::vector<std::string> keys;
        keys.reserve(std::distance(begin, end));
        for (std::sregex_iterator it = begin; it != end; ++it) {
            keys.push_back((*it)[1].str());
        }

        return keys;
    }
};

struct logger_concept_t {
    virtual
   ~logger_concept_t() {
        // Empty.
    }

    virtual
    priorities
    verbosity() const = 0;

    virtual
    formatter_t&
    formatter() = 0;

    virtual
    void
    emit(priorities priority, const std::string& source, const std::string& message) = 0;
};

struct log_t {
    log_t(context_t& context, const std::string& source);

    priorities
    verbosity() const {
        return m_logger.verbosity();
    }

    template<typename... Args>
    void
    emit(priorities level, const std::string& format, const Args&... args) {
        std::string msg = m_formatter.format(level, m_source, format, args...);
        m_logger.emit(level, m_source, msg);
    }

    void
    emit(priorities level, const std::string& message) {
        m_logger.emit(level, m_source, m_formatter.format(level, m_source, message));
    }

    void set_property(const std::string& name, const log_property_t& property) {
        m_formatter.set_property(name, property);
    }

private:
    logger_concept_t& m_logger;
    formatter_t& m_formatter;

    // The name of this log, to be used as the logging source.
    const std::string m_source;
};

}}

#endif
