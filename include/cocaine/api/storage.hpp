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

#ifndef COCAINE_STORAGE_API_HPP
#define COCAINE_STORAGE_API_HPP

#include "cocaine/common.hpp"
#include "cocaine/repository.hpp"
#include "cocaine/traits.hpp"

#include "json/json.h"

#include <mutex>
#include <sstream>
#include <system_error>

//!@todo: may be expand such X-Macro to something more readable?
#define ERROR_CODES(apply) \
    apply(read_error,   storage_read_error_t,   "Storage read error") \
    apply(write_error,  storage_write_error_t,  "Storage write error") \
    apply(get_error,    storage_get_error_t,    "Storage get error") \
    apply(remove_error, storage_remove_error_t, "Storage remove error")

namespace cocaine {

#define X(ec, error_type, ec_str) ec,
enum class storage_error_code { ERROR_CODES(X) };
#undef X

const std::error_category& storage_category();
std::error_code make_error_code(storage_error_code ec);
std::error_condition make_error_condition(storage_error_code ec);

class storage_error_t :
    public error_type
{
    protected:
        template<typename E, typename... Args>
        storage_error_t(E ec, const std::string& reason, Args&&... args) :
            error_type(ec, reason, std::forward<Args>(args)...)
        {}
};

template<storage_error_code ec>
class storage_generic_error_t :
    public storage_error_t
{
    public:
        template<typename... Args>
        storage_generic_error_t(const std::string& reason, Args&&... args) :
            storage_error_t(ec, reason, std::forward<Args>(args)...)
        {}
};

#define X(ec, error_type, ec_str) typedef storage_generic_error_t<storage_error_code::ec> error_type;
ERROR_CODES(X)
#undef X

DECLARE_TAG(std::string, key_t);
DECLARE_TAG(std::string, collection_t);
DECLARE_TAG(std::string, tag_t);
DECLARE_TAG(std::string, reason_t);

namespace api {

class storage_t {
    public:
        typedef storage_t category_type;

    public:
        virtual
       ~storage_t() {
            // Empty.
        }

        virtual
        std::string
        read(const std::string& collection, const std::string& key) = 0;

        virtual
        void
        write(const std::string& collection, const std::string& key, const std::string& blob, const std::vector<std::string>& tags) = 0;

        virtual
        void
        remove(const std::string& collection, const std::string& key) = 0;

        virtual
        std::vector<std::string>
        find(const std::string& collection, const std::vector<std::string>& tags) = 0;

        // Helper methods

        template<class T>
        T
        get(const std::string& collection, const std::string& key);

        template<class T>
        void
        put(const std::string& collection, const std::string& key, const T& object, const std::vector<std::string>& tags);

    protected:
        storage_t(context_t&, const std::string& /* name */, const Json::Value& /* args */) {
            // Empty.
        }
};

template<class T>
T
storage_t::get(const std::string& collection, const std::string& key) {
    T result;
    msgpack::unpacked unpacked;

    std::string blob(read(collection, key));

    try {
        msgpack::unpack(&unpacked, blob.data(), blob.size());
    } catch(const msgpack::unpack_error& e) {
        throw storage_get_error_t("corrupted object");
    }

    try {
        io::type_traits<T>::unpack(unpacked.get(), result);
    } catch(const msgpack::type_error& e) {
        throw storage_get_error_t("object type mismatch");
    }

    return result;
}

template<class T>
void
storage_t::put(const std::string& collection, const std::string& key, const T& object, const std::vector<std::string>& tags) {
    std::ostringstream buffer;
    msgpack::packer<std::ostringstream> packer(buffer);

    io::type_traits<T>::pack(packer, object);

    write(collection, key, buffer.str(), tags);
}

template<>
struct category_traits<storage_t> {
    typedef std::shared_ptr<storage_t> ptr_type;

    struct factory_type: public basic_factory<storage_t> {
        virtual
        ptr_type
        get(context_t& context, const std::string& name, const Json::Value& args) = 0;
    };

    template<class T>
    struct default_factory: public factory_type {
        virtual
        ptr_type
        get(context_t& context, const std::string& name, const Json::Value& args) {
            std::lock_guard<std::mutex> guard(m_mutex);

            typename instance_map_t::iterator it(m_instances.find(name));

            ptr_type instance;

            if(it != m_instances.end()) {
                instance = it->second.lock();
            }

            if(!instance) {
                instance = std::make_shared<T>(
                    std::ref(context),
                    name,
                    args
                );

                m_instances[name] = instance;
            }

            return instance;
        }

    private:
        typedef std::map<
            std::string,
            std::weak_ptr<storage_t>
        > instance_map_t;

        instance_map_t m_instances;
        std::mutex m_mutex;
    };
};

category_traits<storage_t>::ptr_type
storage(context_t& context, const std::string& name);

}} // namespace cocaine::api

#endif
