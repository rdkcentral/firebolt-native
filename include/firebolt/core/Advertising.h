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
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include <memory>
#include <chrono>

#include <firebolt/core/FireboltClient.h>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/FireboltSubscription.h>

namespace firebolt {
namespace core {
namespace advertising {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;

// Primitive type definition
using FireboltString = std::string;

enum class IfaType {
    Dpid,  // Device-provided ID
    Sspid,  // SSP (Supply-Side Platform) provided ID
    Sessionid,  // Session/synthetic ID
};

std::string IfaTypeToString(IfaType value);
IfaType IfaTypeFromString(const std::string& str);

enum class Lmt {
    _0,  // Limit ad tracking disabled
    _1,  // Limit ad tracking enabled
};

std::string LmtToString(Lmt value);
Lmt LmtFromString(const std::string& str);

struct AdvertisingId {
    std::string ifa;
    IfaType ifa_type;
    Lmt lmt;

    void write(FireboltObject& object) const;
    void read(const FireboltObject& object);
};

// Custom operation for AdvertisingId
class AdvertisingIdOperation {
public:
    explicit AdvertisingIdOperation(FireboltOperation op);
    ~AdvertisingIdOperation();

    AdvertisingIdOperation(const AdvertisingIdOperation&) = delete;
    AdvertisingIdOperation& operator=(const AdvertisingIdOperation&) = delete;

    AdvertisingIdOperation(AdvertisingIdOperation&&) noexcept = default;
    AdvertisingIdOperation& operator=(AdvertisingIdOperation&&) noexcept = default;

    AdvertisingId Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void Then(std::function<void(const AdvertisingId&)> callback);

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};


class IAdvertising {
public:
    virtual ~IAdvertising() = default;

    virtual AdvertisingIdOperation Advertisingid() = 0;

};

class Advertising : public IAdvertising {
public:
    explicit Advertising(core::FireboltClient& client);
    ~Advertising() = default;

    AdvertisingIdOperation Advertisingid();

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


IAdvertising& GetAdvertisingHandle(core::FireboltClient& client);

} // namespace advertising
} // namespace core
} // namespace firebolt
