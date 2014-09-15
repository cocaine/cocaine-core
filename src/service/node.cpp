/*
    Copyright (c) 2011-2014 Andrey Sibiryov <me@kobology.ru>
    Copyright (c) 2011-2014 Other contributors as noted in the AUTHORS file.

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

#include "cocaine/detail/service/node.hpp"
#include "cocaine/detail/service/node/app.hpp"

#include "cocaine/api/storage.hpp"

#include "cocaine/context.hpp"
#include "cocaine/logging.hpp"

#include "cocaine/traits/dynamic.hpp"

#include "cocaine/tuple.hpp"

#include <blackhole/scoped_attributes.hpp>

using namespace cocaine::io;
using namespace cocaine::service;

node_t::node_t(context_t& context, boost::asio::io_service& asio, const std::string& name, const dynamic_t& args):
    category_type(context, asio, name, args),
    dispatch<node_tag>(name),
    m_context(context),
    m_log(context.log(name))
{
    namespace ph = std::placeholders;
    on<node::start_app>(std::bind(&node_t::on_start_app, this, ph::_1, ph::_2));
    on<node::pause_app>(std::bind(&node_t::on_pause_app, this, ph::_1));
    on<node::list>(std::bind(&node_t::on_list, this));

    typedef std::map<std::string, std::string> runlist_type;
    runlist_type runlist;
    const auto runlist_id = args.as_object().at("runlist", "default").as_string();

    // It's here to keep the reference alive.
    const auto storage = api::storage(m_context, "core");

    try {
        COCAINE_LOG_INFO(m_log, "reading '%s' runlist", runlist_id);
        runlist = storage->get<runlist_type>("runlists", runlist_id);
    } catch(const storage_error_t& e) {
        COCAINE_LOG_WARNING(m_log, "unable to read runlist: %s", e.what())(
            "runlist", runlist_id
        );
    }

    if(runlist.empty()) {
        return;
    }

    COCAINE_LOG_INFO(m_log, "starting %d app(s)", runlist.size());

    std::vector<std::string> errored;

    for(auto it = runlist.begin(); it != runlist.end(); ++it) {
        blackhole::scoped_attributes_t attributes(*m_log, {
            blackhole::attribute::make("app", it->first)
        });

        try {
            on_start_app(it->first, it->second);
        } catch(const std::exception& e) {
            COCAINE_LOG_ERROR(m_log, "unable to initialize app: %s", e.what());
            errored.push_back(it->first);
        } catch(...) {
            COCAINE_LOG_ERROR(m_log, "unable to initialize app");
            errored.push_back(it->first);
        }
    }

    if(!errored.empty()) {
        std::ostringstream stream;
        std::ostream_iterator<std::string> builder(stream, ", ");

        std::copy(errored.begin(), errored.end(), builder);

        COCAINE_LOG_ERROR(m_log, "couldn't start %d app(s): %s", errored.size(), stream.str());
    }
}

node_t::~node_t() {
    auto apps = m_apps.synchronize();

    if(apps->empty()) {
        return;
    }

    COCAINE_LOG_INFO(m_log, "stopping %d apps", apps->size());
    for(auto it = apps->begin(); it != apps->end(); ++it) {
        COCAINE_LOG_INFO(m_log, "trying to stop '%s' app", it->first);
        it->second->pause();
    }

    apps->clear();
}

auto
node_t::prototype() const -> const basic_dispatch_t& {
    return *this;
}

void
node_t::on_start_app(const std::string& name, const std::string& profile) {
    auto apps = m_apps.synchronize();
    auto it = apps->find(name);

    COCAINE_LOG_INFO(m_log, "trying to start '%s' app", name);
    if(it != apps->end()) {
        throw cocaine::error_t("app '%s' is already running", name);
    }


    std::tie(it, std::ignore) = apps->insert({
        name,
        std::make_shared<app_t>(m_context, name, profile)
    });

    it->second->start();
}

void
node_t::on_pause_app(const std::string& name) {
    auto apps = m_apps.synchronize();
    auto it = apps->find(name);

    COCAINE_LOG_INFO(m_log, "trying to stop '%s' app", name);
    if(it == apps->end()) {
        throw cocaine::error_t("app '%s' is not running", name);
    }

    it->second->pause();
    apps->erase(it);
}

auto
node_t::on_list() const -> results::list {
    dynamic_t::array_t result;

    auto apps = m_apps.synchronize();
    auto builder = std::back_inserter(result);

    std::transform(apps->begin(), apps->end(), builder, tuple::nth_element<0>());

    return result;
}
