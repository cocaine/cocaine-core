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

#include "cocaine/detail/services/logging.hpp"

#include "cocaine/context.hpp"
#include "cocaine/logging.hpp"
#include "cocaine/messages.hpp"

#include "cocaine/traits/enum.hpp"
#include "cocaine/traits/log.hpp"

using namespace std::placeholders;

using namespace cocaine::service;
using namespace cocaine::logging;

logging_t::logging_t(context_t& context, io::reactor_t& reactor, const std::string& name, const Json::Value& args):
    api::service_t(context, reactor, name, args),
    implementation<io::logging_tag>(context, name),
    m_logger(context.logger()),
    m_formatter(context.formatter())
{
    m_static_properties["uuid"] = context.config.network.uuid;
    m_static_properties["source_host"] = context.config.network.hostname;

    using cocaine::logging::logger_concept_t;

    on<io::logging::emit>(std::bind(&logging_t::emit, this, _1, _2, _3, _4));
    on<io::logging::verbosity>(std::bind(&logger_concept_t::verbosity, std::ref(m_logger)));
}

void
logging_t::emit(logging::priorities level,
                 const std::string& source,
                 const std::string& message,
                 const properties_t& properties) const {
    properties_t p;
    p["source"] = source;
    p.insert(m_static_properties.begin(), m_static_properties.end());
    p.insert(properties.begin(), properties.end());
    log_record_t record(level, 0, message, p);
    std::string msg = m_formatter.format(std::move(record));
    m_logger.emit(level, std::move(msg));
}
