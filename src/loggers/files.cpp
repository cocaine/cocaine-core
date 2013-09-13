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

#include "cocaine/detail/loggers/files.hpp"

#include <cerrno>
#include <cstring>
#include <ctime>
#include <system_error>

#include <sys/uio.h>

using namespace cocaine::logger;

files_t::files_t(const config_t& config, const Json::Value& args):
    category_type(config, args),
    m_file(nullptr)
{
    const std::string path = args["path"].asString();

    m_file = std::fopen(path.c_str(), "a");

    if(m_file == nullptr) {
        throw std::system_error(errno, std::system_category(), cocaine::format("unable to open '%s'", path));
    }
}

files_t::~files_t() {
    if(m_file) {
        std::fclose(m_file);
    }
}

void
files_t::emit(logging::priorities priority, const std::string& source, const std::string& message) {
    UNUSED(priority, source);
    const std::string out = cocaine::format(
        "%s\n",
        message
    );

    char* buffer = new char[out.size()];

    std::memcpy(
        buffer,
        out.data(),
        out.size()
    );

    iovec io[] = {
        { buffer, out.size() }
    };

    if(::writev(::fileno(m_file), io, sizeof(io) / sizeof(io[0])) == -1) {
        // TODO: Do something useful.
    }

    delete[] buffer;
}
