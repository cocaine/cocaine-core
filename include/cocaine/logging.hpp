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

#include "cocaine/common.hpp"
#include "cocaine/api/logging/formatter.hpp"

#define COCAINE_LOG(_log_, _level_, ...) \
    do { if(_log_->verbosity() >= _level_) _log_->emit(_level_, __VA_ARGS__); } while (false)

#define COCAINE_LOG_DEBUG(_log_, ...) \
    COCAINE_LOG(_log_, ::cocaine::logging::debug, __VA_ARGS__)

#define COCAINE_LOG_INFO(_log_, ...) \
    COCAINE_LOG(_log_, ::cocaine::logging::info, __VA_ARGS__)

#define COCAINE_LOG_WARNING(_log_, ...) \
    COCAINE_LOG(_log_, ::cocaine::logging::warning, __VA_ARGS__)

#define COCAINE_LOG_ERROR(_log_, ...) \
    COCAINE_LOG(_log_, ::cocaine::logging::error, __VA_ARGS__)

namespace cocaine { namespace logging {

struct logger_concept_t {
    virtual
   ~logger_concept_t() {
        // Empty.
    }

    virtual
    priorities
    verbosity() const = 0;

    virtual
    void
    emit(priorities priority, const std::string& message) = 0;
};

struct log_t {
    log_t(context_t& context, const std::string& source);

    priorities
    verbosity() const {
        return m_logger.verbosity();
    }

    void
    set_property(const std::string& name, const dynamic_t& property);

    template<typename... Args>
    void
    emit(priorities level, const std::string& message, const Args&... args) {
        log_record_t record = make_record(level, message, args...);
        std::string msg = m_formatter.format(std::move(record));
        m_logger.emit(level, msg);
    }

private:
    template<typename... Args>
    log_record_t
    make_record(priorities level, const std::string& message, const Args&... args) {
        const std::string& source = m_properties.at("source").as_string();
        properties_t summary_properties = property::merge({property::extract(args...), m_properties});
        std::string msg = cocaine::format(message, args...);
        return log_record_t(level, source, std::move(msg), std::move(summary_properties));
    }

private:
    logger_concept_t& m_logger;
    api::formatter_t& m_formatter;
    properties_t m_properties;
};

} } // namespace cocaine::logging

#endif
