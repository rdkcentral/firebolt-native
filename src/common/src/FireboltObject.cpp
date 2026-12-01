/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2026 RDK Management.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "firebolt/common/FireboltObject.h"

namespace firebolt {
namespace common {

FireboltObject::FireboltObject() : m_json(nlohmann::json::object()) {}

std::string FireboltObject::toString() const {
    return m_json.dump();
}

void FireboltObject::fromString(const std::string& payload) {
    m_json = nlohmann::json::parse(payload);
}

bool FireboltObject::has(const std::string& name) const {
    return m_json.is_object() && m_json.contains(name);
}

FireboltObject FireboltObject::getObject(const std::string& name) const {
    FireboltObject nested;
    nested.m_json = m_json.at(name);
    return nested;
}

void FireboltObject::setObject(const std::string& name, const FireboltObject& value) {
    m_json[name] = value.m_json;
}

} // namespace common
} // namespace firebolt
