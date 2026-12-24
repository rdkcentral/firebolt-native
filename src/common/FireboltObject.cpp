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
#include <nlohmann/json.hpp>

namespace firebolt {
namespace common {

struct FireboltObject::Impl {
    nlohmann::json json;

    Impl() : json(nlohmann::json::object()) {}
};

FireboltObject::FireboltObject() : m_impl(std::make_unique<Impl>()) {}

FireboltObject::~FireboltObject() = default;

FireboltObject::FireboltObject(FireboltObject&&) noexcept = default;
FireboltObject& FireboltObject::operator=(FireboltObject&&) noexcept = default;

// Set overloads
void FireboltObject::set(const std::string& name, const std::string& value) {
    m_impl->json[name] = value;
}

void FireboltObject::set(const std::string& name, const char* value) {
    set(name, std::string(value));
}

void FireboltObject::set(const std::string& name, int32_t value) {
    m_impl->json[name] = value;
}

void FireboltObject::set(const std::string& name, uint32_t value) {
    m_impl->json[name] = value;
}

void FireboltObject::set(const std::string& name, int64_t value) {
    m_impl->json[name] = value;
}

void FireboltObject::set(const std::string& name, uint64_t value) {
    m_impl->json[name] = value;
}

void FireboltObject::set(const std::string& name, bool value) {
    m_impl->json[name] = value;
}

void FireboltObject::set(const std::string& name, double value) {
    m_impl->json[name] = value;
}

void FireboltObject::set(const std::string& name, const std::vector<std::string>& value) {
    m_impl->json[name] = value;
}

// Get overloads
std::string FireboltObject::get(const std::string& name) const {
    return m_impl->json.at(name).get<std::string>();
}

int32_t FireboltObject::getInt32(const std::string& name) const {
    return m_impl->json.at(name).get<int32_t>();
}

uint32_t FireboltObject::getUint32(const std::string& name) const {
    return m_impl->json.at(name).get<uint32_t>();
}

int64_t FireboltObject::getInt64(const std::string& name) const {
    return m_impl->json.at(name).get<int64_t>();
}

uint64_t FireboltObject::getUint64(const std::string& name) const {
    return m_impl->json.at(name).get<uint64_t>();
}

bool FireboltObject::getBool(const std::string& name) const {
    return m_impl->json.at(name).get<bool>();
}

double FireboltObject::getDouble(const std::string& name) const {
    return m_impl->json.at(name).get<double>();
}

std::vector<std::string> FireboltObject::getStringVector(const std::string& name) const {
    return m_impl->json.at(name).get<std::vector<std::string>>();
}

int FireboltObject::getInt(const std::string& name) const {
    return getInt32(name);
}

std::string FireboltObject::toString() const {
    return m_impl->json.dump();
}

void FireboltObject::fromString(const std::string& payload) {
    m_impl->json = nlohmann::json::parse(payload);
}

bool FireboltObject::has(const std::string& name) const {
    return m_impl->json.is_object() && m_impl->json.contains(name);
}

FireboltObject FireboltObject::getObject(const std::string& name) const {
    FireboltObject nested;
    nested.m_impl->json = m_impl->json.at(name);
    return nested;
}

void FireboltObject::setObject(const std::string& name, const FireboltObject& value) {
    m_impl->json[name] = value.m_impl->json;
}

} // namespace common
} // namespace firebolt
