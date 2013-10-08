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

#include "cocaine/api/exceptions/storage.hpp"

#include "cocaine/detail/assert.hpp"

namespace cocaine {

class storage_category_t :
    public error_category_t {
public:
    storage_category_t() :
        error_category_t("storage category")
    { }

    std::string
    message(int condition) const COCAINE_NOEXCEPT {
        storage_errc ec = static_cast<storage_errc>(condition);

        switch (ec) {
        case storage_errc::corrupted_object:
            return "corrupted object";
        case storage_errc::object_type_mismatch:
            return "object type mismatch";
        case storage_errc::object_has_not_found:
            return "object has not been found";
        case storage_errc::could_not_access_to_object:
            return "unable to access object";
        case storage_errc::unable_cache_object:
            return "unable to cache object";
        case storage_errc::unable_to_create_collection:
            return "unable to create collection";
        case storage_errc::unable_to_create_tag:
            return "unbale to create tag";
        case storage_errc::collection_is_corrupted:
            return "collection is corrupted";
        case storage_errc::tag_is_corrupted:
            return "tag is corrupted";
        case storage_errc::unable_to_assign_tag_to_object:
            return "unable to assign tag to object in collection";
        case storage_errc::unable_to_remove_object:
            return "unable to remove object";
        default:
            COCAINE_ASSERT(false, "Unknown error code");
            return "";
        }
    }

    std::error_condition
    default_error_condition(int ev) const COCAINE_NOEXCEPT {
        storage_errc ec = static_cast<storage_errc>(ev);

        switch (ec) {
        case storage_errc::corrupted_object:
        case storage_errc::object_type_mismatch:
        case storage_errc::object_has_not_found:
            return storage_error_condition::read_error;
        case storage_errc::could_not_access_to_object:
            return storage_error_condition::access_error;
        case storage_errc::unable_cache_object:
        case storage_errc::unable_to_create_collection:
        case storage_errc::unable_to_create_tag:
        case storage_errc::collection_is_corrupted:
        case storage_errc::tag_is_corrupted:
        case storage_errc::unable_to_assign_tag_to_object:
        case storage_errc::unable_to_remove_object:
            return storage_error_condition::write_error;
        default:
            return std::error_condition(ev, *this);
        }
    }
};

} // namespace cocaine

const std::error_category&
cocaine::storage_category() {
    static storage_category_t category;
    return category;
}

std::error_code
cocaine::make_error_code(cocaine::storage_errc ec) {
    return std::error_code(static_cast<int>(ec), cocaine::storage_category());
}

std::error_condition
cocaine::make_error_condition(cocaine::storage_error_condition ec) {
    return std::error_condition(static_cast<int>(ec), cocaine::storage_category());
}
