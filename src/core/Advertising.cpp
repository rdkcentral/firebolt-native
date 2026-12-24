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

#include "firebolt/core/Advertising.h"

#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/detail/Payload.h>

namespace firebolt {
namespace core {
namespace advertising {

using common::FireboltObject;

std::string IfaTypeToString(IfaType value) {
    switch (value) {
        case IfaType::Dpid: return "dpid";
        case IfaType::Sspid: return "sspid";
        case IfaType::Sessionid: return "sessionid";
    }
    return "dpid";  // default
}

IfaType IfaTypeFromString(const std::string& str) {
    if (str == "dpid") return IfaType::Dpid;
    if (str == "sspid") return IfaType::Sspid;
    if (str == "sessionid") return IfaType::Sessionid;
    return IfaType::Dpid;  // default
}

std::string LmtToString(Lmt value) {
    switch (value) {
        case Lmt::_0: return "0";
        case Lmt::_1: return "1";
    }
    return "0";  // default
}

Lmt LmtFromString(const std::string& str) {
    if (str == "0") return Lmt::_0;
    if (str == "1") return Lmt::_1;
    return Lmt::_0;  // default
}

void AdvertisingId::write(FireboltObject& object) const {
    object.set("ifa", ifa);
    object.set("ifa_type", IfaTypeToString(ifa_type));
    object.set("lmt", LmtToString(lmt));
}

void AdvertisingId::read(const FireboltObject& object) {
    if (object.has("ifa")) {
        ifa = object.get("ifa");
    }
    if (object.has("ifa_type")) {
        ifa_type = IfaTypeFromString(object.get("ifa_type"));
    }
    if (object.has("lmt")) {
        lmt = LmtFromString(object.get("lmt"));
    }
}

// AdvertisingIdOperation implementation
struct AdvertisingIdOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    AdvertisingId parseAdvertisingId(const std::string& json) const {
        AdvertisingId result{};
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        result.read(obj);
        return result;
    }
};

AdvertisingIdOperation::AdvertisingIdOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

AdvertisingIdOperation::~AdvertisingIdOperation() = default;

AdvertisingId AdvertisingIdOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseAdvertisingId(json);
}

void AdvertisingIdOperation::Then(std::function<void(const AdvertisingId&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseAdvertisingId(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

struct Advertising::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

Advertising::Advertising(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client)) {
}

Advertising::~Advertising() = default;

AdvertisingIdOperation Advertising::Advertisingid() {
    return AdvertisingIdOperation(m_impl->client->Send("advertising.advertisingId", "{}"));
}

IAdvertising& GetAdvertisingHandle(core::FireboltClient& client)
{
    auto instance = client.GetInterface(typeid(IAdvertising), [&client]() -> std::shared_ptr<void> {
        return std::shared_ptr<Advertising>(std::make_shared<Advertising>(client));
    });
    return *static_cast<IAdvertising*>(instance.get());
}


} // namespace advertising
} // namespace core
} // namespace firebolt
