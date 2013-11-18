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

#include "cocaine/traits/enum.hpp"
#include "cocaine/traits/log.hpp"

using namespace cocaine::io;
using namespace cocaine::service;
using namespace cocaine::logging;

using namespace std::placeholders;

logging_t::logging_t(context_t& context, reactor_t& reactor, const std::string& name, const dynamic_t& args):
    api::service_t(context, reactor, name, args),
    implements<io::logging_tag>(context, name),
    m_logger(context.logger()),
    m_formatter(context.formatter())
{
    m_properties["uuid"] = context.config.network.uuid;
    m_properties["source_host"] = context.config.network.hostname;

    on<io::logging::emit>(std::bind(&logging_t::emit, this, _1, _2, _3, _4));
    on<io::logging::verbosity>(std::bind(&logger_concept_t::verbosity, std::ref(m_logger)));
}

void
logging_t::emit(priorities level,
                const std::string& source,
                const std::string& message,
                const properties_t& properties) const {
    if (level > m_logger.verbosity()) {
        return;
    }

    properties_t summary_properties = property::merge({m_properties, properties});
    log_record_t record(level, source, message, std::move(summary_properties));
    std::string msg = m_formatter.format(std::move(record));
    m_logger.emit(level, msg);
}

auto
logging_t::prototype() -> dispatch_t& {
    return *this;
}
