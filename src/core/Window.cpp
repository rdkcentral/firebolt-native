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

namespace firebolt {
namespace core {
namespace window {

using common::FireboltObject;


void firebolt::core::window::AddKeyInterceptsParams::write(FireboltObject& object) const {
    object.set<std::vector<std::string>>("keys", keys);
}

void firebolt::core::window::AddKeyInterceptsParams::read(const FireboltObject& object) {
    if (object.has("keys")) {
        keys = object.get<std::vector<std::string>>("keys");
    }
}
void firebolt::core::window::RemoveKeyInterceptsParams::write(FireboltObject& object) const {
    object.set<std::vector<std::string>>("keys", keys);
}

void firebolt::core::window::RemoveKeyInterceptsParams::read(const FireboltObject& object) {
    if (object.has("keys")) {
        keys = object.get<std::vector<std::string>>("keys");
    }
}



firebolt::core::window::Window::Window(core::FireboltClient& client)
    : m_client(client)
{
}

FireboltOperation<void> firebolt::core::window::Window::Addkeyintercepts(std::vector<std::string> keys)
{
    FireboltObject request;
    request.set<std::vector<std::string>>("keys", keys);
    return m_client.Send<void>("window.addKeyIntercepts", request);
}

FireboltOperation<void> firebolt::core::window::Window::Removekeyintercepts(std::vector<std::string> keys)
{
    FireboltObject request;
    request.set<std::vector<std::string>>("keys", keys);
    return m_client.Send<void>("window.removeKeyIntercepts", request);
}

IWindow& GetWindowHandle(core::FireboltClient& client)
{
    return static_cast<IWindow&>(client.GetInterface<Window>());
}


} // namespace window
} // namespace core
} // namespace firebolt
