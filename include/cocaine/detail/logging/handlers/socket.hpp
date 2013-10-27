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

#ifndef COCAINE_DETAIL_LOGGING_HANDLERS_SOCKET_HPP
#define COCAINE_DETAIL_LOGGING_HANDLERS_SOCKET_HPP

#include "cocaine/api/logging/handler.hpp"

namespace cocaine { namespace logging { namespace handlers {

class socket_handler_t;
class socket_t : public api::logger_t {
    std::unique_ptr<socket_handler_t> handler;

public:
    socket_t(const Json::Value& args);

    void
    emit(logging::priorities level, const std::string& message);
};

} } } // namespace cocaine::logging::handler

#endif
