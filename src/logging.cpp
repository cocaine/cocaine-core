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

#include "cocaine/logging.hpp"
#include "cocaine/context.hpp"
#include "cocaine/traits/log.hpp"

using namespace cocaine::logging;

log_t::log_t(context_t& context, const std::string& source):
    m_logger(context.logger()),
    m_formatter(context.formatter())
{
    set_property("uuid", context.config.network.uuid);
    set_property("source", source);
    set_property("source_host", context.config.network.hostname);
}

void
log_t::set_property(const std::string& name, const log_property_value_t& property) {
    m_static_properties[name] = property;
}
