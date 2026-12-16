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

#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <firebolt/core/FireboltClient.h>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/FireboltSubscription.h>

namespace firebolt {
namespace core {
namespace window {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;

// Primitive type definition
using FireboltString = std::string;


struct AddKeyInterceptsParams {
    std::vector<std::string> keys;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct RemoveKeyInterceptsParams {
    std::vector<std::string> keys;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};


class IWindow {
public:
    virtual ~IWindow() = default;

    virtual FireboltOperation Addkeyintercepts(std::vector<std::string> keys) = 0;

    virtual FireboltOperation Removekeyintercepts(std::vector<std::string> keys) = 0;

};


class Window : public IWindow {
public:
    explicit Window(core::FireboltClient& client);

    ~Window();

    FireboltOperation Addkeyintercepts(std::vector<std::string> keys);

    FireboltOperation Removekeyintercepts(std::vector<std::string> keys);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


IWindow& GetWindowHandle(core::FireboltClient& client);

} // namespace window
} // namespace core
} // namespace firebolt
