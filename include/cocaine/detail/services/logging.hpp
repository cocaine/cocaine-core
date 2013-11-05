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

#ifndef COCAINE_LOGGING_SERVICE_HPP
#define COCAINE_LOGGING_SERVICE_HPP

#include "cocaine/api/logging/formatter.hpp"
#include "cocaine/api/service.hpp"

#include "cocaine/dispatch.hpp"
#include "cocaine/rpc/tags.hpp"

#include "cocaine/detail/logging/property.hpp"

namespace cocaine { namespace service {

class logging_t:
    public api::service_t,
    public implementation<io::logging_tag>
{
    public:
        logging_t(context_t& context, io::reactor_t& reactor, const std::string& name, const Json::Value& args);

        virtual dispatch_t& prototype() {
            return *this;
        }

    private:
        void
        emit(logging::priorities priority,
             const std::string& source,
             const std::string& message,
             const logging::properties_t& properties) const;

        void
        set_property(const std::string& name, const logging::log_property_value_t& property);

    private:
        logging::logger_concept_t& m_logger;
        api::formatter_t& m_formatter;
        logging::properties_t m_properties;
};

}} // namespace cocaine::service

#endif
