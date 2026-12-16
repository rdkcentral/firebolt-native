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

#include "firebolt/core/Window.h"

#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <mutex>
#include <unordered_map>

namespace firebolt {
namespace core {
namespace window {

using common::FireboltObject;
using common::FireboltOperation;

struct Window::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};


void firebolt::core::window::AddKeyInterceptsParams::write(FireboltObject& object) const {
    object.set("keys", keys);
}

void firebolt::core::window::AddKeyInterceptsParams::read(const FireboltObject& object) {
    if (object.has("keys")) {
        keys = object.getStringVector("keys");
    }
}
void firebolt::core::window::RemoveKeyInterceptsParams::write(FireboltObject& object) const {
    object.set("keys", keys);
}

void firebolt::core::window::RemoveKeyInterceptsParams::read(const FireboltObject& object) {
    if (object.has("keys")) {
        keys = object.getStringVector("keys");
    }
}



firebolt::core::window::Window::Window(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::window::Window::~Window() = default;

FireboltOperation firebolt::core::window::Window::Addkeyintercepts(std::vector<std::string> keys)
{
    FireboltObject request;
    request.set("keys", keys);
    return m_impl->client->Send("window.addKeyIntercepts", request.toString());
}

FireboltOperation firebolt::core::window::Window::Removekeyintercepts(std::vector<std::string> keys)
{
    FireboltObject request;
    request.set("keys", keys);
    return m_impl->client->Send("window.removeKeyIntercepts", request.toString());
}

IWindow& GetWindowHandle(core::FireboltClient& client)
{
    // Module manages its own instances, keyed by client pointer
    static std::unordered_map<FireboltClient*, std::unique_ptr<Window>> instances;
    static std::mutex mutex;
    
    std::lock_guard<std::mutex> lock(mutex);
    auto it = instances.find(&client);
    if (it == instances.end()) {
        auto [newIt, _] = instances.emplace(&client, std::make_unique<Window>(client));
        it = newIt;
    }
    return *it->second;
}


} // namespace window
} // namespace core
} // namespace firebolt
